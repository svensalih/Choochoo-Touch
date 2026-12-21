#include "doctest.h"
#include "edit_history.h"
#include "app.h"
#include "project_utils.h"
#include "touch_song.h"
#include "screens.h"
#include "screen_instrument.h"
#include "chipnomad_lib_live_stick.h"
#include "pattern_utils.h"
#include "copy_paste.h"
#include "soundbank_runtime.h"
#include <cstdlib>
#include <cstring>
#include <array>

namespace {
struct HistoryFixture {
  ChipNomadState* previous = chipnomadState;
  HistoryFixture() {
    chipnomadState = chipnomadCreate();
    REQUIRE(chipnomadState);
    projectFree(&chipnomadState->project);
    projectInitAY(&chipnomadState->project);
    initDefaultAppSettings();
    screensInitAll();
    currentScreen = &screenSong;
    inputRawCallback = nullptr;
    chipnomadSetMotionRecordMode(0, 0);
    editHistoryClear();
  }
  ~HistoryFixture() {
    editHistoryClear();
    chipnomadDestroy(chipnomadState);
    chipnomadState = previous;
  }
  Project& project() { return chipnomadState->project; }
  void engine(int index, InstrumentType type) {
    auto& i = project().instruments[index];
    getInstrumentFunctions(i.type).free(&i);
    i = {};
    i.type = type;
    getInstrumentFunctions(type).init(&i);
  }
  void note(uint8_t value) {
    EditHistoryScope edit("Note");
    REQUIRE(editHistoryCapture(EditObject::phrase, 0));
    project().phrases[0].rows[0].note = value;
  }
};
}

TEST_CASE_FIXTURE(HistoryFixture, "Undo combines nested editor changes and redoes exact bytes") {
  auto& p = project();
  std::array<uint8_t, sizeof(p.song)> oldSong;
  std::memcpy(oldSong.data(), p.song, sizeof(p.song));
  const Phrase oldPhrase = p.phrases[0];
  const Chain oldChain = p.chains[0];
  const Table oldTable = p.tables[7];
  {
    EditHistoryScope edit("Compound");
    REQUIRE(editHistoryCapture(EditObject::song));
    p.song[2][1] = 0;
    p.songHighlight[2][1] = 1;
    {
      EditHistoryScope nested("Nested");
      REQUIRE(editHistoryCapture(EditObject::phrase, 0));
      REQUIRE(editHistoryCapture(EditObject::chain, 0));
      REQUIRE(editHistoryCapture(EditObject::table, 7));
      p.phrases[0].rows[3].note = 67;
      p.chains[0].rows[2].phrase = 0;
      p.tables[7].rows[4].volume = 93;
    }
  }
  const Phrase newPhrase = p.phrases[0];
  REQUIRE(editHistoryUndo());
  CHECK(std::memcmp(p.song, oldSong.data(), sizeof(p.song)) == 0);
  CHECK(p.songHighlight[2][1] == 0);
  CHECK(std::memcmp(&p.phrases[0], &oldPhrase, sizeof(Phrase)) == 0);
  CHECK(std::memcmp(&p.chains[0], &oldChain, sizeof(Chain)) == 0);
  CHECK(std::memcmp(&p.tables[7], &oldTable, sizeof(Table)) == 0);
  CHECK_FALSE(editHistoryCanUndo());
  REQUIRE(editHistoryRedo());
  CHECK(std::memcmp(&p.phrases[0], &newPhrase, sizeof(Phrase)) == 0);
  CHECK(p.song[2][1] == 0);
  CHECK(p.songHighlight[2][1] == 1);
  CHECK(p.tables[7].rows[4].volume == 93);
}

TEST_CASE_FIXTURE(HistoryFixture, "Undo preserves redo for no-ops and branches on a real edit") {
  note(60);
  note(61);
  REQUIRE(editHistoryUndo());
  note(60);
  CHECK(editHistoryCanRedo());
  REQUIRE(editHistoryRedo());
  CHECK(project().phrases[0].rows[0].note == 61);
  REQUIRE(editHistoryUndo());
  note(72);
  CHECK_FALSE(editHistoryCanRedo());
  REQUIRE(editHistoryUndo());
  CHECK(project().phrases[0].rows[0].note == 60);
}

