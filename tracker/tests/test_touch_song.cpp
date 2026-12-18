#include "doctest.h"
#include "touch_song.h"
#include <memory>

TEST_CASE("Touch creates independent phrases and reopens without rewriting notes") {
  for (auto mode : {ViewMode::classic,ViewMode::simplified}) {
    auto p = std::make_unique<Project>();
    projectInit(p.get());
    projectInitAY(p.get());
    p->viewMode = mode;
    auto first = touch::openCell(p.get(),12,0);
    REQUIRE(first.created);
    auto slot = p->song[12][0];
    auto phrase = mode == ViewMode::classic ? p->chains[slot].rows[0].phrase :
      p->patterns[slot].bars[0].phrase;
    REQUIRE(phrase < PROJECT_MAX_PHRASES);
    p->phrases[phrase].rows[2].note = 48;
    CHECK_FALSE(touch::openCell(p.get(),12,0).created);
    CHECK(touch::openCell(p.get(),13,0).created);
    CHECK(p->song[13][0] != slot);
    CHECK(p->phrases[phrase].rows[2].note == 48);
    CHECK(touch::openCell(p.get(),PROJECT_MAX_LENGTH,0).bar == -1);
  }
}

TEST_CASE("Touch respects shared chains, sparse arrangements and exhausted slots") {
  auto p = std::make_unique<Project>();
  projectInit(p.get());
  projectInitAY(p.get());
  p->song[7][0] = p->song[8][0] = 9;
  p->chains[9].rows[3].phrase = 23;
  CHECK(touch::openCell(p.get(),7,0).bar == 3);
  CHECK(p->chains[9].rows[0].phrase == EMPTY_VALUE_16);
  for (auto& f : p->phrases) f.rows[0].note = 60;
  CHECK(touch::openCell(p.get(),11,0).bar == -1);
  CHECK(p->song[11][0] == EMPTY_VALUE_16);
}

TEST_CASE("Explicit chain rows link existing phrases without changing their music") {
  auto p=std::make_unique<Project>();
  projectInit(p.get());
  projectInitAY(p.get());
  for (auto mode:{ViewMode::classic,ViewMode::simplified}) {
    p->viewMode=mode;
    p->patterns[7].length=16;
    p->phrases[1010].rows[3].note=55;
    CHECK(touch::writeBar(*p,7,0,false,12));
    CHECK(touch::writeBar(*p,7,15,false,1010));
    CHECK(touch::writeBar(*p,7,15,true,-12));
    CHECK(touch::barValue(*p,7,15)==1010);
    CHECK(touch::barValue(*p,7,15,true)==-12);
    CHECK_FALSE(touch::writeBar(*p,7,15,false,PROJECT_MAX_PHRASES));
    CHECK_FALSE(touch::writeBar(*p,7,15,true,128));
    CHECK_FALSE(touch::writeBar(*p,7,16,false,10));
    CHECK_FALSE(touch::writeBar(*p,EMPTY_VALUE_16,0,false,0));
    CHECK(touch::writeBar(*p,7,15,false,EMPTY_VALUE_16));
    CHECK(touch::barValue(*p,7,0)==12);
    CHECK(touch::barValue(*p,7,15)==EMPTY_VALUE_16);
    CHECK(p->phrases[1010].rows[3].note==55);
  }
}

TEST_CASE("AMBR allocates eight independent empty tracks before any notes are written") {
  auto p=std::make_unique<Project>();
  projectInitAY(p.get());
  REQUIRE(p->tracksCount==8);
  for (int t=0;t<8;++t) {
    REQUIRE(touch::openCell(p.get(),0,t).created);
    int id=touch::barValue(*p,p->song[0][t],0);
    REQUIRE(id<PROJECT_MAX_PHRASES);
    for (int prev=0;prev<t;++prev)
      CHECK(id!=touch::barValue(*p,p->song[0][prev],0));
  }
  for (int t=0;t<8;++t) CHECK_FALSE(touch::openCell(p.get(),0,t).created);
}

