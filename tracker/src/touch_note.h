#pragma once
#include <algorithm>
#include "project.h"
#include "synth/sample_voice.h"

namespace touch {
// A blank grid has no project ID. Never borrow an unused phrase for display.
inline const Phrase& readPhrase(const Project& p,int id) {
  if (id>=0 && id<PROJECT_MAX_PHRASES) return p.phrases[id];
  static const Phrase empty=[] { Phrase ph{}; phraseClear(&ph); return ph; }();
  return empty;
}

// Match the untransposed sample root in chipnomad_lib.cpp, including
// projects with a custom pitch table that does not reach octave four.
inline int sampleRoot(const PitchTable& table) {
  const int root=4*table.octaveSize;
  return root<table.length ? root:0;
}

inline int tapInstrument(const Project& p,const PhraseRow& row,int selected,int remembered) {
  auto valid=[&](int i) {
    return i>=0 && i<PROJECT_MAX_INSTRUMENTS && p.instruments[i].type!=InstrumentType::none;
  };
  if (row.instrument!=EMPTY_VALUE_8) return valid(row.instrument) ? row.instrument:-1;
  if (valid(selected)) return selected;
  return valid(remembered) ? remembered:-1;
}

inline void writeNote(PhraseRow& step, int note, int instrument) {
  if (step.note!=note) { step.dynamics.cut={}; step.dynamics.held={}; }
  step.dynamics.rest=0;
  step.note=note;
  if (step.instrument==EMPTY_VALUE_8) step.instrument=instrument;
  if (step.volume==EMPTY_VALUE_16) step.volume=100;
}
// Used for both the provisional audition and the eventual history edit.
// A chopped instrument still uses its note as a slice selector. Preserve
// explicit Slice FX (including indices beyond the pitch table) verbatim.
inline bool writeTapNote(PhraseRow& step,const Project& p,int instrument,int previous) {
  int sound=tapInstrument(p,step,instrument,-1);
  if (step.note!=EMPTY_VALUE_8 || sound<0 || !p.pitchTable.length) return false;
  const auto& inst=p.instruments[sound];
  const bool chopped=inst.type==InstrumentType::Sample && sampleActsAsSliced(&inst.chip.sample);
  int note=chopped ? std::clamp(previous,0,int(p.pitchTable.length)-1):sampleRoot(p.pitchTable);
  writeNote(step,note,sound);
  return true;
}
inline void clearNote(PhraseRow& step) {
  step.dynamics={};
  step.noteEQ={};
  step.swing=0;
  step.timing=0;
  step.note=step.instrument=EMPTY_VALUE_8;
  step.volume=EMPTY_VALUE_16;
}
}

namespace touch {
inline int chosenChop(const PhraseRow& row,int count) {
  if (!count) return 0;
  for (auto fx:row.fx) if (fx.command==fxSLI && fx.value) return (fx.value-1)%count;
  return row.note==EMPTY_VALUE_8 ? 0:row.note%count;
}
// Keep every existing effect. Above the pitch table, use an explicit Slice command.
inline bool writeChop(PhraseRow& row,int index,int instrument,int length) {
  if (index<0 || index>=128 || length<=0) return false;
  FXCell* lane=nullptr;
  for (auto& fx:row.fx) {
    if (fx.command==fxSLI) { lane=&fx; break; }
    if (!lane && fx.command==FX_ID_EMPTY) lane=&fx;
  }
  if (index>=length && !lane) return false;
  row.dynamics.cut={}; row.dynamics.held={};
  if (index>=length) *lane={fxSLI,uint8_t(index+1)};
  else if (lane && lane->command==fxSLI) lane->value=0;
  writeNote(row,index<length ? index:0,instrument);
  return true;
}
}