TEST_CASE_FIXTURE(HistoryFixture, "Undo groups held repeats and release reconciliation") {
  const uint8_t before = project().phrases[0].rows[0].note;
  editHistoryGesture(true); note(60);
  editHistoryGesture(true); note(61);
  editHistoryGesture(false);
  {
    EditHistoryScope release("Release");
    REQUIRE(editHistoryCapture(EditObject::chain, 0));
    project().chains[0].rows[0].phrase = 0;
  }

  REQUIRE(editHistoryUndo());
  CHECK(project().phrases[0].rows[0].note == before);
  CHECK(project().chains[0].rows[0].phrase == EMPTY_VALUE_16);
  CHECK_FALSE(editHistoryCanUndo());
  REQUIRE(editHistoryRedo());
  CHECK(project().phrases[0].rows[0].note == 61);
  CHECK(project().chains[0].rows[0].phrase == 0);
}

TEST_CASE_FIXTURE(HistoryFixture, "Undo does not merge an earlier action after a no-op press") {
  note(60);
  editHistoryGesture(true);
  { EditHistoryScope press("Press only"); }
  editHistoryGesture(true); note(61);
  editHistoryGesture(false);
  { EditHistoryScope release("Release"); }
  REQUIRE(editHistoryUndo());
  CHECK(project().phrases[0].rows[0].note == 60);
  CHECK(editHistoryCanUndo());
}

TEST_CASE_FIXTURE(HistoryFixture, "Undo restores clone-on-write phrase references atomically") {
  auto& p = project();
  p.chains[0].rows[0].phrase = 0;
  p.chains[0].rows[1].phrase = 0;
  p.phrases[0].rows[0].note = 60;
  int fresh;
  {
    EditHistoryScope edit("Shared phrase");
    fresh = chainEnsureBarExclusive(&p, 0, 0);
    REQUIRE(fresh != EMPTY_VALUE_16);
    REQUIRE(fresh != 0);
    REQUIRE(editHistoryCapture(EditObject::phrase, fresh));
    p.phrases[fresh].rows[0].note = 72;
  }
  REQUIRE(editHistoryUndo());
  CHECK(p.chains[0].rows[0].phrase == 0);
  CHECK(p.phrases[fresh].rows[0].note == EMPTY_VALUE_8);
  CHECK(p.phrases[0].rows[0].note == 60);
  REQUIRE(editHistoryRedo());
  CHECK(p.chains[0].rows[0].phrase == fresh);
  CHECK(p.chains[0].rows[1].phrase == 0);
  CHECK(p.phrases[fresh].rows[0].note == 72);
}

TEST_CASE_FIXTURE(HistoryFixture, "banked deep clone preserves shared phrases and is undoable") {
  auto& p = project();
  p.chains[3].rows[0].phrase = 5;
  p.chains[3].rows[1].phrase = 6;
  p.chains[3].rows[2].phrase = 5;
  p.phrases[5].rows[0].note = 60;
  {
    EditHistoryScope edit("Clone");
    REQUIRE(deepCloneChain(3, 1));
  }
  CHECK(p.chains[3].rows[0].phrase == 0x20);
  CHECK(p.chains[3].rows[1].phrase == 0x21);
  CHECK(p.chains[3].rows[2].phrase == 0x20);
  REQUIRE(editHistoryUndo());
  CHECK(p.chains[3].rows[0].phrase == 5);
  CHECK(p.chains[3].rows[1].phrase == 6);
  CHECK(p.phrases[0x20].rows[0].note == EMPTY_VALUE_8);
  REQUIRE(editHistoryRedo());
  CHECK(p.chains[3].rows[0].phrase == 0x20);
  CHECK(p.phrases[0x20].rows[0].note == 60);
}

