#pragma once
// Host study only. No project fields or production entry points are changed.
#include "phrase_evolve.h"
#include <array>
#include <cassert>

namespace study36 {
struct Context {
  int transpose=0,quantRoot=0;
  uint16_t quantMask=0;
  bool relative=false,wide=false;
  int range=5;
};
struct Choices {
  int16_t offsets[4]{};
  unsigned n=0;
};

// New notes come from the scale, the sample and dynamics come from Repeat.
// Keep the two nearest (or widest) options on each side, interleaved.
inline Choices choices(const PitchTargets& t,bool positive,bool wide) {
  Choices c;
  int side[2][2]{},count[2]{};
  for (int d=1;d<=12;d++) for (int sign:{1,-1}) {
    int index=12+sign*(wide ? 13-d:d);
    if (!(t.bits&(1u<<index))) continue;
    int address=(sign>0)!=positive;
    if (count[address]<2) side[address][count[address]++]=t.interval(index);
  }
  for (int d=0;d<2;d++) for (int a=0;a<2;a++)
    if (d<count[a]) c.offsets[c.n++]=int16_t(side[a][d]);
  return c;
}

struct Scale {
  evolveFill::Plan repeat;
  // Reuse the actual time/visit/return calculation, substituting 1-based
  // pitch option numbers for 1-based source indices in this second plan.
  evolveFill::Plan clock;
  Choices options[PHRASE_STEPS]{};
  void prepare(Project& p,int id,const EvolveSettings& draft,Context ctx) {
    *this={};
    const auto& ph=p.phrases[id];
    const auto key=draft.ownKey ? draft.pitchKey:p.grooveSettings.pitchKey;
    if (!key.valid() || key.scale==EvolveKey::Free || ctx.range<1 || ctx.range>12) return;
    auto rankMask=draft.fill.range;
    auto config=draft;
    // Local copy to access the existing pitch grid even with Pitch disabled.
    config.pitchMode=EvolveSettings::Turn;
    config.pitchDirection=EvolveSettings::Both;
    config.pitchCents=ctx.range*100;
    uint8_t usable[PHRASE_STEPS]{};
    for (int j=0;j<ph.steps();++j) {
      const auto& r=ph.rows[j];
      if (!rankMask.has(j) || !evolveFill::usable(p,r)) continue;
      const auto& inst=p.instruments[r.instrument];
      const auto& s=inst.chip.sample;
      int note=r.note+(inst.transposeEnabled ? ctx.transpose:0);
      bool sliced=sampleActsAsSliced(&s);
      if ((ctx.relative || (!sliced && s.rootMidi>=12 && s.rootMidi<=119)) &&
          (sliced || (note>=0 && note<p.pitchTable.length))) usable[j]=1;
      else rankMask^=StepMask::single(j);
    }
    PitchPlan pitch;
    pitch.build(p,id,config,usable,ctx.transpose,p.grooveSettings.pitchKey,ctx.quantRoot,ctx.quantMask);
    for (int j=0;j<ph.steps();++j) if (usable[j]) {
      auto& grid=pitch.rows[j];
      if (ctx.relative) {
        grid.bits=0;grid.correction=0;
        for (int i=12-ctx.range;i<=12+ctx.range;i++)
          if (key.degrees()&(1u<<(i%12))) grid.bits|=1u<<i;
      }
      // Never spend a hit on the same note, or just a tuning correction.
      if (!(grid.bits&~(1u<<12))) rankMask^=StepMask::single(j);
    }
    repeat.prepare(p,ph,rankMask);
    clock.targets.resize(ph.steps());
    int ordinal=0;
    for (int j=0;j<ph.steps();++j) if (repeat.from[j]) {
      const auto& grid=pitch.rows[repeat.from[j]-1];
      // Alternating direction is independent of slider changes and Recovery.
      auto& c=options[j];
      c=choices(grid,(draft.seed+ordinal++)%2,ctx.wide);
      assert(c.n);
      clock.from[j]=1;
      if (repeat.rank[j]>draft.fill.extra || c.n<2) continue;
      auto& slot=clock.targets[j];
      slot.first=uint16_t(clock.alternatives.size());
      slot.order=uint8_t(clock.eligible++);
      for (unsigned k=2;k<=c.n;++k) {
        clock.alternatives.push_back(uint8_t(k));
        ++slot.count;
      }
    }
  }
  bool resolve(const Phrase& ph,const EvolveSettings& e,int j,unsigned ticks,PhraseRow& dst) const {
    if (!repeat.resolve(ph,e,j,ticks,dst)) return false;
    int index=clock.sourceAt(e,j,ticks)-1;
    assert(unsigned(index)<options[j].n);
    dst.dynamics.pitchCents=options[j].offsets[index];
    return true;
  }
};
}
