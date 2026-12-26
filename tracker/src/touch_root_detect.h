#pragma once
#include "project_instruments.h"
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <vector>

namespace touch::root {

// A suggestion describes the original PCM, in scientific pitch notation.
// A zero note means the user should choose manually.
struct Estimate {
  int midi=0;
  double hz=0;
  int cents=0;
  bool uncertain=false;
};

struct Input {
  int rate=0,channels=0,frames=0;
  std::vector<int16_t> pcm;
  // Verify a completed job even if an edit reused the PCM allocation.
  bool matches(const InstrumentSample& s) const {
    if (!s.data || !frames || !channels || int(s.channels)!=channels ||
        int(s.sampleRate)!=rate || s.start>=s.end) return false;
    const auto first=sampleFirst(s),last=sampleLast(s);
    if (last<=first || last>s.frameCount || last-first<unsigned(frames)) return false;
    const size_t size=size_t(frames)*channels;
    const int count=int(pcm.size()/size);
    for (int i=0;i<count;++i) {
      size_t start=first+uint64_t(last-first-frames)*i/std::max(1,count-1);
      const auto* src=s.data+start*channels;
      if (!std::equal(src,src+size,pcm.data()+size*i)) return false;
    }
    return count>0;
  }
  // Copy a bounded amount of audio while the editor still owns its buffer.
  // Never borrow a project pointer on the analysis thread.
  static Input copy(const InstrumentSample& s) {
    Input in;
    const auto first=sampleFirst(s),last=sampleLast(s);
    if (!s.data || (s.channels!=1 && s.channels!=2) || s.sampleRate<8000 ||
        s.sampleRate>192000 || s.start>=s.end || last<=first || last>s.frameCount) return in;
    in.rate=int(s.sampleRate);
    in.channels=s.channels;
    const auto length=last-first;
    in.frames=int(std::min(length,s.sampleRate*220/1000));
    if (in.frames<in.rate/25) return {};
    const int count=std::min(5,1+int((length-in.frames)/(in.frames/2))+(length>unsigned(in.frames)));
    const size_t size=size_t(in.frames)*in.channels;
    in.pcm.reserve(count*size);
    for (int i=0;i<count;++i) {
      size_t start=first+uint64_t(length-in.frames)*i/std::max(1,count-1);
      const auto* src=s.data+start*in.channels;
      in.pcm.insert(in.pcm.end(),src,src+size);
    }
    return in;
  }
};

namespace detail {
struct Observation {
  double power=0, hz=0, clarity=0;
};

// Normalized autocorrelation with a fixed comparison span. Prefer the
// shortest strong period, then check that the fundamental is actually
// present. A chord can repeat perfectly at a missing common subharmonic.
inline Observation analyze(const Input& in,size_t start,const std::atomic<bool>& cancel) {
  const int stride=std::max(1,in.rate/16000);
  const int n=in.frames/stride;
  const double rate=double(in.rate)/stride;
  std::vector<float> x(n);
  double mean=0;
  for (int i=0;i<n;++i) {
    int sum=0;
    for (int k=0;k<stride;++k) sum+=in.pcm[start+size_t(i*stride+k)*in.channels];
    x[i]=float(sum)/stride;
    mean+=x[i];
  }
  mean/=n;
  std::vector<double> energy(n+1,0.);
  for (int i=0;i<n;++i) {
    x[i]-=float(mean);
    energy[i+1]=energy[i]+double(x[i])*x[i];
  }
  Observation obs;
  obs.power=energy[n]/n;
  if (obs.power<16.) return obs;
  const int minLag=std::max(4,int(rate/4000.));
  const int maxLag=std::min(n/4,int(std::ceil(rate/26.)));
  const int span=n-maxLag-1;
  std::vector<double> corr(maxLag+2);
  double best=0;
  for (int lag=minLag-1;lag<=maxLag+1;++lag) {
    if ((lag%32)==0 && cancel.load(std::memory_order_relaxed)) return {};
    double cross=0;
    for (int i=0;i<span;++i) cross+=x[i]*x[i+lag];
    corr[lag]=cross/std::sqrt(std::max(1.,energy[span]*(energy[span+lag]-energy[lag])));
    if (lag>=minLag && lag<=maxLag) best=std::max(best,corr[lag]);
  }
  for (int k=minLag;k<=maxLag;++k) {
    const double a=corr[k-1],b=corr[k],c=corr[k+1];
    if (b<=a || b<c || b<.68) continue;
    const double delta=.5*(a-c)/(a-2*b+c);
    const double peak=b+.25*(c-a)*delta;
    if (peak<std::max(.86,best-.04)) continue;
    // Parabolic interpolation biases the top octave at low sample rates.
    // Use the local sinusoid's phase when a cycle has only a few samples.
    const double omega=6.283185307179586/(k+delta);
    const double fine=k>10 ? delta:std::atan((c-a)/(2*b*std::sin(omega)))/omega;
    const double hz=rate/(k+fine);
    if (hz<26 || hz>4000) continue;
    // Confirm against the original rate, including stereo sources where
    // summing the channels would cancel a real note. Hann weighting
    // suppresses leakage from nearby partials. Reject alias peaks.
    const int m=in.frames;
    const double tau=6.283185307179586;
    const double w=tau*hz/in.rate, co=std::cos(w),si=std::sin(w);
    double re=0,im=0,power=0,weight=0,cs=1,sn=0;
    for (int i=0;i<m;++i) {
      const double sample=in.pcm[start+size_t(i)*in.channels]-mean;
      const double window=1.-std::cos(tau*i/m);
      re+=window*sample*cs;
      im+=window*sample*sn;
      power+=window*sample*sample;
      weight+=window;
      const double t=cs*co-sn*si;
      sn=sn*co+cs*si; cs=t;
    }
    const double fraction=2*(re*re+im*im)/std::max(1.,power*weight);
    if (fraction<.035) continue;
    obs.hz=hz;
    obs.clarity=std::min(peak,fraction<.12 ? .9:1.);
    return obs;
  }
  return obs;
}
} // namespace detail

inline Estimate detect(const Input& in,const std::atomic<bool>& cancel) {
  if (in.pcm.empty() || (in.channels!=1 && in.channels!=2) ||
      in.rate<8000 || in.rate>192000 || in.frames<in.rate/25 || in.frames>in.rate*220/1000)
    return {};
  std::array<detail::Observation,10> windows{};
  int count=0;
  double loudest=0;
  const size_t size=size_t(in.frames)*in.channels;
  if (in.pcm.size()%size || in.pcm.size()/size>5) return {};
  for (size_t i=0;i<in.pcm.size();i+=size) {
    for (int channel=0;channel<in.channels;++channel) {
      if (cancel.load()) return {};
      auto& sample=windows[count++];
      sample=detail::analyze(in,i+channel,cancel);
      loudest=std::max(loudest,sample.power);
    }
  }
  double total=0,good=0,pitch=0,clarity=0,low=128,high=0;
  for (const auto& sample:windows) {
    if (sample.power<std::max(16.,loudest*.01)) continue;
    const double weight=std::sqrt(sample.power);
    total+=weight;
    if (!sample.hz) continue;
    const double key=69+12*std::log2(sample.hz/440.);
    low=std::min(low,key); high=std::max(high,key);
    pitch+=key*weight;
    clarity+=sample.clarity*weight;
    good+=weight;
  }
  if (!good || good<total*.62 || high-low>.65 || cancel.load()) return {};
  pitch/=good;
  const int note=int(std::lround(pitch));
  const int cents=int(std::lround((pitch-note)*100));
  if (note<12 || note>119) return {};
  return {note,440.*std::exp2((pitch-69)/12.),cents,
          clarity<.94*good || good<.9*total || high-low>.25 || std::abs(cents)>=30 ||
          in.frames<in.rate/12};
}
} // namespace touch::root
