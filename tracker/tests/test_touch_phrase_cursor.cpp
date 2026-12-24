#include "doctest.h"
#include "mocks/app_ui_mock.h"
#include "screen_instrument.h"

// Exercise the Android editor alongside the desktop phrase tests. The host
// redraw mock only records the screen, so verify its row limit explicitly.
#define ANDROID_BUILD
#define screenPhrase touchTestScreenPhrase
#define phraseScreenRecordMidi touchTestRecordMidi
#define phraseScreenMidiInstrument touchTestMidiInstrument
#define phraseKeyJazzHandleRawKey touchTestKeyJazz
#define phraseScreenGetLoopRange touchTestLoopRange
#include "../src/screens/screen_phrase.cpp"
#undef phraseScreenGetLoopRange
#undef phraseKeyJazzHandleRawKey
#undef phraseScreenMidiInstrument
#undef phraseScreenRecordMidi
#undef screenPhrase
#undef ANDROID_BUILD

namespace {
struct TouchPhraseFixture {
  ChipNomadState* previous = chipnomadState;
  int previousInstrument = cInstrument;
  ScreenData* previousScreen = mockScreenData;
  TouchPhraseFixture() {
    chipnomadState = chipnomadCreate();
    projectFree(&chipnomadState->project);
    auto& p = chipnomadState->project;
    projectInitAY(&p);
    screensInitAll();
    *pSongRow = *pSongTrack = *pChainRow = 0;
    p.song[0][0] = 0;
    p.chains[0].rows[0].phrase = 0;
    cInstrument = 2;
    auto& inst = p.instruments[cInstrument];
    getInstrumentFunctions(InstrumentType::Sample).init(&inst);
    inst.chip.sample.slice = sampleEncodeSlice(sliceModeEqual, 128);
    init();
    setup(-2);
    editHistoryClear();
  }
  ~TouchPhraseFixture() {
    editHistoryClear();
    chipnomadDestroy(chipnomadState);
    chipnomadState = previous;
    cInstrument = previousInstrument;
    mockScreenData = previousScreen;
  }
};
}

TEST_CASE_FIXTURE(TouchPhraseFixture, "Android Phrase keeps the entire step range editable after redraw") {
  auto& ph = chipnomadState->project.phrases[0];
  for (int n : {16, 17, 32, 64, 128, 7, 1}) {
    CAPTURE(n);
    phraseClear(&ph);
    ph.length = n;
    if (n > 16) ph.cycle = 5;
    setup(-2);
    fullRedraw();
    REQUIRE(mockScreenData == &screen);
    REQUIRE(screen.rows == n);
    for (int row = 0; row < n; ++row) {
      CAPTURE(row);
      touchSelectStep(row, 0);
      REQUIRE(screen.cursorRow < screen.rows);
      REQUIRE(touchPhraseRow() == row);
      touchEditStep(9, row);
      REQUIRE(touch::chosenChop(ph.rows[row], 128) == row);
      REQUIRE(ph.rows[row].instrument == 2);
      REQUIRE(ph.rows[row].volume == 100);
      if (row > 15) REQUIRE(touch::chosenChop(ph.rows[15], 128) == 15);
    }
    touchSelectStep(n - 1, 2);
    touchEditStep(3, 76);
    CHECK(ph.rows[n - 1].volume == 76);
    REQUIRE(editHistoryUndo());
    CHECK(ph.rows[n - 1].volume == 100);
    REQUIRE(editHistoryRedo());
    CHECK(ph.rows[n - 1].volume == 76);
    touchEditStep(7, 0);
    CHECK(ph.rows[n - 1].note == EMPTY_VALUE_8);
    touchEditStep(5, 2);
    CHECK(ph.rows[n - 1].instrument == 2);
    if (n > 16) CHECK(ph.rows[15].volume == 100);
  }
  chipnomadState->project.chains[0].rows[0].phrase = EMPTY_VALUE_16;
  setup(-2);
  fullRedraw();
  CHECK(touchBlankGrid());
  CHECK(screen.rows == DEFAULT_STEPS);
}
