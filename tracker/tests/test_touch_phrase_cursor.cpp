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

#include "touch_song.h"
TEST_CASE_FIXTURE(TouchPhraseFixture,"Print to Phrase changes one shared path with a single Undo and Redo") {
  auto& p=chipnomadState->project;
  p.viewMode=ViewMode::classic;
  p.song[1][0]=0;
  auto& original=p.phrases[0];
  original.rows[0].note=48;
  original.evolve.velocity=80;
  original.evolve.select(0,true);
  Phrase take;
  phraseClear(&take);
  take.length=128;
  take.rows[127].note=60;
  take.rows[127].instrument=2;
  take.rows[127].volume=80;
  REQUIRE(touch::makeUnique(p,0,0,0,&take,"Print to Phrase")==touch::UniqueResult::changed);
  const int chain=p.song[0][0];
  REQUIRE(chain!=0);
  const int id=p.chains[chain].rows[0].phrase;
  REQUIRE(id!=0);
  CHECK(p.phrases[id].rows[127].note==60);
  REQUIRE(editHistoryUndo());
  CHECK(p.song[0][0]==0);
  CHECK(original.evolve.velocity==80);
  CHECK_FALSE(editHistoryCanUndo());
  REQUIRE(editHistoryRedo());
  CHECK(p.song[0][0]==chain);
  CHECK(p.song[1][0]==0);
  CHECK(p.chains[chain].rows[0].phrase==id);
  CHECK(p.phrases[id].steps()==128);
  CHECK(p.phrases[id].rows[127].note==60);
  CHECK_FALSE(p.phrases[id].evolve.enabled());
}

#include "touch_step_editor.h"
TEST_CASE_FIXTURE(TouchPhraseFixture,"Step Editor undoes and redoes wide changes on step 128") {
  auto& p=chipnomadState->project;
  auto& ph=p.phrases[0];
  p.tickRate=32;
  ph.length=128;
  setup(-2);
  touchSelectStep(127,0);
  touchEditStep(9,127);
  auto& sample=p.instruments[cInstrument].chip.sample;
  sample.frameCount=720; sample.channels=1; sample.sampleRate=8000;
  sample.data=static_cast<int16_t*>(calloc(720,sizeof(int16_t)));
  auto& row=ph.rows[127];
  row.dynamics.micros=-750000;
  row.dynamics.wideTiming=1;
  editHistoryClear();
  touch::StepEditor ed;
  ed.begin(p,0,0,0,StepMask::single(127),0,false);
  REQUIRE(ed.fine);
  ed.set(p,touch::StepEditor::Timing,375000);
  REQUIRE(touchCommitSteps(0,ed.draft));
  CHECK(row.dynamics.micros==375000);
  REQUIRE(editHistoryUndo());
  CHECK(row.dynamics.micros==-750000);
  CHECK(row.dynamics.wideTiming==1);
  REQUIRE(editHistoryRedo());
  CHECK(row.dynamics.micros==375000);
  CHECK(touch::chosenChop(row,128)==127);
}

TEST_CASE_FIXTURE(TouchPhraseFixture,"Step Editor commits multiple rows with single Undo, keeps print metadata") {
  auto& p=chipnomadState->project;
  auto& ph=p.phrases[0];
  ph.length=128;
  setup(-2);
  for (int i:{0,127}) {
    touchSelectStep(i,0);
    touchEditStep(9,i);
  }
  auto& row=ph.rows[127];
  row.dynamics.micros=-12345;
  row.dynamics.wideTiming=1;
  row.dynamics.pitchCents=71;
  row.dynamics.startMicros=177;
  editHistoryClear();
  using S=touch::StepEditor;
  S ed;
  StepMask mask=StepMask::single(0);
  mask|=StepMask::single(7);
  mask|=StepMask::single(127);
  ed.begin(p,0,0,0,mask,0,true);
  REQUIRE(ed.count[S::Velocity]==2);
  CHECK(ed.ticks);
  ed.set(p,S::Velocity,45);
  CHECK(row.volume==100);
  CHECK_FALSE(editHistoryCanUndo());
  REQUIRE(touchCommitSteps(0,ed.draft));
  CHECK(ph.rows[0].volume==45);
  CHECK(ph.rows[7].volume==EMPTY_VALUE_16);
  CHECK(row.volume==45);
  CHECK(row.dynamics.micros==-12345);
  CHECK(row.dynamics.pitchCents==71);
  CHECK(row.dynamics.startMicros==177);
  CHECK(touch::chosenChop(row,128)==127);
  REQUIRE(editHistoryUndo());
  CHECK(ph.rows[0].volume==100);
  CHECK(row.volume==100);
  CHECK_FALSE(editHistoryCanUndo());
  REQUIRE(editHistoryRedo());
  CHECK(row.volume==45);
}

TEST_CASE_FIXTURE(TouchPhraseFixture,"Step Editor Beat and two sends undo across a change of chop and focus") {
  using S=touch::StepEditor;
  auto& p=chipnomadState->project;
  auto& ph=p.phrases[0];
  auto& sample=p.instruments[cInstrument].chip.sample;
  sample.frameCount=720; sample.channels=1; sample.sampleRate=8000;
  sample.data=static_cast<int16_t*>(calloc(720,sizeof(int16_t)));
  for (int i:{1,7}) { touchSelectStep(i,0); touchEditStep(9,127); }
  editHistoryClear();
  S ed; ed.begin(p,0,0,0,StepMask::single(1),0,false);
  ed.choose(S::Beats);
  ed.set(p,S::Timing,S::beat/8); ed.set(p,S::Reverb,87); ed.set(p,S::Delay,45);
  ed.select(p,StepMask::single(7),0);
  ed.set(p,S::Velocity,49);
  REQUIRE(touchCommitSteps(0,ed.draft));
  CHECK(ph.rows[7].volume==49);
  CHECK(touch::chosenChop(ph.rows[1],128)==127);
  CHECK(ph.rows[1].dynamics.timingUs(32)==93750);
  REQUIRE(editHistoryUndo());
  CHECK_FALSE(editHistoryCanUndo());
  CHECK(ph.rows[7].volume==100);
  CHECK(ph.rows[1].dynamics.micros==0);
  CHECK(S::slot(ph.rows[1],S::Reverb)<0);
  REQUIRE(editHistoryRedo());
  CHECK(ph.rows[7].volume==49);
  CHECK(touch::chosenChop(ph.rows[1],128)==127);
  CHECK(S::slot(ph.rows[1],S::Reverb)>=0);
  CHECK(S::slot(ph.rows[1],S::Delay)>=0);
}
