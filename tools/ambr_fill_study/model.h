#pragma once
// Isolated Preview 33 model. No application file depends on this header.
#include "phrase_evolve.h"
#include <array>
#include <cassert>

namespace fillStudy {
struct Controls {
  StepMask range; // Source and destination rows, including selected empty cells.
  int amount=50;
  bool ghost=true;
  int low=15, high=45;
  int extra=-1; // Exact count in the UI study. -1 compares a percentage instead.
};

inline bool blank(const PhraseRow& r) {
  const auto& d=r.dynamics;
  if (r.note!=EMPTY_VALUE_8 || r.instrument!=EMPTY_VALUE_8 || r.volume!=EMPTY_VALUE_16 ||
      r.timing || r.swing || r.noteEQ.bypass || d.any() || d.input || d.sourceGain ||
      d.wideTiming || !(d.cut==SampleCut{}) || !(d.held==SampleCut{})) return false;
  for (int j=0;j<3;++j) {
    if (r.fx[j].command!=FX_ID_EMPTY || r.fx[j].value ||
        r.noteEQ.gain[j] || r.noteEQ.q[j] || r.noteEQ.hz[j]) return false;
  }
  return true;
}

inline bool usable(Project& p,const PhraseRow& r) {
  // Start with self-contained one-shots. A single legal SLI selects a chop.
  // Never infer an instrument, an inherited level or a recorded sample cut.
  if (!evolveStartEligible(p,r) || r.dynamics.any() || r.dynamics.input ||
      r.dynamics.sourceGain || r.dynamics.wideTiming) return false;
  for (auto fx:r.fx) if (fx.command==FX_ID_EMPTY && fx.value) return false;
  return true;
}

struct Plan {
  // 0 is absent. Both maps are one-based so that row 128 fits.
  std::array<uint8_t,PHRASE_STEPS> from{},rank{};
  int count=0;

  // Prepare once for each edit, never per sample. Prefer the centre of
  // the largest remaining gap, using distant subdivisions for equal gaps.
  void prepare(Project& p,const Phrase& ph,StepMask range) {
    *this={};
    const int n=ph.cycle && ph.cycle<ph.steps() ? ph.cycle:ph.steps();
    int source=-1;
    for (int i=0;i<n;++i) {
      if (!range.has(i)) { source=-1; continue; }
      const auto& r=ph.rows[i];
      if (!blank(r)) source=usable(p,r) ? i:-1;
      else if (source>=0) { from[i]=uint8_t(source+1); ++count; }
    }
    std::array<int,PHRASE_STEPS> distance{};
    for (int order=1;order<=count;++order) {
      int left=-1,right=n,best=-1,score=0;
      for (int i=0;i<n;++i) {
        if (!from[i] || rank[i]) left=i;
        distance[i]=i-left;
      }
      for (int i=n-1;i>=0;--i) {
        if (!from[i] || rank[i]) { right=i; continue; }
        const int space=std::min(distance[i],right-i);
        if (space>score || (space==score && evolveBeatPriority(i)<evolveBeatPriority(best))) {
          best=i;
          score=space;
        }
      }
      assert(best>=0);
      rank[best]=uint8_t(order);
    }
  }

  int target(int amount) const { return (count*std::clamp(amount,0,100)+50)/100; }
  int active(const EvolveSettings& clock,int amount,uint32_t ticks,int extra=-1) const {
    const int goal=extra<0 ? target(amount):std::min(extra,count);
    bool returning;
    return clock.bypass ? 0:int(goal*evolveProgress(clock,ticks,returning)+.5f);
  }
  int level(int i,const Controls& c,uint16_t seed) const {
    if (!c.ghost) return 100;
    const int lo=std::clamp(c.low,1,99), hi=std::clamp(c.high,lo,99);
    return lo+int(evolveHash(0x9e3779b9u*unsigned(i+1)+seed)%unsigned(hi-lo+1));
  }

  // Materialize a separate, editable snapshot for playback experiments.
  // No chained repeats. Generated hits cannot become sources in this pass.
  Phrase snapshot(const Phrase& ph,const Controls& c,const EvolveSettings& clock,uint32_t ticks) const {
    Phrase copy=ph;
    const int k=active(clock,c.amount,ticks,c.extra);
    for (int i=0;i<ph.steps();++i) if (rank[i] && rank[i]<=k) {
      auto& dst=copy.rows[i];
      const auto& src=ph.rows[from[i]-1];
      assert(blank(dst) && c.range.has(i) && c.range.has(from[i]-1));
      dst.note=src.note;
      dst.instrument=src.instrument;
      dst.volume=src.volume;
      for (int j=0;j<3;++j) if (src.fx[j].command==fxSLI) dst.fx[j]=src.fx[j];
      if (c.ghost) {
        // Use the existing per-hit trim. Later notes inheriting the last
        // volume should still get the unattenuated input of the donor.
        dst.dynamics.input=uint8_t(src.volume);
        dst.dynamics.gain=uint16_t((level(i,c,clock.seed)*65535+50)/100);
        dst.volume=dst.dynamics.level();
      }
    }
    return copy;
  }
};
} // namespace fillStudy
