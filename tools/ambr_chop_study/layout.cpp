// Sizing lab. No production structures are changed. Include the layout
// candidates from the first study so the row stride is checked by the ABI.
#include "../ambr_start_study/layout.cpp"
struct TwoFrames {
  Compact dynamics;
  uint32_t last;
};
struct OneCut {
  uint32_t revision,first,last,chop;
};
struct Entry {
  uint16_t phrase;
  uint8_t row,kind;
  OneCut cut;
};
struct ChoiceConfig {
  uint32_t min,max,length;
  uint8_t mode,scope,amount,unit;
};
constexpr unsigned slots=PROJECT_MAX_PHRASES*PHRASE_STEPS;
extern "C" const unsigned int ambr_chop_layout[]={
  sizeof(OneCut),sizeof(Entry),sizeof(ChoiceConfig),
  sizeof(OneCut)*slots,
  sizeof(OneCut)*PROJECT_MAX_TRACKS*PHRASE_STEPS,
  (sizeof(Row<TwoFrames>)-sizeof(PhraseRow))*slots,
  sizeof(Entry)*PHRASE_STEPS,
  sizeof(ChoiceConfig)*PROJECT_MAX_PHRASES
};