TEST_CASE_FIXTURE(HistoryFixture, "Undo bounds actions and rolls back an oversized transaction") {
  for (int i = 0; i < 80; ++i) note(uint8_t(i));
  int undone = 0;
  while (editHistoryCanUndo()) { REQUIRE(editHistoryUndo()); ++undone; }
  CHECK(undone == 64);
  CHECK(editHistoryBytes() <= 256 * 1024);
  editHistoryClear();
  const uint8_t before = project().phrases[0].rows[0].note;
  bool rejected = false;
  {
    EditHistoryScope edit("Too large");
    for (int i = 0; i < PROJECT_MAX_PHRASES; ++i) {
      if (!editHistoryCapture(EditObject::phrase, i)) { rejected = true; break; }
      project().phrases[i].rows[0].note = 100;
    }
  }
  CHECK(rejected);
  CHECK(project().phrases[0].rows[0].note == before);
  for (int i = 1; i < PROJECT_MAX_PHRASES; ++i)
    CHECK(project().phrases[i].rows[0].note == EMPTY_VALUE_8);
  CHECK_FALSE(editHistoryCanUndo());
  CHECK(editHistoryBytes() <= 256 * 1024);
}

TEST_CASE_FIXTURE(HistoryFixture, "Undo owns sampler PCM and refuses an over-budget engine change") {
  engine(10, InstrumentType::Sample);
  auto& sample = project().instruments[10].chip.sample;
  sample.frameCount = 4; sample.channels = 2;
  sample.data = static_cast<int16_t*>(malloc(8 * sizeof(int16_t)));
  REQUIRE(sample.data);
  for (int i = 0; i < 8; ++i) sample.data[i] = int16_t(i * 213 - 700);
  {
    EditHistoryScope edit("Engine");
    REQUIRE(editHistoryCaptureInstrument(10));
    engine(10, InstrumentType::Braids);
  }
  CHECK(editHistoryResourceBytes() == 16);
  REQUIRE(editHistoryUndo());
  CHECK(project().instruments[10].type == InstrumentType::Sample);
  for (int i = 0; i < 8; ++i) CHECK(project().instruments[10].chip.sample.data[i] == i * 213 - 700);
  REQUIRE(editHistoryRedo());
  CHECK(project().instruments[10].type == InstrumentType::Braids);
  editHistoryClear();
  engine(10, InstrumentType::Sample);
  auto& large = project().instruments[10].chip.sample;
  large.frameCount = 4 * 1024 * 1024 + 1; large.channels = 1;
  large.data = static_cast<int16_t*>(malloc(size_t(large.frameCount) * sizeof(int16_t)));
  REQUIRE(large.data);
  auto* original = large.data;
  projectModified = 0;
  {
    EditHistoryScope edit("Too much PCM");
    projectModified = 1;
    CHECK_FALSE(editHistoryCaptureInstrument(10));
  }
  CHECK(projectModified == 0);
  CHECK(project().instruments[10].type == InstrumentType::Sample);
  CHECK(project().instruments[10].chip.sample.data == original);
  CHECK_FALSE(editHistoryCanUndo());
  --large.frameCount;
  large.data[0] = 99;
  large.data[large.frameCount - 1] = 44;
  {
    EditHistoryScope edit("Exact resource limit");
    REQUIRE(editHistoryCaptureInstrument(10));
    engine(10, InstrumentType::Braids);
  }
  CHECK(editHistoryResourceBytes() == 8 * 1024 * 1024);
  REQUIRE(editHistoryUndo());
  CHECK(project().instruments[10].chip.sample.data[0] == 99);
  CHECK(project().instruments[10].chip.sample.data[4 * 1024 * 1024 - 1] == 44);
}

TEST_CASE_FIXTURE(HistoryFixture, "Undo clones wavetable resources without aliasing the source") {
  engine(10, InstrumentType::BYOWTBL);
  for (int n = 0; n < 2; ++n) {
    auto& s = project().instruments[10].chip.scwf.oscillator[n];
    s.frameCount = 2; s.channels = 1;
    s.data = static_cast<int16_t*>(malloc(4));
    REQUIRE(s.data);
    s.data[0] = int16_t(700 + n); s.data[1] = -400;
  }
  REQUIRE(cloneInstrument(10, 11));
  for (int n = 0; n < 2; ++n) {
    CHECK(project().instruments[11].chip.scwf.oscillator[n].data != project().instruments[10].chip.scwf.oscillator[n].data);
    CHECK(project().instruments[11].chip.scwf.oscillator[n].data[0] == 700 + n);
  }
  REQUIRE(editHistoryUndo());
  CHECK(project().instruments[11].type == InstrumentType::none);
  CHECK(project().instruments[10].chip.scwf.oscillator[0].data[0] == 700);
  REQUIRE(editHistoryRedo());
  CHECK(project().instruments[11].chip.scwf.oscillator[1].data[0] == 701);
}