#include "touch_note.h"
TEST_CASE("AMBR single tap previews and writes the untransposed root at volume 100") {
  auto p=std::make_unique<Project>();
  projectInit(p.get());
  projectInitAY(p.get());
  auto& table=p->pitchTable;
  table.octaveSize=12;
  table.length=96;
  Phrase phrase;
  phraseClear(&phrase);
  auto& step=phrase.rows[2];
  p->instruments[7].type=InstrumentType::Sample;
  auto& sample=p->instruments[7].chip.sample;
  sample.slice=0;
  p->instruments[9].type=InstrumentType::Sample;
  p->instruments[9].chip.sample.slice=0;
  p->instruments[15].type=InstrumentType::none;
  CHECK(touch::tapInstrument(*p,step,7,9)==7);
  CHECK(touch::tapInstrument(*p,step,15,9)==9);
  CHECK(touch::tapInstrument(*p,step,-1,15)==-1);
  SUBCASE("audition leaves the row alone until the double tap interval expires") {
    auto preview=step;
    REQUIRE(touch::writeTapNote(preview,*p,7,65));
    CHECK(preview.note==48);
    CHECK(preview.instrument==7);
    CHECK(preview.volume==100);
    CHECK(step.note==EMPTY_VALUE_8);
    CHECK(step.instrument==EMPTY_VALUE_8);
    CHECK(step.volume==EMPTY_VALUE_16);
    REQUIRE(touch::writeTapNote(step,*p,7,65));
    CHECK(step.note==preview.note);
    CHECK(step.instrument==preview.instrument);
    CHECK(step.volume==preview.volume);
    CHECK_FALSE(touch::writeTapNote(step,*p,9,65));
    CHECK(step.instrument==7);
  }
  SUBCASE("explicit settings win even at zero volume") {
    step.instrument=9;
    step.volume=0;
    step.timing=-3;
    step.fx[0]={fxSLI,2};
    CHECK(touch::tapInstrument(*p,step,7,15)==9);
    REQUIRE(touch::writeTapNote(step,*p,7,29));
    CHECK(step.instrument==9);
    CHECK(step.volume==0);
    CHECK(step.timing==-3);
    CHECK(step.fx[0].value==2);
  }
  SUBCASE("no silent fallback if the instrument has been removed") {
    step.instrument=15;
    CHECK_FALSE(touch::writeTapNote(step,*p,7,65));
    CHECK(step.note==EMPTY_VALUE_8);
    CHECK(step.instrument==15);
  }
  SUBCASE("custom tuning has the same root fallback as the player") {
    CHECK(touch::sampleRoot(table)==48);
    table.octaveSize=19;
    CHECK(touch::sampleRoot(table)==76);
    table.length=76;
    CHECK(touch::sampleRoot(table)==0);
    REQUIRE(touch::writeTapNote(step,*p,7,65));
    CHECK(step.note==0);
  }
  SUBCASE("chop notes and explicit slice 128 retain their mapping") {
    sample.slice=sampleEncodeSlice(sliceModeEqual,128);
    REQUIRE(touch::writeTapNote(step,*p,7,11));
    CHECK(touch::chosenChop(step,128)==11);
    step.note=EMPTY_VALUE_8;
    step.fx[0]={fxSLI,128};
    REQUIRE(touch::writeTapNote(step,*p,7,11));
    CHECK(touch::chosenChop(step,128)==127);
  }
}

TEST_CASE("AMBR note entry fills missing values and leaves explicit values and FX intact") {
  Phrase phrase;
  phraseClear(&phrase);
  auto& step=phrase.rows[2];
  touch::writeNote(step,48,7);
  CHECK(step.instrument==7);
  CHECK(step.volume==100);
  step.volume=0;
  step.fx[0].value=17;
  touch::writeNote(step,52,9);
  CHECK(step.note==52);
  CHECK(step.instrument==7);
  CHECK(step.volume==0);
  touch::clearNote(step);
  CHECK(step.note==EMPTY_VALUE_8);
  CHECK(step.instrument==EMPTY_VALUE_8);
  CHECK(step.volume==EMPTY_VALUE_16);
  CHECK(step.fx[0].value==17);
}

