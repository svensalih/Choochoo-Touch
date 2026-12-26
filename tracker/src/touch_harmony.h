#pragma once
#include "touch_beat_chop.h"
#include <chrono>
#include <future>
#include <memory>

namespace touch::harmony {
// See tools/ambr_harmonic_study/analysis.js for the two listening experiments.
// Everything in this section runs on private PCM. Only interior points leave it.
using Profile=music::detail::Profile;
struct Frame {
  Profile p{};
  bool usable=false;
};
struct Side {
  Profile p{};
  double spread=0;
  bool read(const Frame* centre,int step) {
    int used=0;
    for (int j=2;j<=5;++j) {
      const auto& f=centre[step*j];
      if (!f.usable) continue;
      for (int k=0;k<12;++k) p[k]+=f.p[k];
      ++used;
    }
    if (used<3) return false;
    for (auto& v:p) v/=used;
    for (int j=2;j<=5;++j) {
      const auto& f=centre[step*j];
      if (f.usable) spread+=music::detail::distance(f.p,p)/used;
    }
    return true;
  }
  int triad() const {
    int best=-1;
    double score=0,second=0,weak=0;
    for (int i=0;i<24;++i) {
      const double a=p[i%12],b=p[(i+(i>=12?3:4))%12],c=p[(i+7)%12];
      const double sum=a+b+c;
      if (sum>score) {
        best=i; second=score; score=sum; weak=std::min({a,b,c});
      } else second=std::max(second,sum);
    }
    return weak>=.105 && score>=.76 && score-second>=.09 ? best:-1;
  }
};

struct Candidate { uint32_t pos; double score; };
struct Cuts {
  uint32_t points[PROJECT_SAMPLE_MAX_SLICES]{};
  int count=0; // includes the first (trim) boundary. 129 means overflow.
  bool valid() const { return count>=2 && count<=PROJECT_SAMPLE_MAX_SLICES; }

  void collect(const std::vector<Candidate>& hits,uint32_t rate,uint32_t first) {
    std::vector<Candidate> peaks;
    for (size_t i=0;i<hits.size();) {
      size_t end=i+1;
      double top=hits[i].score;
      while (end<hits.size() && hits[end].pos-hits[i].pos<rate*.24)
        top=std::max(top,hits[end++].score);
      size_t a=i,b=end-1;
      while (hits[a].score<top-.015) ++a;
      while (hits[b].score<top-.015) --b;
      peaks.push_back({hits[a].pos+(hits[b].pos-hits[a].pos+1)/2,top});
      i=end;
    }
    std::sort(peaks.begin(),peaks.end(),[](auto a,auto b){
      return a.score==b.score ? a.pos<b.pos:a.score>b.score;
    });
    count=1;
    points[0]=first;
    for (const auto& hit:peaks) {
      bool near=false;
      for (int k=1;k<count;++k)
        if (std::abs(int64_t(points[k])-hit.pos)<rate*.32) { near=true; break; }
      if (near) continue;
      if (count==PROJECT_SAMPLE_MAX_SLICES) { ++count; return; }
      points[count++]=hit.pos;
    }
    std::sort(points,points+count);
  }
  // Optional alignment never inserts a cut, moves trim, or wraps before beat 1.
  void render(InstrumentSample& s,const SampleMusic& music,bool align) const {
    s.slice=0;
    std::fill_n(s.sliceBounds,PROJECT_SAMPLE_MAX_SLICES,0u);
    if (!valid()) return;
    std::copy_n(points,count,s.sliceBounds);
    s.slice=sampleEncodeSlice(sliceModeEqual,count);
    s.stretchMode=0;
    if (!align || !music.milliBpm || !music.valid()) return;
    const uint32_t last=sampleLast(s);
    sampleMotion::BeatGrid grid{music.first,s.sampleRate,music.milliBpm,4};
    for (int i=1;i<count;++i) {
      const uint32_t pos=points[i];
      const auto j=pos<=music.first?0:grid.lastAt(pos);
      const auto a=grid.frame(j),b=grid.frame(j+1);
      const auto nearest=a+b<uint64_t(pos)*2 ? b:a;
      if (nearest>s.sliceBounds[i-1] && nearest<(i+1<count ? points[i+1]:last) &&
          std::abs(int64_t(nearest)-pos)<=s.sampleRate/20)
        s.sliceBounds[i]=uint32_t(nearest);
    }
  }
};
struct Result { Cuts strict,more; };
struct Snapshot {
  std::atomic<bool> stop{false};
  uint32_t first=0,rate=0,channels=0;
  std::vector<int16_t> pcm;

