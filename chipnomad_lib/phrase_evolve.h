#pragma once
#include "project.h"
#include <algorithm>

// Match the selection preview to the initial set of playable sample rows.
// Rows that inherit a volume/instrument, or drive other events, stay untouched.
inline bool evolveEligible(Project& project,const PhraseRow& row) {
  if (row.note>=project.pitchTable.length || row.instrument>=PROJECT_MAX_INSTRUMENTS ||
      !row.volume || row.volume>PHRASE_VOLUME_MAX) return false;
  const auto& inst=project.instruments[row.instrument];
  if (inst.type!=InstrumentType::Sample) return false;
  const auto& s=inst.chip.sample;
  if (!s.data || !s.frameCount || s.loopMode || s.stretchMode || s.speedAlgorithm) return false;
  for (const auto& cell:row.fx) if (cell.command!=FX_ID_EMPTY) return false;
  for (const auto& mod:inst.modulation) if (mod.amount) return false;
  return tableIsEmpty(&project,row.instrument);
}

inline unsigned evolveRise(const EvolveSettings& e) { return 96u<<std::min<int>(8,e.duration); }
inline unsigned evolveFall(const EvolveSettings& e) {
  return e.recovery ? 96u<<std::min<int>(8,e.recovery-1):0u;
}
inline float evolveProgress(const EvolveSettings& e,unsigned ticks,bool& returning) {
  const unsigned up=evolveRise(e),down=evolveFall(e);
  const unsigned pos=down ? ticks%(up+down):std::min(ticks,up);
  returning=pos>up;
  return returning ? float(up+down-pos)/down : float(pos)/up;
}

// Use a fixed strength per source row and alternate directions in selection
// order. No random calls on the sequencer, even when a row is read early.
inline float evolveMultiplier(const EvolveSettings& e,int row,int base,float progress) {
  if (!e.velocity || e.bypass || !e.selected(row) || base<=0 ||
      base>PHRASE_VOLUME_MAX || progress<=0.f) return 1.f;
  uint32_t x=uint32_t(row+1)*0x9e3779b9u+e.seed;
  x=(x^(x>>16))*0x7feb352du;
  x=(x^(x>>15))*0x846ca68bu;
  x^=x>>16;
  const float strength=(60+(x%41))*.01f;
  bool up=false;
  for (int i=0;i<row;++i) up^=e.selected(i);
  const float delta=strength*e.velocity*.01f*progress;
  const float factor=(up && base<PHRASE_VOLUME_MAX) ? 1.f+delta:1.f-delta;
  return std::clamp(factor,1.f/base,float(PHRASE_VOLUME_MAX)/base);
}
