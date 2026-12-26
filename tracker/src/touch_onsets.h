#pragma once
#include "phrase_evolve.h"
#include "synth/sample_transient.h"
#include <algorithm>
#include <chrono>
#include <future>
#include <vector>

namespace touch::onsets {
struct Peak { uint32_t frame; float weight; };

// Each worker owns a small, zero-padded copy. Read channels separately so
// out-of-phase stereo cannot cancel a transient. The detector's hop is 512
// frames. Locate the steepest short energy rise around that coarse estimate.
struct Chunk {
  uint32_t first,end,rate,stride,margin;
  std::vector<int16_t> pcm[2];
  Chunk(const InstrumentSample& s,uint32_t cursor) {
    rate=s.sampleRate;
    // Keep the 1024-point detector's time window useful on high-rate PCM.
    // The final fine search still uses the original samples.
    stride=1+(rate-1)/48000;
    margin=2048*stride;
    first=cursor;
    const auto lo=sampleFirst(s),hi=sampleLast(s);
    end=first+std::min({hi-first,262144u,rate*6});
    const auto before=std::min(first-lo,margin),after=std::min(hi-end,margin);
    for (int c=0;c<s.channels;++c) {
      auto& v=pcm[c];
      v.resize(end-first+2*margin);
      for (uint32_t i=first-before;i<end+after;++i)
        v[i-(first-before)+margin-before]=s.data[size_t(i)*s.channels+c];
    }
  }
  static uint32_t refine(const std::vector<int16_t>& data,uint32_t f,uint32_t width,uint32_t radius) {
    // All candidates passed here have at least 1024 frames of context.
    uint32_t left=f-radius,right=f+radius;
    auto energy=[&](uint32_t i){return int64_t(data[i])*data[i];};
    int64_t before=0,after=0,best=0;
    for (uint32_t i=0;i<width;++i) {
      before+=energy(left-width+i);
      after+=energy(left+i);
    }
    uint32_t chosen=0;
    for (uint32_t i=left;i<=right;++i) {
      if (after-before>best) { best=after-before; chosen=i; }
      before+=energy(i)-energy(i-width);
      after+=energy(i+width)-energy(i);
    }
    if (!chosen) return 0;
    // For an isolated impulse, several windows can tie. Move to the first
    // audible frame within that short window, keeping the attack.
    int peak=0;
    for (uint32_t i=chosen;i<chosen+width;++i) peak=std::max(peak,std::abs(int(data[i])));
    if (!peak) return 0;
    while (std::abs(int(data[chosen]))*10<peak) ++chosen;
    return chosen;
  }
  std::vector<Peak> scan() {
    std::vector<Peak> points;
    for (auto& data:pcm) {
      if (data.empty()) continue;
      InstrumentSample s{};
      std::vector<int16_t> reduced;
      if (stride>1) {
        reduced.resize(data.size()/stride);
        for (size_t j=0;j<reduced.size();++j) {
          int sum=0;
          for (uint32_t k=0;k<stride;++k) sum+=data[j*stride+k];
          reduced[j]=int16_t(sum/int(stride));
        }
      }
      auto& probe=stride==1?data:reduced;
      s.channels=1; s.data=probe.data(); s.frameCount=uint32_t(probe.size()); s.sampleRate=rate/stride;
      uint32_t frames[128];
      uint8_t count=0;
      float strength[128];
      if (sampleDetectTransients(&s,0,s.frameCount,128,99,frames,&count,strength)) continue;
      for (unsigned i=0;i<count;++i) {
        const auto f=frames[i];
        if (f<1024 || f+1024>=s.frameCount) continue;
        const auto onset=refine(data,f*stride,std::clamp(rate/1000,4u,192u),640*stride);
        if (onset<margin || onset-margin>=end-first) continue;
        points.push_back({first+(onset-margin),strength[i]});
      }
    }
    return points;
  }
};

inline OnsetBank bank(std::vector<Peak> peaks,uint32_t rate,uint32_t source) {
  OnsetBank out{};
  out.source=source;
  std::sort(peaks.begin(),peaks.end(),[](auto a,auto b){
    return a.weight==b.weight ? a.frame<b.frame:a.weight>b.weight;
  });
  const auto gap=std::max(1u,rate/20);
  std::vector<Peak> keep;
  for (auto p:peaks) {
    bool close=false;
    for (auto other:keep)
      if (std::max(p.frame,other.frame)-std::min(p.frame,other.frame)<gap) {close=true; break;}
    if (!close && p.weight>0) keep.push_back(p);
    if (keep.size()==OnsetBank::capacity) break;
  }
  std::sort(keep.begin(),keep.end(),[](auto a,auto b){return a.frame<b.frame;});
  for (auto p:keep) {
    out.frame[out.count]=p.frame;
    out.strength[out.count++]=uint8_t(std::clamp(std::lround(100.*p.weight/peaks.front().weight),1l,100l));
  }
  return out;
}

// Start at most one block per display update. Never join a running worker
// on a tap. Revalidate the source and current selection before publishing.
class Scanner {
  std::future<std::vector<Peak>> job;
  std::vector<Peak> peaks;
  int current=-1;
  uint32_t source=0,cursor=0;
  bool wanted[PROJECT_MAX_INSTRUMENTS]{};
  bool valid(const Project& p) const {
    if (current<0 || !wanted[current]) return false;
    const auto& inst=p.instruments[current];
    return inst.type==InstrumentType::Sample && inst.chip.sample.data &&
           sampleMotion::onsetSource(inst.chip.sample)==source;
  }
 public:
  static void mark(const Phrase& ph,const EvolveSettings& e,bool* slots) {
    if (!e.range.transient || e.frozen) return;
    for (int i=0;i<ph.steps();++i)
      if (e.selected(i) && ph.rows[i].instrument<PROJECT_MAX_INSTRUMENTS)
        slots[ph.rows[i].instrument]=true;
  }
  void request(const Project& p,int draft=-1,const EvolveSettings* edit=nullptr) {
    std::fill_n(wanted,PROJECT_MAX_INSTRUMENTS,false);
    for (int i=0;i<PROJECT_MAX_PHRASES;++i) {
      const auto& ph=p.phrases[i];
      mark(ph,i==draft && edit?*edit:ph.evolve,wanted);
    }
  }
  bool poll(Project& p) {
    if (job.valid()) {
      if (job.wait_for(std::chrono::seconds(0))!=std::future_status::ready) return false;
      auto result=job.get();
      if (valid(p)) peaks.insert(peaks.end(),result.begin(),result.end());
      else current=-1;
    }
    if (!valid(p)) {
      current=-1;
      peaks.clear();
      for (int i=0;i<PROJECT_MAX_INSTRUMENTS;++i) if (wanted[i]) {
        wanted[i]=false;
        const auto& inst=p.instruments[i];
        if (inst.type!=InstrumentType::Sample) continue;
        const auto& s=inst.chip.sample;
        if (!sampleMotion::fromSample(s).valid() || (s.channels!=1 && s.channels!=2) ||
            s.sampleRate>768000) continue;
        source=sampleMotion::onsetSource(s);
        if (source==p.onsets[i].source) continue;
        current=i;
        wanted[i]=true;
        cursor=sampleFirst(s);
        break;
      }
    }
    if (current<0) return false;
    const auto& s=p.instruments[current].chip.sample;
    if (cursor>=sampleLast(s)) {
      p.onsets[current]=bank(std::move(peaks),s.sampleRate,source);
      wanted[current]=false;
      current=-1;
      return true;
    }
    Chunk chunk(s,cursor);
    cursor=chunk.end;
    job=std::async(std::launch::async,[part=std::move(chunk)]() mutable {return part.scan();});
    return false;
  }
};
} // namespace touch::onsets
