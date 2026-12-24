#pragma once

#include "../chipnomad_lib.h"
#include <algorithm>
#include <cmath>
#include <cstring>

// Owned by a single playback engine, outside the project snapshots and UI.
// Each bank belongs to one track and instrument. A new transport marks banks
// stale in constant time. Only the next touched bank needs clearing.
class SampleAgeMemory {
  struct Entry {
    uint32_t when;
    float wear;
    uint32_t played;
  };
  struct Bank {
    uint32_t epoch;
    uint32_t recent;
    Entry region[PROJECT_SAMPLE_MAX_SLICES];
  };
  Bank banks_[PROJECT_MAX_TRACKS][PROJECT_MAX_INSTRUMENTS]{};
  uint32_t epoch_=1;
  uint32_t now_=0; // 256 units per transport tick, 24 ticks per beat
 public:
  SampleAgeReading last[PROJECT_MAX_TRACKS]{};
  void begin() {
    ++epoch_;
    now_=0;
    for (auto& reading:last) reading={};
  }
  void advance() { now_+=256; }

  // Derive the modulation phase without drawing from the sequencer RNG.
  uint32_t phaseKey(unsigned track,unsigned instrument,unsigned region) const {
    return SampleAgeFreeze::key(now_>>8,track,instrument,region);
  }

  // Read only with the render callback excluded. No allocation or I/O.
  bool capture(unsigned index, SampleAgeFreeze& result) const {
    if (index>=PROJECT_MAX_INSTRUMENTS) return false;
    bool any=false;
    for (int t=0;t<PROJECT_MAX_TRACKS;t++) {
      const auto& bank=banks_[t][index];
      if (bank.epoch!=epoch_ || !bank.recent) continue;
      for (int r=0;r<PROJECT_SAMPLE_MAX_SLICES;r++)
        result.hit[t][r]=bank.region[r].played;
      result.last[t]=last[t].instrumentPlusOne==index+1 && last[t].chop
        ? last[t].chop:uint8_t(bank.recent);
      any=true;
    }
    return any;
  }

  void clear(unsigned index) {
    for (auto& track:banks_) track[index].epoch=0;
    for (auto& reading:last) if (reading.instrumentPlusOne==index+1) reading={};
  }

  void resume(unsigned index,const SampleAgeFreeze& held) {
    for (int t=0;t<PROJECT_MAX_TRACKS;++t) {
      auto& bank=banks_[t][index];
      bank.epoch=epoch_;
      bank.recent=held.last[t];
      for (int r=0;r<PROJECT_SAMPLE_MAX_SLICES;++r) {
        auto value=held.hit[t][r];
        bank.region[r]={now_,SampleAgeFreeze::wear(value),value};
      }
    }
  }

  // Changing the source or its region layout invalidates every track using
  // it. Parameter edits and bypass preserve the history.
  void reconcile(const Project& oldProject,const Project& next) {
    for (int i=0;i<PROJECT_MAX_INSTRUMENTS;++i) {
      const auto& a=oldProject.instruments[i];
      if (a.type!=InstrumentType::Sample || !a.chip.sample.age.amount) continue;
      const auto& b=next.instruments[i];
      const auto& x=a.chip.sample;
      if (b.type==InstrumentType::Sample) {
        const auto& y=b.chip.sample;
        if (y.age.amount && x.data==y.data && x.frameCount==y.frameCount &&
            x.start==y.start && x.end==y.end && x.trimFirst==y.trimFirst &&
            x.trimLast==y.trimLast && x.slice==y.slice &&
            !std::memcmp(x.sliceBounds,y.sliceBounds,sizeof(x.sliceBounds))) {
          if (a.ageFreeze.reset!=b.ageFreeze.reset) clear(i);
          else if (a.ageFreeze.active(x) && !b.ageFreeze.active(y)) resume(i,a.ageFreeze);
          continue;
        }
      }
      clear(i);
    }
  }

  // Return the state BEFORE this attack. No updates for silent notes.
  float hit(int track,int instrument,int region,int level,int recovery,int delay,int frames) {
    if (level<=0 || unsigned(track)>=PROJECT_MAX_TRACKS ||
        unsigned(instrument)>=PROJECT_MAX_INSTRUMENTS || unsigned(region)>=PROJECT_SAMPLE_MAX_SLICES)
      return 0.f;
    auto& bank=banks_[track][instrument];
    if (bank.epoch!=epoch_) {
      std::memset(bank.region,0,sizeof(bank.region));
      bank.epoch=epoch_;
    }
    bank.recent=region+1;
    auto& e=bank.region[region];
    const uint32_t when=now_+(frames>0 ? uint32_t(256LL*std::clamp(delay,0,frames)/frames):0);
    const uint32_t halfLife=(96u*256u)<<std::clamp(recovery,0,3);
    const float prior=e.wear*std::exp2(-float(when-e.when)/halfLife);
    const float v=std::min(level,int(PHRASE_VOLUME_MAX))/float(PHRASE_VOLUME_MAX);
    e={when,1.f-(1.f-prior)*std::exp(-.52f*v*v),SampleAgeFreeze::pack(now_>>8,prior)};
    return prior;
  }
};
