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
