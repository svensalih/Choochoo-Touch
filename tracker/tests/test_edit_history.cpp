#include "doctest.h"
#include "edit_history.h"
#include "track_saturation.h"
#include "touch_age_print.h"
#include "app.h"
#include "project_utils.h"
#include "touch_song.h"
#include "touch_suggest.h"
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
#include "touch_suggest.h"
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

#include "touch_arrangement.h"

TEST_CASE_FIXTURE(HistoryFixture,"Arrange lists this track first and shares the selected reference") {
  auto& p=project();
  p.song[1][1]=p.song[5][1]=61;
  p.song[0][0]=34;
  p.chains[61].rows[0].phrase=610;
  p.chains[61].rows[1].phrase=610;
  p.chains[34].rows[0]={333,251};
  p.phrases[610].rows[1].note=48;
  p.chains[200].rows[0].phrase=900;
  p.phrases[900].rows[0].note=60;
  touch::Arrangement pick;
  REQUIRE(pick.open(p,false,3,1,0));
  CHECK(pick.count==3);
  CHECK(pick.idAt(3)==61);
  CHECK(pick.idAt(4)==34);
  CHECK(pick.idAt(5)==200);
  CHECK(pick.items[2].source.track==-1);
  CHECK(pick.idAt(6)==-1);
  CHECK(pick.bars(p,61)==2);
  CHECK_FALSE(editHistoryCanUndo());
  REQUIRE(pick.open(p,true,0,0,0));
  CHECK(pick.count==3);
  CHECK(pick.idAt(3)==333);
  CHECK(pick.idAt(4)==610);
  CHECK(pick.idAt(5)==900);
  CHECK(pick.items[1].source.song==1);
  CHECK_FALSE(pick.matches(p,1,0,0));
  REQUIRE(pick.placePhrase(p,610));
  CHECK(p.chains[34].rows[0].phrase==610);
  CHECK(p.chains[34].rows[0].transpose==251);
  CHECK_FALSE(pick.placePhrase(p,333));
  REQUIRE(editHistoryUndo());
  CHECK(p.chains[34].rows[0].phrase==333);
  REQUIRE(editHistoryRedo());
  CHECK(p.chains[34].rows[0].phrase==610);
  CHECK(p.chains[61].rows[1].phrase==610);
}

TEST_CASE_FIXTURE(HistoryFixture,"Arrange places in a missing parent and undoes both changes together") {
  auto& p=project();
  SUBCASE("Legacy pattern") { p.viewMode=ViewMode::simplified; }
  SUBCASE("Chain") { p.viewMode=ViewMode::classic; }
  touch::Arrangement pick;
  REQUIRE(pick.open(p,true,5,0,0));
  REQUIRE(pick.placePhrase(p,1023));
  int chain=p.song[5][0];
  REQUIRE(chain<PROJECT_MAX_CHAINS);
  CHECK(touch::barValue(p,chain,0)==1023);
  REQUIRE(editHistoryUndo());
  CHECK(p.song[5][0]==EMPTY_VALUE_16);
  CHECK_FALSE(editHistoryCanUndo());
  REQUIRE(editHistoryRedo());
  REQUIRE(pick.open(p,true,5,0,1));
  REQUIRE(pick.placePhrase(p,0,true));
  CHECK(touch::barValue(p,chain,1)<PROJECT_MAX_PHRASES);
  CHECK(pick.bars(p,chain)==2);
  REQUIRE(editHistoryUndo());
  CHECK(pick.bars(p,chain)==1);
  CHECK_FALSE(pick.open(p,true,255,1,1));
  REQUIRE(pick.open(p,true,7,0,0));
  for (auto& f:p.phrases) f.rows[0].note=55;
  CHECK_FALSE(pick.placePhrase(p,0,true));
  CHECK(p.song[7][0]==EMPTY_VALUE_16);
  CHECK(editHistoryCanRedo());
}

TEST_CASE_FIXTURE(HistoryFixture,"Arrange names survive undo redo copying and project reload") {
  auto& p=project();
  touch::Arrangement list;
  p.song[0][0]=16;
  p.chains[16].rows[0].phrase=402;
  p.phrases[402].rows[0].note=49;
  REQUIRE(list.open(p,false,0,0,0));
  CHECK_FALSE(list.rename(p,16,"intro\nend"));
  CHECK_FALSE(list.rename(p,16,"1234567890123456"));
  REQUIRE(list.rename(p,16,"Intro A"));
  REQUIRE(editHistoryUndo());
  CHECK(!*p.chains[16].name);
  REQUIRE(editHistoryRedo());
  CHECK(!strcmp(p.chains[16].name,"Intro A"));
  REQUIRE(list.open(p,true,0,0,0));
  REQUIRE(list.rename(p,402,"Kick 01"));
  touch::PhraseCopy clip;
  REQUIRE(clip.capture(p,16,0));
  REQUIRE(clip.paste(p,16,0,0,true)==1);
  int copy=p.chains[16].rows[1].phrase;
  CHECK(!strcmp(p.phrases[copy].name,"Kick 01"));
  const char* file="build/tests/arrange-labels.cct";
  REQUIRE(projectSave(&p,file)==0);
  editHistoryClear();
  projectFree(&p);
  projectInitTouchSong(&p);
  REQUIRE(projectLoad(&p,file)==0);
  CHECK(!strcmp(p.chains[16].name,"Intro A"));
  CHECK(!strcmp(p.phrases[402].name,"Kick 01"));
  CHECK(p.phrases[402].rows[0].note==49);
  CHECK(!strcmp(p.phrases[copy].name,"Kick 01"));
  REQUIRE(list.open(p,true,0,0,0));
  REQUIRE(list.rename(p,402,""));
  CHECK(!*p.phrases[402].name);
  CHECK(!strcmp(p.phrases[copy].name,"Kick 01"));
}

TEST_CASE_FIXTURE(HistoryFixture,"Arrange audition resolves unplaced music without changing project or undo") {
  auto& p=project();
  SUBCASE("Legacy pattern") { p.viewMode=ViewMode::simplified; }
  SUBCASE("Classic chain") { p.viewMode=ViewMode::classic; }
  p.song[0][1]=5;
  p.chains[0].rows[0]={45,7};
  p.patterns[0].length=3;
  p.patterns[0].bars[0]={8,9};
  p.chains[22].rows[0].phrase=192;
  p.patterns[22].length=1;
  p.patterns[22].bars[0].phrase=192;
  p.phrases[192].rows[0].note=48;
  p.phrases[1023].rows[0].note=50;
  chipnomadInitChips(chipnomadState,44100,nullptr);
  auto& a=chipnomadState->audioProject;
  auto& t=chipnomadState->playbackState.tracks[1];
  auto render=[&] {
    float out[256]{};
    for (int i=0;i<20;i++) chipnomadRender(chipnomadState,out,128);
    CHECK(a.song[0][1]==5);
    CHECK(a.chains[0].rows[0].phrase==45);
    CHECK(a.chains[0].rows[0].transpose==7);
    CHECK(a.patterns[0].length==3);
    CHECK(a.patterns[0].bars[0].phrase==8);
    CHECK(a.patterns[0].bars[0].transpose==9);
    CHECK(p.song[0][1]==5);
    CHECK_FALSE(editHistoryCanUndo());
  };
  CHECK_FALSE(chipnomadAuditionReference(chipnomadState,-1,false,0));
  CHECK_FALSE(chipnomadAuditionReference(chipnomadState,0,false,PROJECT_MAX_CHAINS));
  CHECK_FALSE(chipnomadAuditionReference(chipnomadState,0,true,PROJECT_MAX_PHRASES));
  REQUIRE(chipnomadAuditionReference(chipnomadState,1,false,22));
  render();
  CHECK(t.mode==PlaybackMode::chain);
  REQUIRE(chipnomadAuditionReference(chipnomadState,1,true,1023,-2));
  render();
  CHECK(t.mode==PlaybackMode::phrase);
  REQUIRE(chipnomadAuditionReference(chipnomadState,1,false,22));
  chipnomadQueuePlaybackStop(chipnomadState);
  render();
  CHECK(t.mode==PlaybackMode::stopped);
}