#include "chipnomad_lib.h"
TEST_CASE("AMBR joins a new song track in time without restarting the current phrase") {
  for (auto mode:{ViewMode::classic,ViewMode::simplified}) {
    std::unique_ptr<ChipNomadState,decltype(&chipnomadDestroy)> s(chipnomadCreate(),chipnomadDestroy);
    auto& p=s->project;
    projectInitAY(&p);
    p.viewMode=mode;
    REQUIRE(touch::openCell(&p,0,0).created);
    p.grooves[0].speed[0]=4;
    p.grooves[0].speed[1]=EMPTY_VALUE_8;
    chipnomadInitChips(s.get(),44100,nullptr);
    REQUIRE(chipnomadReserveRenderBuffers(s.get(),882)==0);
    float out[1764]{};
    auto tick=[&]() { REQUIRE(chipnomadRender(s.get(),out,882)==882); };
    REQUIRE(chipnomadQueueProjectRefresh(s.get()));
    REQUIRE(chipnomadQueuePlaybackStartSong(s.get(),0,0,1));
    for (int i=0;i<10;++i) tick();
    auto& tracks=s->playbackState.tracks;
    REQUIRE(tracks[0].mode==PlaybackMode::song);
    REQUIRE(tracks[1].mode==PlaybackMode::stopped);
    int before=tracks[0].phraseRow;
    REQUIRE(before>0);
    REQUIRE(touch::openCell(&p,0,1).created);
    REQUIRE(touch::openCell(&p,1,2).created);
    REQUIRE(chipnomadQueueProjectRefresh(s.get()));
    tick();
    REQUIRE(tracks[1].mode==PlaybackMode::song);
    CHECK(tracks[0].phraseRow>=before);
    CHECK(tracks[2].mode==PlaybackMode::stopped);
    auto& step=p.phrases[touch::barValue(p,p.song[0][1],0)].rows[0];
    touch::writeNote(step,48,1);
    p.instruments[1].type=InstrumentType::AY1;
    REQUIRE(chipnomadQueueProjectRefresh(s.get()));
    for (int i=0;i<64;++i) {
      tick();
      REQUIRE(tracks[1].phraseRow==tracks[0].phraseRow);
      REQUIRE(tracks[1].speedPhase==tracks[0].speedPhase);
    }
    CHECK(tracks[1].note.instrument==1);
    CHECK(tracks[1].note.pitchBase==48);
  }
}

TEST_CASE("AMBR renders the first sample installed during playback on a new or existing track") {
  for (int target:{0,1}) {
    std::unique_ptr<ChipNomadState,decltype(&chipnomadDestroy)> s(chipnomadCreate(),chipnomadDestroy);
    auto& p=s->project;
    projectInitAY(&p);
    REQUIRE(touch::openCell(&p,0,0).created);
    chipnomadInitChips(s.get(),44100,nullptr);
    REQUIRE(chipnomadReserveRenderBuffers(s.get(),882)==0);
    REQUIRE(chipnomadQueuePlaybackStartSong(s.get(),0,0,1));
    float out[1764]{};
    for (int n=0;n<10;++n) REQUIRE(chipnomadRender(s.get(),out,882)==882);
    int prior=s->playbackState.tracks[0].phraseRow;
    REQUIRE(prior>0);
    if (target) REQUIRE(touch::openCell(&p,0,target).created);
    auto& inst=p.instruments[3];
    getInstrumentFunctions(InstrumentType::Sample).init(&inst);
    chipnomadInitChips(s.get(),44100,nullptr);
    REQUIRE(s->playbackState.tracks[0].phraseRow==prior);
    auto& pcm=inst.chip.sample;
    pcm.frameCount=4096;
    pcm.channels=1;
    pcm.sampleRate=44100;
    pcm.data=(int16_t*)calloc(pcm.frameCount,sizeof(int16_t));
    REQUIRE(pcm.data);
    for (int i=0;i<4096;++i) pcm.data[i]=(i%80<40 ? 8000:-8000);
    auto& step=p.phrases[touch::barValue(p,p.song[0][target],0)].rows[prior+1];
    touch::writeNote(step,48,3);
    REQUIRE(chipnomadQueueProjectRefresh(s.get()));
    bool heard=false;
    for (int n=0;n<12;++n) {
      REQUIRE(chipnomadRender(s.get(),out,882)==882);
      for (float v:out) if (v>0.001f || v< -0.001f) heard=true;
    }
    CHECK(heard);
  }
}
