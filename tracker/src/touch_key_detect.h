#pragma once
#include "touch_key_input.h"
#include <signalsmith-linear/fft.h>
#include <atomic>
#include <numeric>

namespace touch::music {

// Source tonality, never a MIDI note. Scores are heuristic and deliberately
// never presented as probabilities. Major and relative minor share a pitch set.
enum class State { shortClip, weak, sparse, split, tuning, uncertain, suggest };
struct Result {
  State state=State::shortClip;
  EvolveKey choices[3]{};
  int count=0;
  int preferred=0; // keep the existing major/minor list order
};
namespace detail {
constexpr double tau=6.283185307179586;
struct Peak { double power,midi,mass; };
struct Frame {
  double rms=0,tonal=0;
  std::array<Peak,20> peaks{};
  int count=0;
};
inline int sizeFor(int frames) {
  int n=1;
  while (n<frames) n*=2;
  return n;
}
struct Spectrum {
  const int n;
  signalsmith::linear::SimpleFFT<float> fft;
  std::vector<float> window,x,zero,re,im,power;
  explicit Spectrum(int frames):n(sizeFor(frames)),fft(n),window(frames),
      x(n),zero(n),re(n),im(n),power(n/2) {
    for (int i=0;i<frames;++i) window[i]=float(.5-.5*std::cos(tau*i/frames));
  }
  Frame read(const Input& in,int index,const std::atomic<bool>& cancel) {
    Frame frame;
    std::fill(power.begin(),power.end(),0);
    const int low=int(std::ceil(65.*n/in.rate)),high=3200*n/in.rate;
    double energy=0;
    for (int c=0;c<in.channels;++c) {
      if (cancel.load()) return {};
      const auto* src=in.pcm.data()+index*in.stride()+c;
      double mean=0;
      for (int i=0;i<in.frames;++i) mean+=src[i*in.channels];
      mean/=in.frames;
      for (int i=0;i<in.frames;++i) {
        const double v=(src[i*in.channels]-mean)/32768.;
        energy+=v*v;
        x[i]=float(v)*window[i];
      }
      fft.fft(x.data(),zero.data(),re.data(),im.data());
      // Sum power, not PCM. Opposite polarity must not silence a key.
      for (int k=low-1;k<=high+1;++k) power[k]+=re[k]*re[k]+im[k]*im[k];
    }
    frame.rms=std::sqrt(energy/in.stride());
    if (frame.rms<.0005) return frame;
    double total=0,best=0;
    for (int k=low;k<=high;++k) {
      total+=power[k];
      if (power[k]>power[k-1] && power[k]>=power[k+1]) best=std::max(best,double(power[k]));
    }
    if (!best) return frame;
    for (int k=low;k<=high;++k) {
      const double v=power[k];
      if (v<=power[k-1] || v<power[k+1] || v<=best*.004 || v<=total*.001) continue;
      int pos=frame.count;
      while (pos && frame.peaks[pos-1].power<v) --pos;
      if (pos>=int(frame.peaks.size())) continue;
      if (frame.count<int(frame.peaks.size())) ++frame.count;
      for (int j=frame.count-1;j>pos;--j) frame.peaks[j]=frame.peaks[j-1];
      const double l=std::log(power[k-1]+1e-20),m=std::log(v+1e-20),r=std::log(power[k+1]+1e-20);
      const double delta=l+r<2*m ? .5*(l-r)/(l-2*m+r):0;
      const double hz=(k+delta)*in.rate/n;
      frame.peaks[pos]={v,69.+12.*std::log2(hz/440.),power[k-1]+v+power[k+1]};
    }
    for (int i=0;i<frame.count;++i) frame.tonal+=frame.peaks[i].mass/total;
    return frame;
  }
};

using Profile=std::array<double,12>;
inline Profile profile(const Frame& f,double offset) {
  Profile p{};
  for (int j=0;j<f.count;++j) {
    const auto& peak=f.peaks[j];
    const double pitch=peak.midi-offset;
    const int note=int(std::lround(pitch));
    const double tune=std::cos(.5*tau*(pitch-note));
    p[note%12]+=std::pow(peak.power,.35)*(peak.midi>84?.5:1.)*(.25+.75*tune*tune);
  }
  const double sum=std::accumulate(p.begin(),p.end(),0.);
  if (sum) for (auto& v:p) v/=sum;
  return p;
}
inline double distance(const Profile& a,const Profile& b) {
  double sum=0;
  for (int j=0;j<12;++j) sum+=std::abs(a[j]-b[j]);
  return sum*.5;
}
struct Candidate { int id; double inside,score; };
inline std::array<Candidate,24> rank(const Profile& p) {
  std::array<Candidate,24> result{};
  for (int id=0;id<24;++id) {
    const bool minor=id>=12;
    const auto mask=scalePresetMask(minor ? scaleMinor:scaleMajor);
    double inside=0;
    for (int k=0;k<12;++k) if (mask&(1u<<k)) inside+=p[(id+k)%12];
    const double triad=.60*p[id%12]+.25*p[(id+(minor ? 3:4))%12]+.15*p[(id+7)%12];
    result[id]={id,inside,inside+.75*triad};
  }
  std::sort(result.begin(),result.end(),[](auto a,auto b) {
    return a.score==b.score ? a.id<b.id:a.score>b.score;
  });
  return result;
}
inline EvolveKey key(int id) {
  return {uint8_t(id%12),uint8_t(id>=12 ? EvolveKey::Minor:EvolveKey::Major),0};
}
} // namespace detail

inline Result detect(const Input& in,const std::atomic<bool>& cancel) {
  using namespace detail;
  if (in.count<8 || in.count>Input::limit || in.rate<8000 || in.rate>192000 ||
      (in.channels!=1 && in.channels!=2) || in.frames!=(in.rate+2)/5 ||
      in.pcm.size()!=in.stride()*in.count || cancel.load()) return {};
  Spectrum spectrum(in.frames);
  std::array<Frame,Input::limit> frames{};
  double maximum=0;
  for (int i=0;i<in.count;++i) {
    if (cancel.load()) return {};
    frames[i]=spectrum.read(in,i,cancel);
    maximum=std::max(maximum,frames[i].rms);
  }
  int audible=0,used=0;
  double a=0,b=0,weight=0;
  for (int i=0;i<in.count;++i) {
    const auto& f=frames[i];
    if (f.rms<std::max(.0005,maximum*.05)) continue;
    ++audible;
    if (!f.count || f.tonal<.42) continue;
    for (int k=0;k<f.count;++k) {
      const auto& peak=f.peaks[k];
      const double w=std::sqrt(peak.power)/f.rms;
      a+=w*std::cos(tau*peak.midi);
      b+=w*std::sin(tau*peak.midi);
      weight+=w;
    }
    if (used!=i) frames[used]=f;
    ++used;
  }
  if (used<6 || used<audible*.35 || !weight) return {State::weak};
  const double offset=std::atan2(b,a)/tau, concentration=std::hypot(a,b)/weight;
  if (concentration<.48) return {State::weak};
  std::array<Profile,Input::limit> profiles{};
  Profile hist{},early{},late{};
  const int mid=used/2;
  for (int i=0;i<used;++i) {
    profiles[i]=profile(frames[i],offset);
    for (int k=0;k<12;++k) {
      const auto v=profiles[i][k];
      hist[k]+=v/used;
      if (i<mid) early[k]+=v/mid;
      else late[k]+=v/(used-mid);
    }
  }
  double variation=0;
  for (int i=0;i<used;++i) variation+=distance(profiles[i],hist)/used;
  const auto spread=std::count_if(hist.begin(),hist.end(),[](double v){return v>=.045;});
  if (spread<4 || variation<.09 || *std::max_element(hist.begin(),hist.end())>.56)
    return {State::sparse};
  const auto left=rank(early)[0],right=rank(late)[0];
  if (distance(early,late)>.46 && left.id!=right.id && left.inside>=.8 && right.inside>=.8)
    return {State::split};
  const auto ranked=rank(hist);
  const auto top=ranked[0];
  if (top.inside<.71) return {State::weak};
  if (std::abs(offset)>.35) return {State::tuning};
  // Always offer the pair, without choosing on behalf of the musician.
  const int major=top.id<12 ? top.id:(top.id+3)%12;
  const int minor=12+(major+9)%12;
  auto outside=[=](int id){ return id!=major && id!=minor; };
  Result out;
  out.state=top.score-ranked[1].score<.052 || concentration<.68 || outside(left.id) ||
            outside(right.id) ? State::uncertain:State::suggest;
  out.choices[0]=key(major);
  out.choices[1]=key(minor);
  out.count=2;
  out.preferred=top.id==minor ? 1:0;
  for (const auto& candidate:ranked) if (outside(candidate.id)) {
    if (top.score-candidate.score<.052) {
      out.choices[out.count++]=key(candidate.id);
      out.state=State::uncertain;
    }
    break;
  }
  return out;
}
} // namespace touch::music