#include "touch_panel.h"

// Use the Android picker handlers with a simulated screen and storage dialog.
// History, project data, reference resolution and audition use the real engine.
namespace touch::arrangeTest {
static int song,track,bar;
static auto *pSongRow=&song,*pSongTrack=&track,*pChainRow=&bar;
static int chainField,chainTop,songTop,bank,tab,dialog,published;
static Dock tools=Dock::closed;
static Arrangement arrangement;
static void touchInvalidate() {}
static void restoreSound(int) {}
static bool appendTarget(int) { return false; }
static void silence() {}
static void appPublishProjectEdit() { ++published; }
static void touchSelectSong(int r,int t) { song=r; track=t; }
static void androidStorage(int kind,const char*) { dialog=kind; }
static void switchLevel(Page,int dest) { tab=dest; }
static void stopArrangement() {
  if (arrangement.listening) chipnomadQueuePlaybackStop(chipnomadState);
  arrangement.listening=false;
}
static void closeArrangement() { stopArrangement(); arrangement.active=false; }
static const char* number(const char* fmt,int n) {
  static char text[64];
  snprintf(text,sizeof(text),fmt,n);
  return text;
}
static bool touchAssignSong(int r,int t,int id) {
  EditHistoryScope edit("Song cell");
  if (!editHistoryCapture(EditObject::song)) return false;
  chipnomadState->project.song[r][t]=id;
  return true;
}
#include "touch_arrangement.inc"

TEST_CASE_FIXTURE(HistoryFixture,"Arrange Android gestures separate audition, assignment, name and editing") {
  auto& p=project();
  tab=dialog=published=songTop=chainTop=bank=song=track=bar=0;
  p.song[0][0]=16;
  p.chains[16].rows[0].phrase=16;
  p.chains[16].rows[1].phrase=17;
  p.phrases[200].rows[0].note=48;
  REQUIRE(openArrangement(Page::song,4,1));
  CHECK(std::strstr(arrangementText(3,0),"2 bars"));
  arrangementGesture(3,1);
  CHECK(arrangement.listening);
  CHECK(p.song[1][0]==EMPTY_VALUE_16);
  arrangementTap(14,2);
  CHECK_FALSE(arrangement.active);
  CHECK_FALSE(editHistoryCanUndo());
  REQUIRE(openArrangement(Page::song,4,1));
  arrangementGesture(3,3);
  CHECK(tab==1);
  CHECK(song==0);
  CHECK(p.song[1][0]==EMPTY_VALUE_16);
  REQUIRE(openArrangement(Page::song,4,1));
  arrangementGesture(3,2);
  CHECK(p.song[1][0]==16);
  CHECK(published==1);
  CHECK_FALSE(arrangement.active);
  REQUIRE(editHistoryUndo());
  CHECK(p.song[1][0]==EMPTY_VALUE_16);
  REQUIRE(editHistoryRedo());
  REQUIRE(openArrangement(Page::chain,3,1));
  CHECK(std::strstr(arrangementText(1,0),"shared"));
  CHECK(std::strstr(arrangementText(3,0),"16 steps"));
  arrangementTap(14,0);
  CHECK(dialog==10);
  arrangementDialog(dialog,"Fill");
  CHECK(!strcmp(p.phrases[17].name,"Fill"));
  CHECK(std::strstr(arrangementText(3,0),"Fill"));
  CHECK(arrangement.idAt(5)==200);
  arrangementGesture(5,3);
  CHECK(arrangement.unplaced==200);
  CHECK(p.chains[16].rows[1].phrase==17);
  arrangementTap(14,2);
  REQUIRE(openArrangement(Page::chain,3,1));
  arrangementTap(2,1);
  CHECK(dialog==12);
  arrangementDialog(dialog,"1024");
  CHECK(arrangement.active);
  arrangementDialog(dialog,"200");
  CHECK(p.chains[16].rows[1].phrase==200);
  CHECK_FALSE(arrangement.active);
  REQUIRE(editHistoryUndo());
  CHECK(p.chains[16].rows[1].phrase==17);
  REQUIRE(openArrangement(Page::chain,3,1));
  arrangementGesture(5,3);
  arrangementTap(13,0);
  CHECK(tab==2);
  CHECK(p.chains[16].rows[1].phrase==200);
  REQUIRE(openArrangement(Page::chain,3,1));
  arrangementTap(2,2);
  CHECK(p.chains[16].rows[1].phrase==EMPTY_VALUE_16);
  REQUIRE(openArrangement(Page::chain,3,1));
  arrangementTap(2,0);
  CHECK(p.chains[16].rows[1].phrase<PROJECT_MAX_PHRASES);
  CHECK(p.phrases[200].rows[0].note==48);
  REQUIRE(openArrangement(Page::song,5,1));
  arrangementTap(2,0);
  CHECK(p.song[2][0]<PROJECT_MAX_CHAINS);
  CHECK(p.song[2][0]!=16);
  REQUIRE(editHistoryUndo());
  CHECK(p.song[2][0]==EMPTY_VALUE_16);
}
}