TEST_CASE_FIXTURE(HistoryFixture, "Undo retains SoundFont handles until history eviction") {
  engine(10, InstrumentType::SoundFont);
  auto prepared = std::make_shared<soundbank::PreparedPreset>();
  prepared->bytes = 16;
  std::weak_ptr<const soundbank::PreparedPreset> weak = prepared;
  const auto handle = soundbank::publish(prepared);
  prepared.reset();
  project().instruments[10].chip.soundfont.prepared = handle;
  {
    EditHistoryScope edit("SoundFont engine");
    REQUIRE(editHistoryCaptureInstrument(10));
    engine(10, InstrumentType::Braids);
  }
  soundbank::collect([](uint32_t) { return false; });
  REQUIRE(soundbank::prepared(handle));
  REQUIRE(editHistoryUndo());
  CHECK(project().instruments[10].chip.soundfont.prepared == handle);
  soundbank::collect([&](uint32_t h) { return h == handle; });
  REQUIRE(editHistoryRedo());
  editHistoryClear();
  soundbank::collect([](uint32_t) { return false; });
  CHECK_FALSE(soundbank::prepared(handle));
  CHECK(weak.expired());
}

TEST_CASE_FIXTURE(HistoryFixture, "Undo records model side effects and barriers unrelated parameter edits") {
  engine(10, InstrumentType::Braids);
  auto& b = project().instruments[10].chip.braids;
  const auto original = b;
  {
    EditHistoryScope edit("Model");
    REQUIRE(editHistoryCaptureModel(10));
    b.model = 3; b.timbre = 1234;
  }
  REQUIRE(editHistoryUndo());
  CHECK(b.model == original.model);
  CHECK(b.timbre == original.timbre);
  REQUIRE(editHistoryRedo());
  {
    EditHistoryScope edit("Parameter outside initial scope");
    REQUIRE(editHistoryCaptureModel(10));
    b.color = 999;
  }
  CHECK_FALSE(editHistoryCanUndo());
  CHECK_FALSE(editHistoryCanRedo());
  CHECK(b.color == 999);
}

TEST_CASE_FIXTURE(HistoryFixture, "Undo remapping consumes repeats and releases after a mapping change") {
  note(60); note(61);
  const InputCode input{InputDeviceType::gamepad, 12345};
  appSettings.keyMapping.keyUndo[0] = input;
  CHECK(editHistoryInput(input, true));
  CHECK(project().phrases[0].rows[0].note == 60);
  CHECK(editHistoryInput(input, true));
  CHECK(project().phrases[0].rows[0].note == 60);
  appSettings.keyMapping.keyUndo[0] = {InputDeviceType::none, 0};
  CHECK(editHistoryInput(input, false));
  CHECK_FALSE(editHistoryInput(input, true));
  CHECK(editHistoryInput({InputDeviceType::logical, keyRedo}, true));
  CHECK(editHistoryInput({InputDeviceType::logical, keyRedo}, false));
  CHECK(project().phrases[0].rows[0].note == 61);
}

#include "touch_song.h"
TEST_CASE_FIXTURE(HistoryFixture,"Phrase copy preserves music and shares only instrument references") {
  auto& p=project();
  for (auto mode:{ViewMode::classic,ViewMode::simplified}) {
    editHistoryClear();
    p.viewMode=mode;
    chainClear(&p.chains[7]);
    patternClear(&p.patterns[7]);
    p.patterns[7].length=2;
    REQUIRE(touch::writeBar(p,7,0,false,12));
    REQUIRE(touch::writeBar(p,7,0,true,-5));
    REQUIRE(touch::writeBar(p,7,1,false,13));
    auto& step=p.phrases[12].rows[15];
    step.note=48; step.instrument=3; step.volume=97; step.fx[2].value=121;
    touch::PhraseCopy clip;
    REQUIRE(clip.capture(p,7,0));
    step.note=52;
    CHECK(clip.paste(p,7,1,0,false)==-1);
    CHECK(clip.paste(p,7,15,0,true)==-1);
    REQUIRE(clip.paste(p,7,0,0,true)==2);
    int id=touch::barValue(p,7,2);
    REQUIRE(id<PROJECT_MAX_PHRASES);
    CHECK(id!=12);
    CHECK(touch::barValue(p,7,2,true)==-5);
    REQUIRE(editHistoryUndo());
    CHECK(touch::barValue(p,7,2)==EMPTY_VALUE_16);
    CHECK(p.patterns[7].length==2);
    REQUIRE(editHistoryRedo());
    CHECK(touch::barValue(p,7,2)==id);
    auto& copy=p.phrases[id].rows[15];
    CHECK(copy.note==48);
    CHECK(copy.volume==97);
    CHECK(copy.instrument==3);
    CHECK(copy.fx[2].value==121);
    copy.note=65;
    CHECK(step.note==52);
    REQUIRE(clip.paste(p,7,3,0,false)==3);
    CHECK(touch::barValue(p,7,3)!=id);
  }
}

