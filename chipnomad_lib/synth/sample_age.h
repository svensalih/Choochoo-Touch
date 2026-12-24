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
    // Hits needs the whole transport plus eight fractional bits. The
    // low 24 bits in played are a repeatable DSP key, never an age clock.
    uint64_t when;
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
  uint64_t tick_=0; // 24 transport ticks per beat. Independent of pattern position.
  // Hits stores the wear added by the last attack. A meter read must never
  // spend that wear or advance its timestamp. The next attack uses the same
  // curve, with the extra 1/256-tick offset of its actual onset.
  static float hitsValue(const Entry& e,uint64_t now,int recovery) {
    if (!e.wear || recovery==9) return e.wear;
    // A hit staged by Drift may be up to one tick ahead of the meter.
    // Avoid unsigned underflow while keeping modular clock arithmetic.
    if (e.when-now<=256u) return e.wear;
    const uint32_t halfLife=(96u*256u)<<std::clamp(recovery,0,8);
    return e.wear*std::exp2(-float(now-e.when)/halfLife);
  }
  // Time uses when as a start tick and wear as a started flag. Each chop
  // has its own origin. Evaluate lazily, without scanning all banks per tick.
  static unsigned rise(const SampleAgeSettings& a) { return 96u<<std::min<int>(8,a.duration); }
  static unsigned fall(const SampleAgeSettings& a) {
    return a.back ? 96u<<std::min<int>(8,a.back-1):0u;
  }
  float timedValue(const Entry& e,const SampleAgeSettings& a,bool* returning=nullptr) const {
    if (!e.wear) return 0.f;
    const unsigned up=rise(a),down=fall(a);
    const uint64_t elapsed=tick_-e.when;
    const unsigned pos=down ? unsigned(elapsed%(up+down)):unsigned(std::min<uint64_t>(elapsed,up));
    if (pos<=up) return float(pos)/up;
    if (returning) *returning=true;
    return float(up+down-pos)/down;
  }
  void anchor(Entry& e,const SampleAgeSettings& a,float value,bool returning=false) {
    e.when=tick_-(returning && fall(a) ? rise(a)+unsigned((1.f-value)*fall(a)+.5f):
                                      unsigned(value*rise(a)+.5f));
    e.wear=1.f;
  }
  Bank& open(int track,int instrument) {
    auto& bank=banks_[track][instrument];
    if (bank.epoch!=epoch_) {
      std::memset(bank.region,0,sizeof(bank.region));
      bank.epoch=epoch_;
      bank.recent=0;
    }
    return bank;
  }
 public:
  SampleAgeReading last[PROJECT_MAX_TRACKS]{};
  void begin() {
    ++epoch_;
    tick_=0;
    for (auto& reading:last) reading={};
  }
  void advance() { ++tick_; }

  float timeHit(int track,int instrument,int region,const SampleAgeSettings& a) {
    auto& bank=open(track,instrument);
    bank.recent=region+1;
    auto& e=bank.region[region];
    if (!e.wear) anchor(e,a,0);
    e.played=SampleAgeFreeze::pack(tick_,0.f);
    return timedValue(e,a);
  }

  bool started(int track,int instrument,int region) const {
    const auto& bank=banks_[track][instrument];
    return bank.epoch==epoch_ && bank.region[region].wear!=0;
  }

  float timeWear(int track,int instrument,int region,const SampleAgeSettings& a) const {
    const auto& bank=banks_[track][instrument];
    return bank.epoch==epoch_ ? timedValue(bank.region[region],a):0.f;
  }

  void updateReadings(const Project& project) {
    for (int t=0;t<PROJECT_MAX_TRACKS;++t) {
      auto& reading=last[t];
      if (!reading.instrumentPlusOne) continue;
      const int i=reading.instrumentPlusOne-1;
      const auto& inst=project.instruments[i];
      if (inst.type!=InstrumentType::Sample) continue;
      const auto& s=inst.chip.sample;
      if (inst.ageFreeze.active(s)) continue;
      const int region=reading.chop ? reading.chop-1:0;
      const auto& bank=banks_[t][i];
      if (bank.epoch!=epoch_) continue;
      const auto& entry=bank.region[region];
      reading.wear=s.age.timed ? timedValue(entry,s.age):hitsValue(entry,tick_<<8,s.age.recovery);
      reading.percent=uint8_t(reading.wear*100.f+.5f);
    }
  }

  // Derive the modulation phase without drawing from the sequencer RNG.
  uint32_t phaseKey(unsigned track,unsigned instrument,unsigned region) const {
    return SampleAgeFreeze::key(tick_,track,instrument,region);
  }

  // Read only with the render callback excluded. No allocation or I/O.
  bool capture(unsigned index, SampleAgeFreeze& result,const SampleAgeSettings* age=nullptr) const {
    if (index>=PROJECT_MAX_INSTRUMENTS) return false;
    bool any=false;
    for (int t=0;t<PROJECT_MAX_TRACKS;t++) {
      const auto& bank=banks_[t][index];
      if (bank.epoch!=epoch_ || !bank.recent) continue;
      for (int r=0;r<PROJECT_SAMPLE_MAX_SLICES;r++) {
        const auto& e=bank.region[r];
        result.hit[t][r]=e.played;
        // A recovery edit can anchor a fully rested entry at zero. Keep its
        // phase, but never restore the old attack's packed wear.
        if (age && (e.wear || e.played)) {
          bool returning=false;
          const float value=age->timed ? timedValue(e,*age,&returning)
                                       :hitsValue(e,tick_<<8,age->recovery);
          result.hit[t][r]=SampleAgeFreeze::pack(e.played,value);
          if (returning) result.returning[t][r/32]|=1u<<(r%32);
        }
      }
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

  void resume(unsigned index,const SampleAgeFreeze& held,const SampleAgeSettings* age=nullptr) {
    for (int t=0;t<PROJECT_MAX_TRACKS;++t) {
      auto& bank=banks_[t][index];
      bank.epoch=epoch_;
      bank.recent=held.last[t];
      for (int r=0;r<PROJECT_SAMPLE_MAX_SLICES;++r) {
        auto value=held.hit[t][r];
        bank.region[r]={tick_<<8,SampleAgeFreeze::wear(value),value};
        if (age && age->timed && (value || bank.recent==unsigned(r+1)))
          anchor(bank.region[r],*age,SampleAgeFreeze::wear(value),
                 held.returning[t][r/32] & (1u<<(r%32)));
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
          if (a.ageFreeze.reset!=b.ageFreeze.reset || x.age.timed!=y.age.timed) clear(i);
          else if (a.ageFreeze.active(x) && !b.ageFreeze.active(y)) resume(i,a.ageFreeze,&y.age);
          else if (!x.age.timed && x.age.recovery!=y.age.recovery && !b.ageFreeze.active(y)) {
            // A new recovery slope starts here. Off holds the current value
            // instead of resurrecting the wear at the last hit.
            for (auto& track:banks_) if (track[i].epoch==epoch_)
              for (auto& e:track[i].region) if (e.wear) {
                e.wear=hitsValue(e,tick_<<8,x.age.recovery);
                e.when=tick_<<8;
              }
          }
          else if (x.age.timed && (x.age.duration!=y.age.duration || x.age.back!=y.age.back)) {
            for (auto& track:banks_) if (track[i].epoch==epoch_)
              for (auto& e:track[i].region) if (e.wear) {
                bool returning=false;
                const float v=timedValue(e,x.age,&returning);
                anchor(e,y.age,v,returning);
              }
          }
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
    auto& bank=open(track,instrument);
    bank.recent=region+1;
    auto& e=bank.region[region];
    const uint64_t when=(tick_<<8)+(frames>0 ? uint32_t(256LL*std::clamp(delay,0,frames)/frames):0);
    const float prior=hitsValue(e,when,recovery);
    const float v=std::min(level,int(PHRASE_VOLUME_MAX))/float(PHRASE_VOLUME_MAX);
    e={when,1.f-(1.f-prior)*std::exp(-.52f*v*v),SampleAgeFreeze::pack(tick_,prior)};
    return prior;
  }
};
