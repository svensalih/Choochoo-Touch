#pragma once
// Isolated comparison. Only the probe includes this header, never the app.
#include "phrase_evolve.h"
#include <array>
#include <cassert>

namespace existingStudy {
enum class Method { Rows, Uniform, Different, Balanced };
inline uint32_t draw(unsigned seed,int pos,int first) {
  return evolveHash(seed ^ (0x9e3779b9u*unsigned(pos+1)) ^ (0x85ebca6bu*unsigned(first+1)));
}
inline unsigned sliceFX(const PhraseRow& row) {
  for (auto fx:row.fx) if (fx.command==fxSLI) return fx.value;
  return 0;
}
// Written identity in the editor. Playback can transpose a note in another chain.
inline unsigned identity(const Project& p,const PhraseRow& r) {
  const int count=sampleDecodeSliceCount(p.instruments[r.instrument].chip.sample.slice);
  const auto slice=sliceFX(r);
  const unsigned tone=count ? (slice ? slice-1:r.note%count):r.note;
  return (unsigned(r.instrument)<<8)|tone;
}
struct Plan {
  evolveFill::Plan repeat,chosen;
  int group[PHRASE_STEPS]{},classes[PHRASE_STEPS]{};
  bool guarded[PHRASE_STEPS]{};
  void prepare(Project& p,const Phrase& ph,StepMask range,unsigned seed,
               Method method=Method::Balanced,bool protect=true) {
    *this={};
    repeat.prepare(p,ph,range);
    chosen=repeat;
    const int n=ph.cycle && ph.cycle<ph.steps() ? ph.cycle:ph.steps();
    // A disabled, unselected or FX-only row breaks the source pool.
    int region=1,keys=0;
    int targets[PHRASE_STEPS]{},first[PHRASE_STEPS]{},uses[PHRASE_STEPS]{};
    unsigned sounds[PHRASE_STEPS]{};
    bool source[PHRASE_STEPS]{};
    for (int i=0;i<n;++i) {
      auto& row=ph.rows[i];
      if (!range.has(i)) { ++region; continue; }
      if (!evolveFill::blank(row)) {
        if (!evolveFill::usable(p,row)) { ++region; continue; }
        source[i]=true;
        auto sound=identity(p,row);
        int k=0;
        while (k<keys && (group[first[k]]!=region || sounds[k]!=sound)) ++k;
        if (k==keys) { first[k]=i; sounds[k]=sound; ++keys; }
        classes[i]=k;
      }
      group[i]=region;
      if (repeat.rank[i]) targets[repeat.rank[i]-1]=i;
    }
    bool nextComplete=false;
    for (int i=n-1;i>=0;--i) {
      if (!evolveFill::blank(ph.rows[i])) nextComplete=source[i];
      if (repeat.rank[i]) guarded[i]=protect && !nextComplete;
    }
    // Compute for every reachable gap. Changes to count, Ghost or progress
    // will reveal the same prefix and cannot re-roll an earlier slot.
    for (int order=0;order<repeat.count;++order) {
      const int i=targets[order], anchor=repeat.from[i]-1;
      const auto& base=ph.rows[anchor];
      int nearest[PHRASE_STEPS],rows[PHRASE_STEPS],nr=0;
      std::fill_n(nearest,keys,-1);
      for (int j=0;j<n;++j) if (source[j] && group[j]==group[i]) {
        const auto& r=ph.rows[j];
        // At an unknown boundary never change the previous explicit
        // instrument, base volume or SLI state relative to Repeat.
        if (guarded[i] && (r.instrument!=base.instrument || r.volume!=base.volume ||
                           sliceFX(r)!=sliceFX(base))) continue;
        rows[nr++]=j;
        auto& current=nearest[classes[j]];
        if (current<0 || std::abs(j-i)<std::abs(current-i)) current=j;
      }
      assert(nr);
      int donor=anchor;
      if (method==Method::Rows) donor=rows[draw(seed,i,0)%nr];
      else {
        unsigned best=~0u,hash=0;
        for (int k=0;k<keys;++k) if (nearest[k]>=0) {
          const bool same=k==classes[anchor];
          unsigned cost=method==Method::Balanced ? 2*uses[k]+int(same):
                        method==Method::Different ? unsigned(same):0u;
          const unsigned h=draw(seed,i,first[k]);
          if (cost<best || (cost==best && h<hash)) {
            best=cost; hash=h; donor=same ? anchor:nearest[k];
          }
        }
      }
      chosen.from[i]=uint8_t(donor+1);
      ++uses[classes[donor]];
    }
  }
};
} // namespace existingStudy
