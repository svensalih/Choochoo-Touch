#pragma once
#include "project.h"

namespace touch {
inline void writeNote(PhraseRow& step, int note, int instrument) {
  step.note=note;
  if (step.instrument==EMPTY_VALUE_8) step.instrument=instrument;
  if (step.volume==EMPTY_VALUE_16) step.volume=100;
}
inline void clearNote(PhraseRow& step) {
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
  if (index>=length) *lane={fxSLI,uint8_t(index+1)};
  else if (lane && lane->command==fxSLI) lane->value=0;
  writeNote(row,index<length ? index:0,instrument);
  return true;
}
}