TEST_CASE_FIXTURE(HistoryFixture, "First Phrase edit on a blank track is one reversible action") {
  auto& p=project();
  REQUIRE(p.song[0][1]==EMPTY_VALUE_16);
  int chain,phrase;
  {
    EditHistoryScope edit("Touch step");
    REQUIRE(touch::createAtCursor(p,0,1,0));
    chain=p.song[0][1];
    phrase=touch::barValue(p,chain,0);
    REQUIRE(phrase<PROJECT_MAX_PHRASES);
    REQUIRE(editHistoryCapture(EditObject::phrase,phrase));
    p.phrases[phrase].rows[12].note=48;
  }
  REQUIRE(editHistoryUndo());
  CHECK(p.song[0][1]==EMPTY_VALUE_16);
  CHECK(p.chains[chain].rows[0].phrase==EMPTY_VALUE_16);
  CHECK(p.phrases[phrase].rows[12].note==EMPTY_VALUE_8);
  REQUIRE(editHistoryRedo());
  CHECK(p.song[0][1]==chain);
  CHECK(p.chains[chain].rows[0].phrase==phrase);
  CHECK(p.phrases[phrase].rows[12].note==48);
}

TEST_CASE_FIXTURE(HistoryFixture, "Make unique isolates one Song cell and one bar in one Undo") {
  auto& p=project();
  p.viewMode=ViewMode::classic;
  SUBCASE("Simplified pattern with hidden data") { p.viewMode=ViewMode::simplified; }
  SUBCASE("Classic chain") {}
  const bool simple=p.viewMode==ViewMode::simplified;
  p.song[2][1]=p.song[9][0]=p.song[9][1]=7;
  p.songHighlight[9][1]=1;
  p.patterns[7].length=3;
  auto set=[&](int bar,int id,int tr) {
    if (simple) p.patterns[7].bars[bar]={uint16_t(id),uint8_t(tr)};
    else p.chains[7].rows[bar]={uint16_t(id),uint8_t(tr)};
  };
  set(0,51,3);
  set(1,52,-7);
  set(2,51,0);
  set(15,1000,11);
  auto& phrase=p.phrases[52];
  for (int i=0;i<16;++i) {
    auto& r=phrase.rows[i];
    r.note=42+i;
    r.instrument=i;
    r.volume=100-i;
    r.timing=i%5-2;
    r.swing=57;
    r.noteEQ.hz[1]=920+i;
    r.noteEQ.gain[1]=-5;
    r.noteEQ.q[1]=48;
    for (int j=0;j<3;++j) r.fx[j]={FXId(j),uint8_t(i+j)};
  }
  const Phrase before=phrase;
  CHECK(touch::PhraseUsage(p).shared(7,52));
  REQUIRE(touch::makeUnique(p,9,1,1)==touch::UniqueResult::changed);
  const int dest=p.song[9][1];
  REQUIRE(dest<PROJECT_MAX_CHAINS);
  REQUIRE(dest!=7);
  const int id=touch::barValue(p,dest,1);
  REQUIRE(id<PROJECT_MAX_PHRASES);
  REQUIRE(id!=52);
  CHECK(p.song[2][1]==7);
  CHECK(p.song[9][0]==7);
  CHECK(p.songHighlight[9][1]==1);
  CHECK(touch::barValue(p,7,1)==52);
  CHECK(touch::barValue(p,dest,1,true)==-7);
  if (simple) CHECK(p.patterns[dest].length==3);
  for (int i=0;i<16;++i) {
    if (i!=1) CHECK(touch::barValue(p,dest,i)==touch::barValue(p,7,i));
    CHECK(touch::barValue(p,dest,i,true)==touch::barValue(p,7,i,true));
  }
  CHECK(std::memcmp(&before,&p.phrases[id],sizeof(Phrase))==0);
  CHECK_FALSE(touch::PhraseUsage(p).shared(dest,id));
  CHECK(touch::PhraseUsage(p).shared(dest,51));
  REQUIRE(editHistoryUndo());
  CHECK_FALSE(editHistoryCanUndo());
  CHECK(p.song[9][1]==7);
  CHECK(touch::barValue(p,dest,1)==EMPTY_VALUE_16);
  CHECK(phraseIsEmpty(&p,id));
  REQUIRE(editHistoryRedo());
  CHECK(p.song[9][1]==dest);
  CHECK(touch::barValue(p,dest,1)==id);
  CHECK(std::memcmp(&before,&p.phrases[id],sizeof(Phrase))==0);
  p.phrases[id].rows[15].note=67;
  CHECK(std::memcmp(&before,&phrase,sizeof(Phrase))==0);
}