TEST_CASE_FIXTURE(HistoryFixture,"Track names are independent of cells and survive history and save") {
  auto& p=project();
  p.song[0][0]=p.song[0][1]=16;
  p.chains[16].rows[0].phrase=32;
  std::strcpy(p.chains[16].name,"Shared");
  touch::TrackNameEdit first{0,editHistoryRevision()},second{1,editHistoryRevision()};
  REQUIRE(second.apply(p,"Bass"));
  CHECK_FALSE(first.apply(p,"Stale"));
  CHECK_FALSE(second.apply(p,"Repeated"));
  CHECK(!*p.trackNames[0]);
  REQUIRE(editHistoryUndo());
  CHECK(!*p.trackNames[1]);
  REQUIRE(editHistoryRedo());
  CHECK(!strcmp(p.trackNames[1],"Bass"));
  auto rename=[&](int t,const char* text) {
    return touch::TrackNameEdit{t,editHistoryRevision()}.apply(p,text);
  };
  CHECK_FALSE(rename(-1,"Invalid"));
  CHECK_FALSE(rename(PROJECT_MAX_TRACKS,"Invalid"));
  CHECK_FALSE(rename(1,"Bass\nBreak"));
  CHECK_FALSE(rename(1,"0123456789abcdef"));
  CHECK(rename(7,"Perc-2"));
  CHECK(rename(0,"Drums"));
  const char* file="build/tests/track-names.cct";
  REQUIRE(projectSave(&p,file)==0);
  editHistoryClear();
  projectFree(&p);
  projectInitTouchSong(&p);
  REQUIRE(projectLoad(&p,file)==0);
  CHECK(!strcmp(p.trackNames[0],"Drums"));
  CHECK(!strcmp(p.trackNames[1],"Bass"));
  CHECK(!strcmp(p.trackNames[7],"Perc-2"));
  CHECK(rename(1,""));
  CHECK(!*p.trackNames[1]);
  CHECK(p.song[0][0]==16);
  CHECK(p.song[0][1]==16);
  CHECK(p.chains[16].rows[0].phrase==32);
  CHECK(!strcmp(p.chains[16].name,"Shared"));
}

#include "touch_song_rows.h"

namespace touch {
TEST_CASE_FIXTURE(HistoryFixture,"Song rows repeat and duplicate all tracks with one undo each") {
  auto& p=project();
  SUBCASE("Classic") { p.viewMode=ViewMode::classic; }
  SUBCASE("Pattern") { p.viewMode=ViewMode::simplified; }
  SongRowCopy clip;
  for (int t=0;t<PROJECT_MAX_TRACKS;++t) {
    p.song[0][t]=7; // all eight originally share a single reference
    p.song[1][t]=40+t;
    p.songHighlight[0][t]=t%2;
    p.songHighlight[1][t]=1-t%2;
  }
  p.chains[7].rows[0]={301,252};
  p.chains[7].rows[15]={402,1};
  p.patterns[7].length=3;
  p.patterns[7].bars[0]={301,252};
  p.patterns[7].bars[15]={402,1};
  std::strcpy(p.chains[7].name,"Drums");
  std::strcpy(p.patterns[7].name,"Break");
  p.phrases[301].rows[0].note=48;
  REQUIRE(editSongRow(p,0,RowAction::repeat,clip)==RowResult::changed);
  for (int t=0;t<8;++t) {
    CHECK(p.song[1][t]==7);
    CHECK(p.song[2][t]==40+t);
    CHECK(p.songHighlight[1][t]==t%2);
    CHECK(p.songHighlight[2][t]==1-t%2);
  }
  REQUIRE(editHistoryUndo());
  CHECK_FALSE(editHistoryCanUndo());
  REQUIRE(editHistoryRedo());
  REQUIRE(editSongRow(p,1,RowAction::duplicate,clip)==RowResult::changed);
  uint16_t ids[8];
  for (int t=0;t<8;++t) {
    int id=ids[t]=p.song[2][t];
    REQUIRE(id<PROJECT_MAX_CHAINS);
    CHECK(id!=7);
    for (int k=0;k<t;++k) CHECK(ids[k]!=id);
    CHECK(p.song[3][t]==40+t);
    CHECK(p.songHighlight[2][t]==t%2);
    if (p.viewMode==ViewMode::classic)
      CHECK(!std::memcmp(&p.chains[id],&p.chains[7],sizeof(Chain)));
    else CHECK(!std::memcmp(&p.patterns[id],&p.patterns[7],sizeof(Pattern)));
  }
  REQUIRE(editHistoryUndo());
  for (int t=0;t<8;++t) {
    CHECK(p.song[2][t]==40+t);
    CHECK(chainSlotIsPristine(&p,ids[t]));
    CHECK(patternIsEmpty(&p,ids[t]));
  }
  REQUIRE(editHistoryRedo());
  for (int t=0;t<8;++t) CHECK(p.song[2][t]==ids[t]);
  REQUIRE(writeBar(p,ids[0],0,false,302));
  CHECK(barValue(p,7,0)==301);
  CHECK(barValue(p,ids[1],0)==301);
  CHECK(p.phrases[301].rows[0].note==48);
}

TEST_CASE_FIXTURE(HistoryFixture,"Song rows copy snapshots and paste without replacing music") {
  auto& p=project();
  SongRowCopy clip;
  p.song[1][0]=16;
  p.chains[16].rows[0]={25,4};
  p.songHighlight[1][7]=1;
  p.song[5][7]=80;
  CHECK(editSongRow(p,1,RowAction::paste,clip)==RowResult::noCopy);
  REQUIRE(editSongRow(p,1,RowAction::copy,clip)==RowResult::copied);
  CHECK_FALSE(editHistoryCanUndo());
  p.chains[16].rows[0].phrase=26;
  REQUIRE(editSongRow(p,4,RowAction::paste,clip)==RowResult::changed);
  int dest=p.song[4][0];
  REQUIRE(dest<PROJECT_MAX_CHAINS);
  CHECK(dest!=16);
  CHECK(p.chains[dest].rows[0].phrase==25);
  CHECK(p.chains[dest].rows[0].transpose==4);
  CHECK(p.song[4][7]==EMPTY_VALUE_16);
  CHECK(p.songHighlight[4][7]==1);
  CHECK(p.song[5][7]==80);
  REQUIRE(editSongRow(p,5,RowAction::paste,clip)==RowResult::changed);
  CHECK(p.song[5][0]!=dest);
  CHECK(p.song[6][7]==80);
  REQUIRE(editHistoryUndo());
  CHECK(p.song[5][7]==80);
  REQUIRE(editHistoryUndo());
  CHECK(!rowOccupied(p,4));
  CHECK(p.song[5][7]==80);
  CHECK_FALSE(editHistoryCanUndo());
}

TEST_CASE_FIXTURE(HistoryFixture,"Song rows refuse partial duplicates and protect last row") {
  auto& p=project();
  SongRowCopy clip;
  constexpr int last=PROJECT_MAX_LENGTH-1;
  SUBCASE("Chain slots") { p.viewMode=ViewMode::classic; }
  SUBCASE("Pattern slots") { p.viewMode=ViewMode::simplified; }
  for (int t=0;t<8;++t) p.song[0][t]=t;
  for (int i=0;i<PROJECT_MAX_CHAINS-7;++i) {
    p.chains[i].rows[0].phrase=100;
    p.patterns[i].bars[0].phrase=100;
  }
  REQUIRE(editSongRow(p,0,RowAction::copy,clip)==RowResult::copied);
  REQUIRE(editSongRow(p,0,RowAction::insert,clip)==RowResult::changed);
  REQUIRE(editHistoryUndo());
  CHECK(editSongRow(p,0,RowAction::duplicate,clip)==RowResult::noSlots);
  CHECK(editSongRow(p,1,RowAction::paste,clip)==RowResult::noSlots);
  CHECK(editSongRow(p,last,RowAction::repeat,clip)==RowResult::full);
  CHECK(editSongRow(p,-1,RowAction::erase,clip)==RowResult::failed);
  for (int i=PROJECT_MAX_CHAINS-7;i<PROJECT_MAX_CHAINS;++i) {
    CHECK(chainSlotIsPristine(&p,i));
    CHECK(patternIsEmpty(&p,i));
  }
  CHECK(editHistoryCanRedo());
  CHECK(!rowOccupied(p,1));
  p.songHighlight[last][7]=1;
  for (auto op:{RowAction::insert,RowAction::repeat,RowAction::duplicate,RowAction::paste})
    CHECK(editSongRow(p,0,op,clip)==RowResult::full);
  CHECK(p.songHighlight[last][7]==1);
  CHECK_FALSE(editHistoryCanUndo());
  p.song[last][7]=6;
  REQUIRE(editSongRow(p,0,RowAction::erase,clip)==RowResult::changed);
  CHECK(!rowOccupied(p,last));
  CHECK(p.song[last-1][7]==6);
  CHECK(p.songHighlight[last-1][7]==1);
  REQUIRE(editHistoryUndo());
  CHECK(p.song[last][7]==6);
  CHECK(p.songHighlight[last][7]==1);
  for (int t=0;t<8;++t) CHECK(p.song[0][t]==t);
}
}