  Result analyse() const {
    using namespace music::detail;
    music::Input in;
    in.rate=rate; in.frames=(rate+2)/5; in.channels=channels; in.count=1;
    const auto hop=(rate+12)/25;
    if (rate<8000 || rate>192000 || (channels!=1 && channels!=2) ||
        pcm.size()/channels<size_t(in.frames)) return {};
    const size_t n=1+(pcm.size()/channels-in.frames)/hop;
    in.pcm.resize(in.stride());
    Spectrum spectrum(in.frames);
    std::vector<music::detail::Frame> spectra(n);
    double x=0,y=0,peak=0;
    for (size_t i=0;i<n;++i) {
      if (stop.load()) return {};
      std::copy_n(pcm.data()+i*hop*channels,in.stride(),in.pcm.data());
      const auto& f=spectra[i]=spectrum.read(in,0,stop);
      peak=std::max(peak,f.rms);
      if (f.tonal<.42) continue;
      for (int j=0;j<f.count;++j) {
        const auto& z=f.peaks[j];
        x+=std::sqrt(z.power)*std::cos(tau*z.midi);
        y+=std::sqrt(z.power)*std::sin(tau*z.midi);
      }
    }
    const auto offset=std::atan2(y,x)/tau;
    std::vector<harmony::Frame> frames(n);
    for (size_t i=0;i<n;++i) {
      const auto& f=spectra[i];
      if (f.tonal<.42 || f.rms<std::max(.0005,peak*.05)) continue;
      auto& p=frames[i].p;
      p=profile(f,offset);
      frames[i].usable=std::count_if(p.begin(),p.end(),[](double v){return v>=.1;})>=2;
    }
    std::vector<Candidate> strict,more;
    for (size_t i=5;i+5<n;++i) {
      if (stop.load()) return {};
      Side l,r;
      if (!l.read(&frames[i],-1) || !r.read(&frames[i],1)) continue;
      double change=distance(l.p,r.p)-l.spread-r.spread;
      if (change<.28) continue;
      Candidate hit{uint32_t(first+i*hop+in.frames/2),change};
      more.push_back(hit);
      const int a=l.triad(),b=r.triad();
      if (a>=0 && b>=0 && a!=b) strict.push_back(hit);
    }
    Result result;
    result.strict.collect(strict,rate,first);
    result.more.collect(more,rate,first);
    return result;
  }
};

// UI-owned analysis. Copy and verify bounded blocks between UI frames. The
// previous job may be winding down on a fast Cancel -> reopen. Drain it
// without waiting before launching the next one.
class Analysis {
 public:
  enum State { idle,copying,working,checking,ready,failed,stale };
  State state=idle;
  Result result{};
  SampleMusic music{};
  int seconds=0;
  bool busy() const { return state==copying || state==working || state==checking; }

  void cancel() {
    if (input) input->stop=true;
    input.reset();
    state=idle;
  }
  bool matches(const InstrumentSample& s,uint64_t rev) const {
    return s.data==owner && revision==rev && sampleFirst(s)==first && sampleLast(s)==last &&
      s.channels==channels && s.sampleRate==rate && music.source==source::identity(s);
  }
  enum Start { started,invalid,tooShort,tooLong,noMemory };
  Start begin(int slot,const InstrumentSample& s,uint64_t rev) {
    cancel();
    result={};
    music=source::library.get(slot,s).data;
    if (!music.source) return invalid;
    rate=s.sampleRate; channels=s.channels;
    first=sampleFirst(s); last=sampleLast(s); revision=rev; owner=s.data;
    const size_t maxWords=8*1024*1024;
    seconds=int(std::min<size_t>(60,maxWords/channels/rate));
    if (last-first<rate) return tooShort;
    if (last-first>uint32_t(seconds)*rate) return tooLong;
    words=size_t(last-first)*channels;
    try {
      input=std::make_shared<Snapshot>();
      input->first=first; input->rate=rate; input->channels=channels;
      input->pcm.reserve(words);
      state=copying;
      return started;
    } catch (...) { cancel(); return noMemory; }
  }
  bool poll(const InstrumentSample& s,uint64_t rev) {
    if (state==idle || state==stale || state==failed) return false;
    if (!matches(s,rev)) { cancel(); state=stale; return true; }
    if (!busy()) return false;
    const auto* data=s.data+size_t(first)*channels;
    constexpr size_t block=128*1024; // 256 KiB per UI tick
    try {
      if (state==copying) {
        const size_t start=input->pcm.size(),end=std::min(start+block,words);
        if (end>start) input->pcm.insert(input->pcm.end(),data+start,data+end);
        if (end<words) return false;
        if (job.valid()) {
          if (job.wait_for(std::chrono::seconds(0))!=std::future_status::ready) return false;
          job={}; // already finished and cancelled
        }
        job=std::async(std::launch::async,[snapshot=input]() mutable {
          // A cancelled future can outlive its task. Release the PCM on exit.
          auto active=std::move(snapshot);
          return active->analyse();
        });
        state=working;
        return false;
      }
      if (state==working) {
        if (job.wait_for(std::chrono::seconds(0))!=std::future_status::ready) return false;
        result=job.get();
        checked=0;
        state=checking;
      }
      const size_t n=std::min(block,words-checked);
      if (std::memcmp(data+checked,input->pcm.data()+checked,n*sizeof(int16_t))) {
        cancel(); state=stale; return true;
      }
      checked+=n;
      if (checked<words) return false;
      input.reset(); state=ready;
    } catch (...) { cancel(); state=failed; }
    return true;
  }
 private:
  const int16_t* owner=nullptr;
  uint64_t revision=0;
  uint32_t first=0,last=0,rate=0,channels=0;
  size_t checked=0,words=0;
  std::shared_ptr<Snapshot> input;
  std::future<Result> job;
};
} // namespace touch::harmony
