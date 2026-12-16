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