namespace touch::trackFXTest {
static const char* trackLabel(int t) { return t<chipnomadState->project.tracksCount?"T":""; }
#include "touch_track_fx.inc"

TEST_CASE("Track FX selects the requested track, protects occupied slots and groups a drag") {
  HistoryFixture state;
  auto& p=state.project();
  p.tracksCount=8;
  TrackFXEditor ui;
  ui.open(4,1);
  CHECK(ui.track==4);
  CHECK(trackFXOpen);
  ui.tap(3,3);
  auto& pair=p.trackInserts[7];
  CHECK(ui.focus(3,3));
  CHECK(ui.slider(6)==-1);
  ui.tap(6,0);
  REQUIRE(pair[0].module==insertSaturation);
  CHECK(adaptiveSaturation(pair[0]));
  const int initial=pair[0].values[0];
  for (int i=0;i<256;++i) REQUIRE(ui.adjust(6,i,256,i==255));
  CHECK(pair[0].values[0]==255);
  CHECK(ui.slider(6)==255);
  CHECK(ui.adjust(9,18,360,true));
  CHECK(pair[0].values[3]==0);
  CHECK(ui.adjust(9,341,360,true));
  CHECK(pair[0].values[3]==255);
  ui.tap(14,0);
  ui.tap(14,0);
  CHECK(std::strstr(ui.text(6,0),"24.0 dB")!=nullptr);
  ui.tap(14,0);
  CHECK(pair[0].values[0]==initial);
  ui.tap(14,1);
  CHECK(pair[0].values[0]==255);
  ui.tap(4,1);
  ui.tap(7,0);
  REQUIRE(pair[1].module==insertBitcrusher);
  for (int i=0;i<=12;++i) {
    REQUIRE(ui.adjust(6,i,13,true));
    CHECK(pair[1].values[0]==i);
  }
  CHECK(std::strstr(ui.text(6,0),"16 bit")!=nullptr);
  ui.adjust(7,255,256,true);
  CHECK(std::strstr(ui.text(7,0),"32x")!=nullptr);
  ui.tap(13,0);
  CHECK(pair[1].bypass==1);
  CHECK(pair[0].bypass==0);
  ui.tap(13,1);
  ui.tap(4,0);
  ui.tap(13,1);
  CHECK(pair[0].module==insertSaturation);
  ui.tap(13,1);
  CHECK(pair[0].module==insertOff);
  ui.tap(14,0);
  CHECK(pair[0].module==insertSaturation);
  CHECK(adaptiveSaturation(pair[0]));
  CHECK(pair[0].values[0]==255);
  for (int i=0;i<7;++i) for (auto& f:p.trackInserts[i]) CHECK(f.module==insertOff);
  insertSelect(&p.trackInserts[0][0],insertTape);
  ui.tap(2,0);
  CHECK_FALSE(ui.adjust(6,0,320,true));
  ui.tap(7,0);
  ui.tap(13,1); ui.tap(13,1);
  CHECK(p.trackInserts[0][0].module==insertTape);
  ui.tap(14,2);
  CHECK_FALSE(trackFXOpen);
}
}

