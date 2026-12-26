// Compile-time size experiment only. No project data is reinterpreted.
#include "project.h"
#include <cstddef>
struct Wider {
  int32_t timing;
  uint16_t gain;
  uint8_t input,rest;
  uint32_t offset;
  int16_t pitch;
  uint16_t sourceGain;
  uint8_t wide;
};
struct Compact {
  int32_t timing;
  uint32_t offset;
  uint16_t gain,sourceGain;
  int16_t pitch;
  uint8_t input,flags; // rest, wide timing and fixed-frame unit
};
struct Motion {
  uint32_t low,high;
  uint8_t mode,unit;
};
template<class D> struct Row {
  uint8_t note,instrument;
  uint16_t volume;
  FXCell fx[3];
  StepEQ noteEQ;
  uint8_t swing;
  int8_t timing;
  D dynamics;
};
template<class D> struct Candidate {
  char name[ARRANGEMENT_NAME_SIZE];
  uint8_t length,cycle;
  bool continuing;
  EvolveSettings settings;
  Motion extra;
  Row<D> rows[PHRASE_STEPS];
};
static_assert(sizeof(Row<StepDynamics>)==sizeof(PhraseRow));
static_assert(offsetof(Row<StepDynamics>,dynamics)==offsetof(PhraseRow,dynamics));
extern "C" const unsigned int ambr_layout[]={
  sizeof(StepDynamics),sizeof(Wider),sizeof(Compact),
  sizeof(PhraseRow),sizeof(Row<Wider>),sizeof(Row<Compact>),
  sizeof(Phrase),sizeof(Candidate<Wider>),sizeof(Candidate<Compact>),
  (sizeof(Candidate<Wider>)-sizeof(Phrase))*PROJECT_MAX_PHRASES,
  (sizeof(Candidate<Compact>)-sizeof(Phrase))*PROJECT_MAX_PHRASES,
  sizeof(Project)
};
