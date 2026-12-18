#include "doctest.h"
#include "chipnomad_lib.h"
#include "project_utils.h"
#include "touch_panel.h"
#include "touch_batch.h"
#include "touch_note.h"
#include <cstdio>
#include <cstring>

// Exercise the Android editor itself with a simulated screen and history.
namespace touch::rhythm_test {
static ChipNomadState* chipnomadState;
static int screenPhrase,track,step,commits,refreshes;
static int* currentScreen=&screenPhrase;
static int* pSongTrack=&track;
static int cInstrument=0;
static Dock tools;
static int touchPhraseIndex() { return 0; }
static int touchPhraseRow() { return step; }
static int touchFXInstrument(int) { return 0; }
static void touchFXLimits(int,FXId,int&,int&) {}
static void touchInvalidate() {}
static void appPublishProjectEdit() { ++refreshes; }
static void transport(int) {}
static constexpr int MESSAGE_TIME=0;
static void screenMessage(int,const char*) {}
static const char* number(const char* fmt,int n) {
  static char text[64];
  snprintf(text,sizeof(text),fmt,n);
  return text;
}
struct EffectEditor {
  static int display(FXCell fx) { return fx.value; }
  static bool bipolar(FXId) { return false; }
};
static bool writeBatch(Batch& b,int) {
  ++commits;
  auto& p=chipnomadState->project;
  if (b.op==BatchOp::swing && b.scope) b.setGroove(p.grooveSettings,track);
  else b.apply(p.phrases[0].rows,p.pitchTable.length);
  return true;
}
#include "touch_batch.inc"

struct Editor {
  Editor() {
    chipnomadState=chipnomadCreate();
    auto& p=chipnomadState->project;
    projectInitAY(&p);
    for (auto& row:p.phrases[0].rows) { row.note=48; row.volume=80; }
    tools=Dock::selection;
    batch={}; batch.mask=5;
    track=step=commits=refreshes=0;
  }
  ~Editor() {
    cancelBatch();
    chipnomadDestroy(chipnomadState);
    chipnomadState=nullptr;
  }
  RhythmPreview hear() {
    CHECK(rhythmDirty);
    rhythmDirty=false;
    return RhythmPreview(chipnomadState->project,0,track,batch,originalBatch());
  }
};

TEST_CASE_FIXTURE(Editor,"Rhythm editor commits once and ignores touches on headers") {
  openBatch(int(BatchOp::timing));
  batchTap(1,0);
  CHECK_FALSE(rhythmDirty);
  rhythmControl(2).set(-2);
  CHECK(hear().phrase.rows[2].timing==-2);
  batchTap(2,2);
  CHECK(hear().phrase.rows[0].timing==-1);
  batchTap(14,2);
  CHECK(commits==0); CHECK(refreshes==1);
  CHECK(chipnomadState->project.phrases[0].rows[2].timing==0);
  openBatch(int(BatchOp::timing));
  CHECK(batch.delta==0);
  rhythmControl(2).set(3);
  batchTap(13,0);
  CHECK(commits==1); CHECK(refreshes==2);
  CHECK(chipnomadState->project.phrases[0].rows[0].timing==3);
  CHECK(chipnomadState->project.phrases[0].rows[1].timing==0);
  CHECK(chipnomadState->project.phrases[0].rows[2].timing==3);
}

TEST_CASE_FIXTURE(Editor,"Rhythm editor resets previous swing scope and cancels a stale target") {
  auto& p=chipnomadState->project;
  p.grooveSettings.track[0]=62;
  openBatch(int(BatchOp::swing));
  rhythmControl(4).set(69);
  CHECK(hear().phrase.rows[2].swing==69);
  batchTap(2,2);
  CHECK(batch.amount==62);
  CHECK(hear().phrase.rows[2].swing==0);
  batchTap(3,1);
  CHECK(hear().groove.track[0]==162);
  batchTap(2,2);
  CHECK(hear().groove.track[0]==62);
  rhythmControl(4).set(68);
  CHECK(hear().groove.global==68);
  track=1;
  batchTap(13,0);
  CHECK_FALSE(batchOpen); CHECK(commits==0);
  CHECK(p.grooveSettings.global==0);
}

TEST_CASE_FIXTURE(Editor,"Rhythm editor compares stable takes and limits Length to active OFF") {
  openBatch(int(BatchOp::humanize));
  CHECK(std::strcmp(batchText(6,1),"Length needs OFF")==0);
  CHECK_FALSE(rhythmControl(6).field);
  batchTap(14,2);
  auto& rows=chipnomadState->project.phrases[0].rows;
  rows[2].fx[1]={fxOFF,12};
  openBatch(int(BatchOp::humanize));
  rhythmControl(6).set(50);
  rhythmControl(2).set(4);
  rhythmControl(3).set(20);
  auto wet=hear();
  batchTap(7,0);
  batchTap(8,0);
  auto dry=hear();
  CHECK(dry.phrase.rows[2].fx[1].value==12);
  CHECK(dry.phrase.rows[0].timing==0);
  batchTap(10,0);
  CHECK(hear().phrase.rows[2].fx[1].value==wet.phrase.rows[2].fx[1].value);
  batchTap(13,0);
  CHECK(commits==1);
  for (int i:{0,2}) {
    CHECK(rows[i].timing==wet.phrase.rows[i].timing);
    CHECK(rows[i].volume==wet.phrase.rows[i].volume);
  }
  CHECK_FALSE(humanMenu);
}
}