namespace touch::arrangeTest {
TEST_CASE_FIXTURE(HistoryFixture,"7h Rest suggests the playable length, inserts once and undoes all objects") {
  auto& p=project();
  tab=dialog=published=songTop=chainTop=bank=song=track=bar=0;
  tools=Dock::closed;
  p.song[0][0]=42;
  p.song[1][1]=43;
  for (int i=0;i<4;i++) p.chains[42].rows[i].phrase=100;
  p.chains[42].rows[5].phrase=101; // material beyond the first gap
  p.chains[43].rows[0].phrase=101;
  p.phrases[101].rows[0].note=48;
  REQUIRE(openArrangement(Page::song,3,2));
  CHECK(!strcmp(arrangementText(2,2),"Rest 4 bars"));
  arrangementTap(2,2);
  CHECK_FALSE(arrangement.active);
  CHECK(published==1);
  int ref=p.song[0][1];
  REQUIRE(ref<PROJECT_MAX_CHAINS);
  CHECK(Arrangement::restLength(p,ref)==4);
  int first=barValue(p,ref,0),blank=barValue(p,ref,1);
  REQUIRE(first<PROJECT_MAX_PHRASES);
  REQUIRE(blank<PROJECT_MAX_PHRASES);
  CHECK(first!=blank);
  CHECK(p.phrases[first].rows[0].note==NOTE_OFF);
  CHECK(phraseIsEmpty(&p,blank));
  CHECK(barValue(p,ref,3)==blank);
  CHECK(barValue(p,ref,4)==EMPTY_VALUE_16);
  CHECK(p.song[1][1]==43);
  CHECK(p.phrases[101].rows[0].note==48);
  REQUIRE(editHistoryUndo());
  CHECK_FALSE(editHistoryCanUndo());
  CHECK(p.song[0][1]==EMPTY_VALUE_16);
  CHECK(chainSlotIsPristine(&p,ref));
  CHECK(phraseIsEmpty(&p,first));
  REQUIRE(editHistoryRedo());
  CHECK(p.song[0][1]==ref);
  CHECK(Arrangement::restLength(p,ref)==4);
  p.phrases[blank].rows[7].note=55;
  CHECK(Arrangement::restLength(p,ref)==0);
  REQUIRE(openArrangement(Page::song,3,2));
  CHECK(!arrangement.canRest());
  CHECK(std::strstr(arrangementText(2,2),"Clear"));
  CHECK_FALSE(arrangement.placeRest(p,2));
  closeArrangement();
}

TEST_CASE_FIXTURE(HistoryFixture,"7h Rest only offers a length on agreement and lets the user override or cancel") {
  auto& p=project();
  published=songTop=chainTop=bank=song=track=bar=0;
  tools=Dock::closed;
  REQUIRE(openArrangement(Page::song,3,2));
  CHECK(!strcmp(arrangementText(2,2),"Rest..."));
  arrangementTap(2,2);
  CHECK(arrangement.choosingRest);
  Surface panel{360,800,Page::arrange,Dock::rest};
  for (int i=0;i<16;++i) {
    int r=3+i/2,c=i%2;
    CHECK(panel.columnsAt(r)==2);
    auto b=panel.bounds(r,c);
    int id=panel.hit((b.left+b.right)/2,(b.top+b.bottom)/2);
    CHECK(id==100+r*8+c);
    CHECK_FALSE(scrollGrid(Page::arrange,Dock::rest,id));
    CHECK(restChoice(r,c)==i+1);
    CHECK(std::atoi(arrangementText(r,c))==i+1);
    CHECK(arrangement.idAt(r)==-1);
  }
  arrangementTap(14,0);
  CHECK_FALSE(arrangement.active);
  CHECK_FALSE(editHistoryCanUndo());
  p.song[0][0]=1;
  p.song[0][2]=2;
  p.chains[1].rows[0].phrase=0;
  p.chains[2].rows[0].phrase=0;
  REQUIRE(openArrangement(Page::song,3,2));
  CHECK(!strcmp(arrangementText(2,2),"Rest 1 bar"));
  chooseRest(0);
  REQUIRE(arrangement.choosingRest);
  arrangementTap(14,0);
  CHECK(published==0);
  p.chains[2].rows[1].phrase=0;
  REQUIRE(openArrangement(Page::song,3,2));
  CHECK(!strcmp(arrangementText(2,2),"Rest..."));
  arrangementTap(2,2);
  CHECK(arrangement.choosingRest);
  arrangementTap(10,1);
  CHECK(Arrangement::restLength(p,p.song[0][1])==16);
  CHECK(published==1);
}

TEST_CASE_FIXTURE(HistoryFixture,"7h Rest handles both views and rejects stale or unavailable destinations") {
  auto& p=project();
  SUBCASE("classic") { p.viewMode=ViewMode::classic; }
  SUBCASE("simplified") { p.viewMode=ViewMode::simplified; }
  Arrangement a;
  REQUIRE(a.open(p,false,0,1,0));
  CHECK_FALSE(a.placeRest(p,0));
  CHECK_FALSE(a.placeRest(p,17));
  p.song[0][1]=20;
  CHECK_FALSE(a.placeRest(p,3));
  p.song[0][1]=EMPTY_VALUE_16;
  for (int i=1;i<PROJECT_MAX_PHRASES;++i) p.phrases[i].rows[0].note=48;
  CHECK_FALSE(a.placeRest(p,2));
  CHECK_FALSE(editHistoryCanUndo());
  CHECK(p.song[0][1]==EMPTY_VALUE_16);
  REQUIRE(a.placeRest(p,1));
  CHECK(Arrangement::restLength(p,p.song[0][1])==1);
  CHECK_FALSE(a.placeRest(p,1));
  REQUIRE(editHistoryUndo());
  CHECK(p.song[0][1]==EMPTY_VALUE_16);
  CHECK_FALSE(a.placeRest(p,1));
  REQUIRE(editHistoryRedo());
  CHECK(Arrangement::restLength(p,p.song[0][1])==1);
  REQUIRE(a.open(p,true,0,1,0));
  CHECK_FALSE(a.canRest());
  CHECK_FALSE(a.placeRest(p,1));
}
}

#include "touch_length.h"
TEST_CASE_FIXTURE(HistoryFixture,"Phrase length Make unique and resizing undo together") {
  auto& p=project();
  p.song[0][0]=p.song[1][0]=1;
  p.chains[1].rows[0].phrase=2;
  p.phrases[2].rows[0].note=48;
  int ref,id;
  {
    EditHistoryScope resize("Phrase length");
    REQUIRE(touch::makeUnique(p,0,0,0)==touch::UniqueResult::changed);
    ref=p.song[0][0];
    id=p.chains[ref].rows[0].phrase;
    REQUIRE(id!=2);
    REQUIRE(editHistoryCapture(EditObject::phrase,id));
    touch::LengthEdit edit{16,128};
    edit.repeat=true;
    REQUIRE(edit.apply(p.phrases[id]));
  }
  CHECK(p.phrases[2].steps()==16);
  CHECK(p.phrases[id].rows[112].note==48);
  REQUIRE(editHistoryUndo());
  CHECK(p.song[0][0]==1);
  CHECK(p.phrases[id].steps()==16);
  CHECK(p.phrases[id].rows[112].note==EMPTY_VALUE_8);
  REQUIRE(editHistoryRedo());
  CHECK(p.song[0][0]==ref);
  CHECK(p.phrases[id].steps()==128);
  CHECK(p.phrases[id].rows[112].note==48);
  CHECK(p.song[1][0]==1);
}

TEST_CASE_FIXTURE(HistoryFixture,"Phrase length exact Rest with mixed and irregular chains") {
  auto& p=project();
  p.tracksCount=3;
  p.song[0][0]=0;
  p.chains[0].rows[0].phrase=1;
  p.phrases[1].length=64;
  p.song[0][1]=1;
  for (int i=0;i<4;i++) p.chains[1].rows[i].phrase=2;
  touch::Arrangement picker;
  REQUIRE(picker.open(p,false,0,2,0));
  CHECK(picker.suggestedRest==4);
  p.phrases[1].length=15;
  REQUIRE(picker.open(p,false,0,2,0));
  CHECK(picker.suggestedSteps==0);
  p.song[0][1]=EMPTY_VALUE_16;
  REQUIRE(picker.open(p,false,0,2,0));
  CHECK(picker.suggestedSteps==15);
  REQUIRE(picker.placeRestSteps(p,picker.suggestedSteps));
  CHECK(touch::Arrangement::restDuration(p,p.song[0][2])==15);
  REQUIRE(editHistoryUndo());
  CHECK(p.song[0][2]==EMPTY_VALUE_16);
  REQUIRE(editHistoryRedo());
  CHECK(touch::Arrangement::restDuration(p,p.song[0][2])==15);
}

TEST_CASE_FIXTURE(HistoryFixture,"Age Reset undo restores a live capture as frozen and redo clears it again") {
  engine(2,InstrumentType::Sample);
  auto& i=project().instruments[2];
  auto& s=i.chip.sample;
  s.age={75,1,0};
  SampleAgeFreeze capture{};
  capture.layout=SampleAgeFreeze::identify(s);
  capture.hit[3][0]=SampleAgeFreeze::pack(100,.65f);
  capture.last[3]=1;
  CHECK_FALSE(touch::applyAgeHold(i,2,true,{}));
  REQUIRE(touch::applyAgeHold(i,2,true,capture));
  CHECK(i.ageFreeze.reset==1);
  CHECK_FALSE(i.ageFreeze.active(s));
  REQUIRE(editHistoryUndo());
  CHECK(i.ageFreeze.active(s));
  CHECK(i.ageFreeze.hit[3][0]==capture.hit[3][0]);
  REQUIRE(editHistoryRedo());
  CHECK_FALSE(i.ageFreeze.active(s));
  CHECK(i.ageFreeze.reset==1);
  CHECK(s.age.amount==75);
  capture.reset=1;
  REQUIRE(touch::applyAgeHold(i,2,false,capture));
  CHECK(i.ageFreeze.active(s));
  REQUIRE(touch::applyAgeHold(i,2,false,{}));
  CHECK_FALSE(i.ageFreeze.active(s));
  REQUIRE(editHistoryUndo());
  CHECK(i.ageFreeze.active(s));
}

