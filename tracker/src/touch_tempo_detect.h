#pragma once
#include "project_instruments.h"
#include <signalsmith-linear/fft.h>
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstring>
#include <vector>

namespace touch::tempo {

// Tempo needs contiguous audio. Never correlate across gaps between excerpts.
// Keep at most 24 s (12 s at 192 kHz) in a private worker snapshot.
struct Input {
  uint32_t first=0,last=0,rate=0,frames=0;
  int channels=0,parts=0;
  std::array<uint32_t,3> start{};
  std::vector<int16_t> pcm;
  size_t stride() const { return size_t(frames)*channels; }
  static Input copy(const InstrumentSample& s) {
    Input in;
    if (!s.data || !s.frameCount || s.sampleRate<8000 || s.sampleRate>192000 ||
        (s.channels!=1 && s.channels!=2) || s.start>=s.end) return in;
    const auto first=sampleFirst(s),last=sampleLast(s);
    if (last<=first || last>s.frameCount) return in;
    in.first=first; in.last=last;
    in.rate=s.sampleRate; in.channels=s.channels;
    const auto length=last-first;
    if (length<in.rate*3/2) return in;
    const auto cap=std::min(24u*in.rate,2304000u);
    in.parts=length<=cap ? 1:3;
    in.frames=std::min(length,cap)/in.parts;
    in.pcm.reserve(in.stride()*in.parts);
    for (int i=0;i<in.parts;++i) {
      in.start[i]=first+uint32_t(uint64_t(length-in.frames)*i/2);
      const auto* src=s.data+size_t(in.start[i])*in.channels;
      in.pcm.insert(in.pcm.end(),src,src+in.stride());
    }
    return in;
  }
  bool matches(const InstrumentSample& s) const {
    if (!s.data || s.sampleRate!=rate || s.channels!=channels || s.start>=s.end ||
        sampleFirst(s)!=first || sampleLast(s)!=last || last>s.frameCount) return false;
    for (int i=0;i<parts;++i)
      if (std::memcmp(pcm.data()+stride()*i,s.data+size_t(start[i])*channels,
                      stride()*sizeof(int16_t))) return false;
    return true;
  }
};

enum class State { shortClip, unclear, varies, found, estimate };
struct Result {
  State state=State::shortClip;
  double bpm=0;
};

namespace detail {
struct Hit { double time,weight; };
using Hits=std::vector<Hit>;
using Band=std::array<double,3>;

// 5 ms hops with absolute frame boundaries avoid accumulating rounding error
// at rates such as 44.1 kHz. Filter stereo independently before adding power.
inline Hits onsets(const Input& in,int part,const std::atomic<bool>& cancel) {
  constexpr int hz=200;
  const int count=int(uint64_t(in.frames)*hz/in.rate);
  const auto* src=in.pcm.data()+part*in.stride();
  std::vector<Band> energy(count);
  const double bass=1-std::exp(-6.28318530718*160/in.rate);
  const double body=1-std::exp(-6.28318530718*1800/in.rate);
  double lo[2]{},mid[2]{};
  Band maximum{};
  for (int i=0;i<count;++i) {
    if (!(i%64) && cancel.load()) return {};
    auto& e=energy[i];
    const int first=i*in.rate/hz,end=(i+1)*in.rate/hz;
    for (int j=first;j<end;++j) for (int c=0;c<in.channels;++c) {
      const double x=src[j*in.channels+c];
      lo[c]+=bass*(x-lo[c]);
      mid[c]+=body*(x-mid[c]);
      const double m=mid[c]-lo[c],h=x-mid[c];
      e[0]+=lo[c]*lo[c]; e[1]+=m*m; e[2]+=h*h;
    }
    for (int b=0;b<3;++b) {
      e[b]=std::sqrt(e[b]/((end-first)*in.channels));
      maximum[b]=std::max(maximum[b],e[b]);
    }
  }
  const double loudest=*std::max_element(maximum.begin(),maximum.end());
  if (loudest<16) return {};
  std::vector<double> rise(count);
  for (int b=0;b<3;++b) {
    if (maximum[b]<std::max(8.,loudest*.015)) continue;
    const double floor=std::max(maximum[b]*.018,4.);
    double baseline=0;
    for (int i=0;i<count;++i) {
      const double v=energy[i][b];
      // A quiet attack can stand out in one band even under a steady bass.
      const double d=std::log((v+floor)/(baseline+floor));
      rise[i]+=std::max(0.,d-.13);
      baseline+=(v-baseline)*.32;
    }
  }
  std::vector<double> novelty(count+2);
  double peak=0,sum=0;
  for (int i=0;i<count;++i) {
    const double v=rise[i]+.5*((i ? rise[i-1]:0)+(i+1<count ? rise[i+1]:0));
    novelty[i+1]=v; sum+=v;
    if (i>=12) peak=std::max(peak,v);
  }
  if (peak<.25) return {};
  const double threshold=std::max({.22,peak*.10,2.1*sum/count});
  Hits out;
  for (int i=1;i<=count;++i) {
    const double l=novelty[i-1],v=novelty[i],r=novelty[i+1];
    if (v<threshold || v<=l || v<r) continue;
    const double t=(i-1+.5*(l-r)/(l-2*v+r))/hz;
    Hit hit{t,std::sqrt(std::min(1.,v/peak))};
    if (!out.empty() && t-out.back().time<.065) {
      if (hit.weight>out.back().weight) out.back()=hit;
    } else out.push_back(hit);
  }
  return out;
}

// A second pass for quiet, repeated attacks masked by sustained tones.
// Measure positive spectral changes against neighbouring bins, independently
// in each excerpt. All FFT work happens on the analysis worker.
inline Hits spectralHits(const Input& in,int part,const std::atomic<bool>& cancel) {
  constexpr int n=512,hopHz=100;
  const unsigned stride=in.rate/8000;
  const unsigned samples=in.frames/stride;
  const auto* src=in.pcm.data()+part*in.stride();
  std::vector<std::array<float,2>> pcm(samples);
  for (unsigned j=0;j<samples;++j) {
    if (!(j%1024) && cancel.load()) return {};
    for (int c=0;c<in.channels;++c) {
      int sum=0;
      for (unsigned k=0;k<stride;++k) sum+=src[(j*stride+k)*in.channels+c];
      pcm[j][c]=float(sum)/stride;
    }
  }
  signalsmith::linear::SimpleFFT<float> fft(n);
  std::array<float,n> x{},zero{},re{},im{},window{};
  for (int i=0;i<n;++i) window[i]=float(.5-.5*std::cos(6.28318530718*i/n));
  const int count=int(uint64_t(in.frames)*hopHz/in.rate);
  std::vector<float> flux(count);
  std::array<float,n/2> old{};
  float maxBin=0,peak=0;
  for (int h=0;h<count;++h) {
    if (cancel.load()) return {};
    const unsigned start=uint64_t(h)*in.rate/(hopHz*stride);
    if (start+n>samples) break;
    std::array<float,n/2> bins{};
    for (int c=0;c<in.channels;++c) {
      for (int j=0;j<n;++j) x[j]=window[j]*pcm[start+j][c];
      fft.fft(x.data(),zero.data(),re.data(),im.data());
      for (int j=1;j<n/2;++j) bins[j]+=re[j]*re[j]+im[j]*im[j];
    }
    maxBin*=.99f;
    for (auto& v:bins) { v=std::sqrt(v); maxBin=std::max(maxBin,v); }
    if (h && maxBin>n*2) {
      for (int j=2;j<n/2-1;++j) {
        const auto prev=std::max({old[j-1],old[j],old[j+1]});
        flux[h]+=std::max(0.f,bins[j]-prev-maxBin*.006f);
      }
      peak=std::max(peak,flux[h]);
    }
    old=bins;
  }
  if (peak<=0) return {};
  Hits out;
  for (int i=1;i<count-1;++i) {
    const auto v=flux[i];
    if (v<=flux[i-1] || v<flux[i+1] || v<peak*.09) continue;
    const int a=std::max(0,i-20),z=std::min(count,i+21);
    double avg=0;
    for (int j=a;j<z;++j) avg+=flux[j];
    if (v<2.5*avg/(z-a)) continue;
    const double delta=.5*(flux[i-1]-flux[i+1])/(flux[i-1]-2.*v+flux[i+1]);
    const double t=(i+delta-.5)/hopHz+.5*n*stride/in.rate;
    Hit hit{t,std::sqrt(v/peak)};
    if (!out.empty() && t-out.back().time<.065) {
      if (hit.weight>out.back().weight) out.back()=hit;
    } else out.push_back(hit);
  }
  return out;
}

// Score recurring inter-onset distances. Weight direct evidence more than
// the second and third recurrence. Isolated pairs cannot establish a pulse.
struct Pulse {
  static constexpr int bins=2000;
  std::array<double,bins> pairs{};
  // Direct neighbours provide independent evidence for the simplest pulse
  // when small variations make every third onset line up more precisely.
  std::array<double,601> adjacent{};
  double power=0;
  int count=0;
  void add(const Hits& hits,double from,double to) {
    for (size_t i=0;i<hits.size();++i) {
      if (hits[i].time<from || hits[i].time>=to) continue;
      ++count;
      power+=hits[i].weight*hits[i].weight;
      for (size_t j=i+1;j<hits.size() && hits[j].time<to;++j) {
        const int lag=int(std::lround(400*(hits[j].time-hits[i].time)));
        if (lag>=bins-12) break;
        if (lag<12) continue;
        if (j==i+1) {
          for (int k=std::max(109,lag-20);k<=std::min(600,lag+20);++k) {
            const double error=(lag-k)/21.;
            adjacent[k]+=hits[i].weight*hits[j].weight*(1-error*error);
          }
        }
        // A 30 ms parabolic kernel tolerates small timing differences.
        for (int d=-11;d<=11;++d)
          pairs[lag+d]+=hits[i].weight*hits[j].weight*(1.-d*d/144.);
      }
    }
  }
  double period() const {
    if (count<4 || power<=0) return 0;
    const int neighbor=int(std::max_element(adjacent.begin(),adjacent.end())-adjacent.begin());
    if (adjacent[neighbor]>.48*power) return neighbor/400.;
    double best=0,background=0;
    int index=0;
    for (int i=109;i<=600;++i) {
      background+=pairs[i];
      const double score=pairs[i]+.42*pairs[2*i]+.22*pairs[3*i];
      if (pairs[i]>.21*power && score>best*1.004) { best=score; index=i; }
    }
    // A dense set of unrelated peaks (e.g. hiss) matches almost any lag.
    // Demand both an absolute minimum and contrast over that background.
    const double contrast=count<20 ? .46:.37;
    return best>=std::max(.50*power,contrast*power+1.5*background/492) ? index/400.:0;
  }
};

// Fit multiple beat spans to sub-hop precision. Never count the gap between
// the end of one excerpt and the beginning of another as a beat interval.
inline double refine(const std::array<Hits,3>& hits,double period) {
  for (int pass=0;pass<2;++pass) {
    double sum=0,weight=0;
    for (const auto& part:hits) for (size_t i=0;i<part.size();++i)
      for (size_t j=i+1;j<part.size();++j) {
        const double span=part[j].time-part[i].time;
        const double beats=std::round(span/period);
        if (beats<1) continue;
        const double error=std::abs(span-beats*period);
        const double window=std::min(period*.18,.026+span*(pass ? .001:.005));
        if (error>=window) continue;
        const double w=part[i].weight*part[j].weight*(1-error/window);
        sum+=w*span*beats;
        weight+=w*beats*beats;
      }
    if (weight>0) period=sum/weight;
  }
  return period;
}
} // namespace detail

inline Result detect(const Input& in,const std::atomic<bool>& cancel,
                     std::array<detail::Hits,3>* keep=nullptr) {
  if (!in.parts || cancel.load() || in.rate<8000 || in.rate>192000 ||
      (in.parts!=1 && in.parts!=3) || (in.channels!=1 && in.channels!=2) ||
      in.frames<in.rate*3/2 || in.frames>std::min(in.rate*24u,2304000u) ||
      in.pcm.size()!=in.stride()*in.parts) return {};
  const double duration=double(in.frames)/in.rate;
  for (bool fallback:{false,true}) {
    std::array<detail::Hits,3> hits;
    detail::Pulse all,early,late;
    for (int i=0;i<in.parts;++i) {
      hits[i]=fallback ? detail::spectralHits(in,i,cancel):detail::onsets(in,i,cancel);
      if (cancel.load()) return {};
      all.add(hits[i],0,duration);
      if (!i) early.add(hits[i],0,in.parts==1 ? duration/2:duration);
      if (i==in.parts-1) late.add(hits[i],in.parts==1 ? duration/2:0,duration);
    }
    const double left=early.period(),right=late.period();
    if (left && right) {
      const double ratio=std::max(left,right)/std::min(left,right);
      if (ratio>1.045 && std::abs(ratio-2)>.09) return {State::varies};
    }
    const double period=all.period();
    if (!period) continue;
    const double bpm=60/detail::refine(hits,period);
    if (keep) *keep=std::move(hits);
    return {fallback ? State::estimate:State::found,bpm};
  }
  return {State::unclear};
}
} // namespace touch::tempo