TEST_CASE_FIXTURE(HistoryFixture, "Make unique reuses an exclusive parent even when all chains are full") {
  auto& p=project();
  p.viewMode=ViewMode::classic;
  p.song[5][0]=8;
  for (int i=0;i<PROJECT_MAX_CHAINS;++i) p.chains[i].rows[0].phrase=100;
  p.chains[8].rows[15]={100,252};
  REQUIRE(touch::makeUnique(p,5,0,15)==touch::UniqueResult::changed);
  CHECK(p.song[5][0]==8);
  int id=p.chains[8].rows[15].phrase;
  REQUIRE(id!=100);
  CHECK(p.chains[8].rows[15].transpose==252);
  CHECK(p.chains[8].rows[0].phrase==100);
  CHECK(p.chains[9].rows[0].phrase==100);
  CHECK(touch::makeUnique(p,5,0,15)==touch::UniqueResult::unchanged);
  REQUIRE(editHistoryUndo());
  CHECK_FALSE(editHistoryCanUndo());
  CHECK(p.chains[8].rows[15].phrase==100);
  CHECK(editHistoryCanRedo());
}

TEST_CASE_FIXTURE(HistoryFixture, "Make unique never partially detaches or loses redo on failure") {
  auto& p=project();
  p.viewMode=ViewMode::classic;
  p.song[3][0]=p.song[4][0]=5;
  p.chains[5].rows[0]={45,2};
  note(65);
  REQUIRE(editHistoryUndo());
  auto revision=editHistoryRevision();
  SUBCASE("No chain space") {
    for (auto& chain:p.chains) chain.rows[1].phrase=2;
    CHECK(touch::makeUnique(p,4,0,0)==touch::UniqueResult::noChain);
  }
  SUBCASE("No phrase space") {
    for (auto& ph:p.phrases) ph.rows[0].note=34;
    CHECK(touch::makeUnique(p,4,0,0)==touch::UniqueResult::noPhrase);
    CHECK(chainSlotIsPristine(&p,16));
  }
  SUBCASE("Empty, hidden or invalid target") {
    CHECK(touch::makeUnique(p,4,0,1)==touch::UniqueResult::unchanged);
    CHECK(touch::makeUnique(p,4,-1,0)==touch::UniqueResult::unchanged);
    CHECK(touch::makeUnique(p,4,0,16)==touch::UniqueResult::unchanged);
    CHECK(touch::makeUnique(p,PROJECT_MAX_LENGTH,0,0)==touch::UniqueResult::unchanged);
    p.viewMode=ViewMode::simplified;
    p.patterns[5].length=1;
    p.patterns[5].bars[1].phrase=45;
    CHECK(touch::makeUnique(p,4,0,1)==touch::UniqueResult::unchanged);
  }
  CHECK(p.song[4][0]==5);
  CHECK(p.chains[5].rows[0].phrase==45);
  CHECK(editHistoryRevision()==revision);
  CHECK_FALSE(editHistoryCanUndo());
  CHECK(editHistoryCanRedo());
}
