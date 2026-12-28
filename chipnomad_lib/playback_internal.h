#ifndef __CHIPNOMAD_LIB__PLAYBACK_INTERNAL_H__
#define __CHIPNOMAD_LIB__PLAYBACK_INTERNAL_H__

#include "chipnomad_lib.h"

// ── Pattern-aware song cell access (simplified view) ─────────────────────────
// In classic mode these read from chains[]; in simplified mode from
// patterns[]. chainRow is the chain row (classic) or bar index (simplified).

// Phrase index at the given song cell + row/bar, or EMPTY_VALUE_16.
uint16_t playbackResolvePhraseAt(Project* p, int songRow, int trackIdx, int chainRow);
// Hidden transpose at the given song cell + row/bar (0 in classic gaps).
uint8_t playbackResolveTransposeAt(Project* p, int songRow, int trackIdx, int chainRow);
// Active row/bar count of the song cell (16 for classic chains).
int playbackResolveLengthAt(Project* p, int songRow, int trackIdx);

// Advance to the next phrase in the ordinary arrangement, without changing playback.
bool playbackNextChainPosition(Project* p,int index,PlaybackMode mode,bool loop,int& song,int& chain);

// Read the Evolve clock at the nominal attack, without consuming it.
int playbackEvolveFrames(ChipNomadState* state,int track,int phrase,int source,int lookahead,float* exactMs=nullptr);
bool playbackFill(ChipNomadState*,int track,int phrase,int source,int lookahead,PhraseRow& result,
                  int song=-1,int chain=-1);
bool playbackEvolveRest(ChipNomadState* state,int track,int phrase,int source,int lookahead);

// Read the current tick without advancing a second envelope or Evolve clock.
bool playbackInteractionRest(ChipNomadState* state,int track,const InteractionPending& row);

// Nominal transport length of the selected Drift reference (24 ticks/beat).
int playbackDriftSpan(Project* p,int song,int track,int row,int end);

void handleNoteOff(PlaybackState* state, int trackIdx);
void readPhraseRow(PlaybackState* state, int trackIdx, int skipDelCheck, ChipNomadState* engine=nullptr);
void readPhraseRowDirect(PlaybackState* state, int trackIdx, PhraseRow* phraseRow, int skipDelCheck, int resolved = 0, bool generated = false);
void tableInit(PlaybackState* state, int trackIdx, struct PlaybackTableState* table, int tableIdx, int row, int speed);
void tableReadFX(PlaybackState* state, int trackIdx, struct PlaybackTableState* table, int fxIdx, const FXCell* resolved = nullptr);
void playbackRetriggerNote(PlaybackState* state, int trackIdx);
FXCell playbackRepeatFX(PlaybackRepeatState* repeat, FXCell cell, int advance = 1);
void playbackClearTrackFX(PlaybackState* state, int trackIdx);
void initFX(PlaybackState* state, int trackIdx, const FXCell* fx, PlaybackTableState* tableState, int tableFXColumn);
#ifdef TEST
inline void initFX(PlaybackState* state, int trackIdx, const uint8_t* fx, PlaybackTableState* tableState, int column) {
  const FXCell cell = {(FXId)fx[0], fx[1]};
  initFX(state, trackIdx, &cell, tableState, column);
}
#endif
int handleFX(PlaybackState* state, int trackIdx, int chipIdx);
int restartFX(PlaybackState* state, int trackIdx);
void hopToTableRow(PlaybackState* state, int trackIdx, PlaybackTableState* table, int tableRow);
int vibratoCommonLogic(PlaybackFXState *pvbState, int scale);
void resetOffsets(PlaybackState* state, int trackIdx);

// FX handler table
extern PlaybackFXHandler fxHandlers[fxTotalCount];
void initFXHandlers(void);
void registerFXHandlers_AY(void);
void registerFXHandlers_Modulation(void);
void registerFXHandlers_Midi(void);

// Chip-specific functions

// AY-3-8910/YM2149F
void initAYSampleTables(void);
void setupInstrumentAY1(PlaybackState* state, int trackIdx);
void setupInstrumentAY2(PlaybackState* state, int trackIdx);
void setupInstrumentAYSample(PlaybackState* state, int trackIdx);
void setupInstrumentAYWavetable(PlaybackState* state, int trackIdx);
void setupInstrument(PlaybackState* state, int trackIdx);
void handleInstrumentAY1(PlaybackState* state, int trackIdx);
void handleInstrumentAY2(PlaybackState* state, int trackIdx);
void handleInstrumentAYSample(PlaybackState* state, int trackIdx);
void handleInstrumentAYWavetable(PlaybackState* state, int trackIdx);
void outputRegistersAY(ChipNomadState* state, int trackIdx, int chipIdx);
void resetTrackAY(PlaybackState* state, int trackIdx);
void resetOffsetsAY(PlaybackState* state, int trackIdx);

// Convert frequency to AY period
int frequencyToAYPeriod(float frequency, int clockHz);

// Calculate AY period from pitch with offsets
int16_t calculateAYPeriod(Project* p, uint8_t basePitch, int8_t pitchOffset, int16_t fineOffset,
                          int16_t specificFineOffset, int16_t periodOffset, int useFineOffset);

int timerFunctionAY(SoundChip* chip, void* userdata);

#endif // __CHIPNOMAD_LIB__PLAYBACK_INTERNAL_H__