#include "touch_evolve_save.h"
TEST_CASE_FIXTURE(HistoryFixture,"Existing or Mutation freezes an independent copy in a shared chain and Undo restores the link") {
  auto& p=project();
  p.viewMode=ViewMode::classic;
  p.song[8][1]=p.song[4][0]=7;
  p.chains[7].rows[0].phrase=42;
  engine(0,InstrumentType::Sample);
  auto& sample=p.instruments[0].chip.sample;
  sample.frameCount=800;
  sample.sampleRate=8000;
  sample.data=static_cast<int16_t*>(calloc(sample.frameCount,sizeof(int16_t)));
  auto& ph=p.phrases[42];
  phraseClear(&ph);
  auto& e=ph.evolve;
  for (int i=0;i<4;i++) {
    auto& r=ph.rows[4*i];
    r.note=48+i%3; r.instrument=0; r.volume=100;
    e.select(4*i,true);
  }
  e.seed=1; e.frozen=1; e.frozenTick=96; e.activity=50;
  e.fill={StepMask(65535),4,1,25,25,1};
  int expected=49;
  SUBCASE("Mutation") {
    e.duration=2; e.recovery=0; e.frozenTick=576;
    e.fill.mutation=1; e.fill.every=2; e.fill.returnPercent=50;
    expected=50;
  }
  SUBCASE("Existing") {}
  SUBCASE("Scale Fill") {
    e.seed=2;e.fill.existing=0;e.fill.scaleRange=5;
    sample.rootMidi=45;
    e.ownKey=1;e.pitchKey={9,EvolveKey::Minor,0};
    expected=48;
  }
  const auto original=ph;
  REQUIRE(touch::saveEvolvedPhrase(p,8,1,0,42,e)==touch::UniqueResult::changed);
  const int ref=p.song[8][1],id=touch::barValue(p,ref,0);
  REQUIRE(ref!=7);
  REQUIRE(id>=0);
  REQUIRE(id<PROJECT_MAX_PHRASES);
  REQUIRE(id!=42);
  CHECK(p.song[4][0]==7);
  auto& copy=p.phrases[id];
  CHECK_FALSE(copy.evolve.enabled());
  CHECK(copy.rows[2].note==expected);
  CHECK(copy.rows[2].dynamics.pitchCents==(e.fill.scaleRange ? 200:0));
  CHECK(copy.rows[2].volume==25);
  CHECK(!std::memcmp(&ph,&original,sizeof(ph)));
  REQUIRE(editHistoryUndo());
  CHECK(!editHistoryCanUndo());
  CHECK(p.song[8][1]==7);
  CHECK(phraseIsEmpty(&p,id));
  CHECK(!std::memcmp(&ph,&original,sizeof(ph)));
  REQUIRE(editHistoryRedo());
  CHECK(p.song[8][1]==ref);
  CHECK(copy.rows[2].note==expected);
  CHECK(copy.rows[2].volume==25);
  CHECK(!std::memcmp(&ph,&original,sizeof(ph)));
}

TEST_CASE_FIXTURE(HistoryFixture,"Evolve Save as Phrase detaches one occurrence with a single Undo and Redo") {
  auto& p=project();
  p.viewMode=ViewMode::classic;
  bool shared=true;
  SUBCASE("shared pattern") { p.viewMode=ViewMode::simplified; }
  SUBCASE("shared chain") {}
  SUBCASE("exclusive chain, source remains in list") { shared=false; }
  SUBCASE("no free parent") { for (auto& ch:p.chains) ch.rows[4].phrase=100; }
  SUBCASE("no free phrase") { for (auto& ph:p.phrases) ph.rows[0].note=34; }
  const bool simple=p.viewMode==ViewMode::simplified;
  p.song[8][1]=7;
  if (shared) p.song[4][0]=7;
  if (simple) {
    p.patterns[7].length=2;
    p.patterns[7].bars[0].phrase=41;
    p.patterns[7].bars[1]={42,249};
    p.patterns[7].bars[12]={1000,3};
  } else {
    p.chains[7].rows[0].phrase=41;
    p.chains[7].rows[1]={42,249};
    p.chains[7].rows[12]={1000,3};
  }
  engine(0,InstrumentType::Sample);
  auto& sample=p.instruments[0].chip.sample;
  sample.frameCount=800;
  sample.sampleRate=8000;
  sample.data=static_cast<int16_t*>(calloc(sample.frameCount,sizeof(int16_t)));
  auto& ph=p.phrases[42];
  ph.length=32;
  ph.rows[17].note=48; ph.rows[17].instrument=0; ph.rows[17].volume=100;
  const auto original=ph;
  EvolveSettings draft{};
  draft.select(17,true); draft.frozen=1; draft.frozenTick=96; draft.velocity=75; draft.startMs=17; draft.pitchCents=437;
  CHECK(touch::saveEvolvedPhrase(p,8,1,1,41,draft)==touch::UniqueResult::unchanged);
  const auto result=touch::saveEvolvedPhrase(p,8,1,1,42,draft);
  CHECK(std::memcmp(&original,&ph,sizeof(ph))==0);
  if (p.chains[0].rows[4].phrase==100 || p.phrases[100].rows[0].note==34) {
    CHECK(result==(p.chains[0].rows[4].phrase==100 ? touch::UniqueResult::noChain:touch::UniqueResult::noPhrase));
    CHECK(p.song[8][1]==7);
    CHECK(touch::barValue(p,7,1)==42);
    CHECK_FALSE(editHistoryCanUndo());
    return;
  }
  REQUIRE(result==touch::UniqueResult::changed);
  const int ref=p.song[8][1];
  CHECK((ref!=7)==shared);
  if (shared) {
    CHECK(p.song[4][0]==7);
    CHECK(touch::barValue(p,7,1)==42);
  }
  CHECK(touch::barValue(p,ref,1,true)==-7);
  CHECK(touch::barValue(p,ref,0)==41);
  CHECK(touch::barValue(p,ref,12)==1000);
  const int id=touch::barValue(p,ref,1);
  REQUIRE(id<PROJECT_MAX_PHRASES);
  CHECK(id!=42);
  auto& copy=p.phrases[id];
  REQUIRE(copy.steps()==32);
  CHECK(copy.rows[17].volume==10);
  CHECK(copy.rows[17].dynamics.startMicros==17000);
  CHECK(copy.rows[17].dynamics.pitchCents==437);
  CHECK_FALSE(copy.evolve.enabled());
  touch::Arrangement list;
  REQUIRE(list.open(p,true,8,1,1));
  bool found=false;
  for (int i=0;i<list.count;i++) if (list.items[i].id==42) found=true;
  CHECK(found);
  REQUIRE(editHistoryUndo());
  CHECK_FALSE(editHistoryCanUndo());
  CHECK(p.song[8][1]==7);
  CHECK(touch::barValue(p,7,1)==42);
  CHECK(phraseIsEmpty(&p,id));
  REQUIRE(editHistoryRedo());
  CHECK(p.song[8][1]==ref);
  CHECK(touch::barValue(p,ref,1)==id);
  CHECK(copy.rows[17].volume==10);
  CHECK(copy.rows[17].dynamics.startMicros==17000);
  CHECK(copy.rows[17].dynamics.pitchCents==437);
  CHECK(std::memcmp(&original,&ph,sizeof(ph))==0);
}

