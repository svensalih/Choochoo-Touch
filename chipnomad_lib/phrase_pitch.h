#pragma once
#include "project.h"
#include "synth/sample_voice.h"
#include <algorithm>
#include <cmath>

// Candidate intervals, not replacement notes. Index 12 is the nearest
// semitone, with a common fine-tuning correction. The octave on each side
// covers the maximum Pitch range. Free pitch uses just the bounds.
struct PitchTargets {
  int low=0, high=0, correction=0;
  uint32_t bits=0;
  bool scaled=false;
  int interval(int i) const { return (i-12)*100+correction; }
  bool moves() const {
    return scaled ? bool(bits & ~(correction ? 0u:1u<<12)) : low<0 || high>0;
  }
  int nearest(int requested) const {
    if (!scaled) return std::clamp(requested,low,high);
    int best=0,error=10000;
    for (int i=0;i<25;++i) if (bits&(1u<<i)) {
      const int distance=std::abs(interval(i)-requested);
      if (distance<error || (distance==error && std::abs(interval(i))<std::abs(best))) {
        error=distance;
        best=interval(i);
      }
    }
    return best;
  }
  void selectScale(int base,uint16_t allowed) {
    const int nearest=int(std::lround(base/100.));
    correction=nearest*100-base;
    bits=0;
    for (int i=0;i<25;++i) {
      const int degree=((nearest+i-12)%12+12)%12;
      if (interval(i)>=low && interval(i)<=high && (allowed&(1u<<degree))) bits|=1u<<i;
    }
  }
  void intersect(const PitchTargets& other) {
    low=std::max(low,other.low);
    high=std::min(high,other.high);
    bits=correction==other.correction ? bits&other.bits:0;
  }
};

// Match the sampler's base pitch, including the SPT override. Chopped
// notes select a region only. Their row numbers are never a pitch offset.
inline int sampleBaseCents(const Project& p,const PhraseRow& row,int transpose,
                           int quantRoot,uint16_t quantMask) {
  const auto& inst=p.instruments[row.instrument];
  const auto& sample=inst.chip.sample;
  for (auto fx:row.fx) if (fx.command==fxSPT) return int8_t(fx.value)*100;
  const auto& table=p.pitchTable;
  int base=sample.pitch*100+sample.fineTune;
  if (sampleActsAsSliced(&sample) || !table.length) return base;
  uint8_t note=uint8_t(row.note+(inst.transposeEnabled ? transpose:0));
  if (quantMask) note=scaleQuantizeNote(note,quantRoot,quantMask,table.length);
  if (note==EMPTY_VALUE_8) return base;
  int root=table.octaveSize*4;
  if (root>=table.length) root=0;
  const int index=std::min<int>(note,table.length-1);
  return base+(p.linearPitch ? int(table.values[index])-table.values[root]:(index-root)*100);
}

struct PitchPlan {
  PitchTargets rows[PHRASE_STEPS]{},common{};
  int transpose=0,quantRoot=0;
  uint16_t quantMask=0;
  int relative=0,blocked=0;
  bool together=false;
  const PitchTargets& targets(int row) const { return together ? common:rows[row]; }

  void build(const Project& p,int id,const EvolveSettings& e,const uint8_t* positions,
             int shift,EvolveKey projectKey,int root=0,uint16_t mask=0) {
    using E=EvolveSettings;
    transpose=shift; quantRoot=root; quantMask=mask;
    relative=blocked=0;
    together=e.pitchMode==E::Together;
    const auto key=e.key(projectKey);
    const uint16_t allowed=key.degrees();
    const auto& ph=p.phrases[id];
    int hits=0;
    for (int r=0;r<ph.steps();++r) if (positions[r]) {
      const auto& row=ph.rows[r];
      const int fixed=row.dynamics.pitchCents;
      auto& t=rows[r];
      t={};
      t.low=e.pitchDirection==E::Up ? 0:std::max(-int(e.pitchCents),-E::maxPitch-fixed);
      t.high=e.pitchDirection==E::Down ? 0:std::min(int(e.pitchCents),E::maxPitch-fixed);
      t.scaled=key.scale!=EvolveKey::Free;
      if (t.scaled) {
        const auto midi=p.instruments[row.instrument].chip.sample.rootMidi;
        // An unknown root permits only relative scale intervals.
        const int base=midi ? (int(midi)-key.root)*100+fixed+
          sampleBaseCents(p,row,shift,root,mask):0;
        if (!midi) ++relative;
        t.selectScale(base,allowed);
      }
      if (!t.moves()) ++blocked;
      if (!hits++) common=t;
      else if (together) common.intersect(t);
    }
    if (together && !common.moves()) blocked=hits;
  }
};