TEST_CASE_FIXTURE(HistoryFixture,"Evolve Sample Start undo retains 64 edits and an independent reset") {
  auto& ph=project().phrases[0];
  ph.length=128;
  ph.rows[127].note=48;
  ph.rows[127].dynamics.startMicros=17777;
  for (int i=1;i<=64;++i) {
    EditHistoryScope edit("Apply Sample Start");
    REQUIRE(editHistoryCapture(EditObject::phrase,0));
    ph.evolve.select(127,true);
    ph.evolve.startMs=uint8_t(i%50+1);
  }
  CHECK(editHistoryBytes()<=256*1024);
  for (int i=64;i>0;--i) {
    CHECK(ph.evolve.startMs==i%50+1);
    REQUIRE(editHistoryUndo());
  }
  CHECK_FALSE(ph.evolve.enabled());
  CHECK_FALSE(ph.evolve.any());
  CHECK_FALSE(editHistoryCanUndo());
  REQUIRE(editHistoryRedo());
  {
    EditHistoryScope edit("Reset start");
    REQUIRE(editHistoryCapture(EditObject::phrase,0));
    ph.rows[127].dynamics.startMicros=0;
  }
  REQUIRE(editHistoryUndo());
  CHECK(ph.rows[127].dynamics.startMicros==17777);
  CHECK(ph.evolve.startMs==2);
  REQUIRE(editHistoryRedo());
  CHECK_FALSE(ph.rows[127].dynamics.startMicros);
}

namespace touch::trackFXTest {
TEST_CASE("Interaction touch draft uses both slider ranges, preserves inserts and groups Apply") {
  HistoryFixture state;
  auto& p=state.project();
  p.tracksCount=8;
  auto& g=p.grooveSettings;
  g.links[1]={3,80};
  auto& pair=p.trackInserts[1];
  insertSelect(&pair[0],insertTape);
  insertSelect(&pair[1],insertSaturation);
  TrackFXEditor ui;
  ui.open(0,1);
  REQUIRE(!strcmp(ui.text(12,0),"Interaction"));
  ui.tap(12,0);
  REQUIRE(interactionOpen);
  CHECK(ui.focus(5,0));
  ui.tap(3,1); // self
  CHECK(ui.focus(5,0));
  ui.tap(4,3);
  REQUIRE(ui.focus(4,3));
  CHECK(ui.focus(6,0));
  CHECK(std::strstr(ui.text(7,0),"60%")!=nullptr);
  CHECK_FALSE(ui.adjust(6,319,320,true));
  ui.tap(6,1);
  CHECK(ui.focus(6,1));
  CHECK(std::strstr(ui.text(7,0),"Thinning")!=nullptr);
  ui.interaction.decision=InteractionLink::rest;
  CHECK(std::strstr(ui.text(10,0),"Rest")!=nullptr);
  ui.interaction.decision=InteractionLink::needTwo;
  CHECK(std::strstr(ui.text(11,0),"Need 2 hits")!=nullptr);
  CHECK(std::strstr(ui.text(8,0),"2 beats")!=nullptr);
  ui.tap(12,0);
  CHECK(ui.focus(12,0));
  CHECK(ui.adjust(7,0,320,false));
  CHECK_FALSE(ui.focus(12,0));
  CHECK(ui.slider(7)==0);
  CHECK(ui.adjust(7,319,320,true));
  CHECK(ui.slider(7)==255);
  for (int i=0;i<5;i++) {
    REQUIRE(ui.adjust(8,16+72*i,320,true));
    CHECK(ui.interaction.draft.recovery==i);
  }
  CHECK_FALSE(g.interaction[1].source);
  ui.tap(14,0);
  CHECK_FALSE(interactionOpen);
  CHECK_FALSE(editHistoryCanUndo());
  ui.tap(12,0);ui.tap(3,0);
  ui.adjust(7,319,320,true);
  ui.tap(14,1);
  REQUIRE(!interactionOpen);
  CHECK(g.interaction[1].source==1);
  CHECK(g.interaction[1].amount==100);
  CHECK(std::strstr(ui.text(12,0),"T1 > T2")!=nullptr);
  ui.tap(14,0);
  CHECK_FALSE(g.interaction[1].source);
  ui.tap(14,1);
  CHECK(g.interaction[1].source==1);
  REQUIRE(!g.interaction[1].activity);
  ui.tap(12,0);ui.tap(6,1);ui.tap(14,1);
  CHECK(g.interaction[1].activity==1);
  ui.tap(14,0);
  CHECK_FALSE(g.interaction[1].activity);
  ui.tap(14,1);
  CHECK(g.interaction[1].activity==1);
  ui.tap(12,0);
  CHECK(ui.focus(6,1));
  ui.tap(6,0);ui.tap(14,0);
  CHECK(g.interaction[1].activity==1);
  ui.tap(2,0);ui.tap(12,0);
  CHECK(std::strstr(ui.text(7,0),"drives")!=nullptr);
  ui.tap(3,2);
  CHECK(ui.focus(5,0));
  ui.interaction.cancel();
  ui.tap(2,1);ui.tap(12,0);ui.tap(5,0);ui.tap(14,1);
  CHECK_FALSE(g.interaction[1].source);
  CHECK(g.links[1].source==3);
  CHECK(pair[0].module==insertTape);
  CHECK(pair[1].module==insertSaturation);
  ui.tap(14,2);
  CHECK_FALSE(trackFXOpen);
}
}

TEST_CASE_FIXTURE(HistoryFixture,"Memory Undo and Redo preserve the frozen load of step 128") {
  auto& ph=project().phrases[0];
  ph.length=128;
  ph.rows[127].note=48;
  auto& e=ph.evolve;
  {
    EditHistoryScope edit("Freeze Memory");
    REQUIRE(editHistoryCapture(EditObject::phrase,0));
    e.select(127,true);
    e.memory=60;e.healing=2;e.frozen=1;e.heldLoad[127]=120;
  }
  REQUIRE(editHistoryUndo());
  CHECK_FALSE(e.enabled());
  CHECK(e.heldLoad[127]==0);
  REQUIRE(editHistoryRedo());
  CHECK(e.memory==60);
  CHECK(e.frozen);
  CHECK(e.heldLoad[127]==120);
  CHECK(e.selected(127));
}

TEST_CASE_FIXTURE(HistoryFixture,"Suggest rhythm ordinary steps undo and redo together past step 16") {
  auto& p=project(); auto& ph=p.phrases[0];
  phraseClear(&ph);ph.length=128;engine(0,InstrumentType::AY1);
  auto before=ph;
  touch::RhythmSuggestions plan;
  auto targets=StepMask::single(64);targets|=StepMask::single(127);
  plan.begin(p,ph,targets,0);plan.amount=2;plan.rebuild();
  REQUIRE(plan.soundCount==1);
  {
    EditHistoryScope edit("Phrase selection");
    REQUIRE(editHistoryCapture(EditObject::phrase,0));
    REQUIRE(plan.apply(ph.rows,ph.steps()));
  }
  CHECK(ph.rows[64].instrument==0);CHECK(ph.rows[127].instrument==0);
  REQUIRE(editHistoryUndo());
  CHECK(!std::memcmp(before.rows,ph.rows,sizeof(ph.rows)));
  CHECK_FALSE(editHistoryCanUndo());
  REQUIRE(editHistoryRedo());
  CHECK(ph.rows[64].instrument==0);CHECK(ph.rows[127].instrument==0);
}

TEST_CASE_FIXTURE(HistoryFixture,"Reference rhythm undoes and redoes a complete linked choice without editing its source") {
  auto& p=project();
  p.viewMode=ViewMode::classic;p.tracksCount=2;engine(0,InstrumentType::AY1);
  for(auto& row:p.song) for(auto& id:row) id=EMPTY_VALUE_16;
  for (int t=0;t<2;t++) {
    p.song[0][t]=t;
    chainClear(&p.chains[t]);p.chains[t].rows[0].phrase=t;
    phraseClear(&p.phrases[t]);p.phrases[t].length=128;
  }
  auto& ph=p.phrases[0];
  for(int i:{64,127}) touch::writeNote(p.phrases[1].rows[i],48,0);
  auto before=ph;auto source=p.phrases[1];
  touch::RhythmSuggestions s;
  auto mask=StepMask::single(64);mask|=StepMask::single(127);
  s.begin(p,ph,mask,0);
  touch::RhythmReference ref;
  ref.scan(p,0,0,0,0,1,true);s.setReference(ref);
  REQUIRE(s.style==touch::RhythmSuggestions::With);
  {
    EditHistoryScope edit("Phrase selection");
    REQUIRE(editHistoryCapture(EditObject::phrase,0));
    REQUIRE(s.apply(ph.rows,128));
  }
  REQUIRE(editHistoryUndo());
  CHECK(!std::memcmp(ph.rows,before.rows,sizeof(before.rows)));
  CHECK_FALSE(editHistoryCanUndo());
  REQUIRE(editHistoryRedo());
  for(int i:{64,127}) CHECK(ph.rows[i].instrument==0);
  CHECK(!std::memcmp(p.phrases[1].rows,source.rows,sizeof(source.rows)));
}

TEST_CASE_FIXTURE(HistoryFixture,"Pattern all additions undo and redo together while preserving earlier notes") {
  auto& ph=project().phrases[0];
  phraseClear(&ph);engine(0,InstrumentType::AY1);
  touch::writeNote(ph.rows[0],48,0);
  auto before=ph;
  touch::RhythmSuggestions s;
  s.begin(project(),ph,0xffff,0,0,true);s.style=s.Cinquillo;
  s.toggleRest(6);
  {
    EditHistoryScope edit("Phrase selection");
    REQUIRE(editHistoryCapture(EditObject::phrase,0));
    REQUIRE(s.apply(ph.rows,16));
  }
  auto after=ph;
  CHECK(s.addedCount()==3);
  REQUIRE(editHistoryUndo());
  CHECK(!std::memcmp(before.rows,ph.rows,sizeof(ph.rows)));
  CHECK_FALSE(editHistoryCanUndo());
  REQUIRE(editHistoryRedo());
  CHECK(!std::memcmp(after.rows,ph.rows,sizeof(ph.rows)));
  CHECK(evolveFill::blank(ph.rows[6]));
}

TEST_CASE_FIXTURE(HistoryFixture,"Pattern Accent undoes both dynamics and placement in one edit") {
  auto& ph=project().phrases[0];
  phraseClear(&ph);engine(0,InstrumentType::AY1);
  touch::writeNote(ph.rows[0],48,0);ph.rows[0].volume=73;
  const auto original=ph;
  touch::RhythmSuggestions plan;
  plan.begin(project(),ph,0xffff,0,0,true);
  plan.style=plan.Euclidean;plan.hits=8;plan.accent.mode=touch::PatternAccent::Beat;
  plan.toggleRest(6);
  {
    EditHistoryScope edit("Phrase selection");
    REQUIRE(editHistoryCapture(EditObject::phrase,0));
    REQUIRE(plan.apply(ph.rows,16));
  }
  CHECK(ph.rows[2].volume==37);CHECK(ph.rows[4].volume==73);
  CHECK(evolveFill::blank(ph.rows[6]));
  const auto result=ph;
  REQUIRE(editHistoryUndo());CHECK_FALSE(editHistoryCanUndo());
  CHECK(!std::memcmp(original.rows,ph.rows,sizeof(ph.rows)));
  REQUIRE(editHistoryRedo());
  CHECK(!std::memcmp(result.rows,ph.rows,sizeof(ph.rows)));
}

TEST_CASE_FIXTURE(HistoryFixture,"Pattern Groove undoes and redoes accents, new notes and timing together") {
  using namespace touch;
  auto& p=project();auto& ph=p.phrases[0];
  phraseClear(&ph);engine(0,InstrumentType::Sample);
  auto& a=p.instruments[0].chip.sample;
  a.frameCount=32;a.sampleRate=48000;a.channels=1;
  a.data=static_cast<int16_t*>(calloc(32,sizeof(int16_t)));
  writeNote(ph.rows[0],48,0);ph.rows[0].timing=-1;
  auto original=ph;
  RhythmSuggestions s;s.begin(p,ph,0xffff,0,0,true);s.style=s.Euclidean;s.hits=8;
  s.accent.mode=PatternAccent::Beat;
  SUBCASE("fine offset") { s.groove.mode=PatternGroove::Late; }
  SUBCASE("swing ratio") { s.groove.mode=PatternGroove::Swing8; }
  SUBCASE("human and swing") { s.groove.mode=PatternGroove::Swing8;s.human.open(true); }
  s.groove.softOnly=true;s.groove.scan(p,ph,0);
  s.groove.status=s.clockStatus(p,nullptr);s.toggleRest(6);
  {
    EditHistoryScope edit("Phrase selection");
    REQUIRE(editHistoryCapture(EditObject::phrase,0));
    REQUIRE(s.apply(ph.rows,16));
  }
  const auto after=ph;
  CHECK(ph.rows[0].timing==-1);CHECK(ph.rows[2].volume==(s.humanActive() ? 48:50));
  CHECK(ph.rows[2].dynamics.micros==(s.humanActive() ? -1062:s.groove.swing() ? 0:10000));
  CHECK(ph.rows[2].swing==(s.groove.swing() ? 159:0));CHECK(evolveFill::blank(ph.rows[6]));
  REQUIRE(editHistoryUndo());CHECK_FALSE(editHistoryCanUndo());
  CHECK(!std::memcmp(original.rows,ph.rows,sizeof(ph.rows)));
  REQUIRE(editHistoryRedo());CHECK(!std::memcmp(after.rows,ph.rows,sizeof(ph.rows)));
}
