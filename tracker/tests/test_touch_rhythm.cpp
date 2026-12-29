#include "touch_fx_values.h"
#include "doctest.h"
#include "chipnomad_lib.h"
#include "project_utils.h"
#include "playback_internal.h"
#include "touch_panel.h"
#include "touch_wave_edit.h"
#include "touch_eq.h"
#include "touch_batch.h"
#include "touch_evolve_save.h"
#include "phrase_print.h"
#include "touch_evolve_view.h"
#include "touch_note.h"
#include <cstdio>
#include <cstring>
#include <string>

// Exercise the Android editor itself with a simulated screen and history.
namespace touch::rhythm_test {
static ChipNomadState* chipnomadState;
static int screenPhrase,track,step,commits,refreshes;
static int* currentScreen=&screenPhrase;
static int* pSongTrack=&track;
static int songRow,chainRow;
static int *pSongRow=&songRow,*pChainRow=&chainRow;
static int cInstrument=0;
static uint64_t revision=0;
static uint64_t editHistoryRevision() { return revision; }
static Dock tools;
static bool loop=true;
static int touchPhraseIndex() { return 0; }
static int touchPhraseRow() { return step; }
static int touchFXInstrument(int) { return 0; }
static void touchFXLimits(int,FXId,int&,int&) {}
static void touchInvalidate() {}
static void appPublishProjectEdit() { ++refreshes; }
static void transport(int) {}
static constexpr int MESSAGE_TIME=0;
static std::string lastEditorMessage;
static void screenMessage(int,const char* text) { lastEditorMessage=text ? text:""; }
static void showSavedPhrase(int) { ++commits; appPublishProjectEdit(); }
static const char* number(const char* fmt,int n) {
  static char text[64];
  snprintf(text,sizeof(text),fmt,n);
  return text;
}
static bool writeBatch(Batch& b,int) {
  ++commits;
  auto& p=chipnomadState->project;
  if (b.op==BatchOp::evolve) {
    if (b.updateKey()) p.grooveSettings.pitchKey=b.projectKey;
    p.phrases[0].evolve=b.evolveValues(false);
    return true;
  }
  if (b.editsGroove()) b.setGroove(p.grooveSettings,track);
  else b.apply(p.phrases[0].rows,p.pitchTable.length);
  return true;
}
static uint32_t beatFirst,beatLast;
static int editorPreviewFrame(const void*) { return beatLast ? int(beatFirst+1):-1; }
static void previewBeat(const InstrumentSample& s) { beatFirst=sampleFirst(s); beatLast=sampleLast(s); }
static void stopBeatPreview() { beatFirst=beatLast=0; }
#include "touch_batch.inc"

struct Editor {
  Editor() {
    chipnomadState=chipnomadCreate();
    auto& p=chipnomadState->project;
    projectInitAY(&p);
    for (auto& row:p.phrases[0].rows) { row.note=48; row.volume=80; }
    tools=Dock::selection;
    batch=Batch{}; batch.mask=5;
    track=step=songRow=chainRow=commits=refreshes=0;
    appliedEvolve=-1;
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
TEST_CASE_FIXTURE(Editor,"EQ point drags, bandwidth and Apply affect only marked notes") {
  auto& rows=chipnomadState->project.phrases[0].rows;
  openBatch(int(BatchOp::eq));
  for (int w:{320,360,600,1080}) {
    batchTap(13,1);
    Surface p{w,2*w,Page::batch};
    EQGraph plot(p);
    for (int b=0;b<3;b++) {
      int px=plot.x(batch.eq.bands[b].frequency),py=plot.y(0);
      int id=p.hit(px,py);
      beginEQContact(id,px,py,w,2*w);
      REQUIRE(batch.band==b);
      CHECK(adjustEQ(id,px,py,w,2*w,true));
      CHECK(batch.eq.bands[b].gain==0);
      beginEQContact(id,px,py,w,2*w);
      CHECK(adjustEQ(id,px+5,plot.y(9),w,2*w,true));
      CHECK(batch.eq.bands[b].gain==18);
      CHECK(plot.x(batch.eq.bands[b].frequency)==px+5);
    }
    auto q=p.bounds(12,1);
    int id=p.hit(w/2,q.top);
    beginEQContact(id,w/2,q.top,w,2*w);
    CHECK(adjustEQ(id,q.right,q.top,w,2*w,true));
    CHECK(batch.eq.bands[2].q==96);
    CHECK(rows[0].noteEQ.gain[0]==0);
  }
  batchTap(13,2);
  CHECK(commits==1);
  CHECK(rows[0].noteEQ.q[2]==96);
  CHECK(rows[2].noteEQ.gain[1]==18);
  CHECK(rows[1].noteEQ.gain[1]==0);
  closeEQ();
}

TEST_CASE_FIXTURE(Editor,"EQ bypass preserves different settings and Cancel discards Reset") {
  auto& rows=chipnomadState->project.phrases[0].rows;
  rows[0].noteEQ.gain[0]=12; rows[2].noteEQ.gain[0]=-8;
  openBatch(int(BatchOp::eq));
  batchTap(13,0);
  batchTap(13,2);
  CHECK(rows[0].noteEQ.bypass==1);
  CHECK(rows[2].noteEQ.bypass==1);
  CHECK(rows[2].noteEQ.gain[0]==-8);
  closeEQ();
  openBatch(int(BatchOp::eq));
  batchTap(13,1);
  CHECK(batch.eq.bands[0].gain==0);
  CHECK_FALSE(batch.bypass);
  batchTap(0,2);
  CHECK(batch.scope==2);
  CHECK_FALSE(eqEdited);
  batchTap(14,2);
  CHECK_FALSE(eqMenu);
  CHECK(rows[0].noteEQ.gain[0]==12);
  CHECK(rows[0].noteEQ.bypass==1);
  CHECK(commits==1);
}

TEST_CASE_FIXTURE(Editor,"EQ ignores empty steps when finding the reference and counting notes") {
  auto& rows=chipnomadState->project.phrases[0].rows;
  rows[0].note=EMPTY_VALUE_8;
  rows[2].noteEQ.gain[1]=7;
  openBatch(int(BatchOp::eq));
  CHECK(eqFirst==2);
  CHECK(eqNotes==1);
  CHECK(batch.eq.bands[1].gain==7);
  batchTap(14,2);
  rows[2].note=EMPTY_VALUE_8;
  openBatch(int(BatchOp::eq));
  CHECK(eqNotes==0);
  CHECK(batch.scope!=0);
  batchTap(0,0);
  CHECK(batch.scope!=0);
}

}

namespace touch::rhythm_test {
TEST_CASE_FIXTURE(Editor,"7d Autofill guards groove stops and preserves signed Loop Start") {
  auto& rows=chipnomadState->project.phrases[0].rows;
  batch.fill=5;
  batch.interval=batch.pulses=1;
  rows[0].fx[0]={fxGGR,0};
  openBatch(int(BatchOp::fill));
  batchTap(5,2);
  CHECK(batchStops());
  batchTap(13,0);
  CHECK(commits==0);
  CHECK(std::string(batchText(13,0)).find("Confirm")!=std::string::npos);
  batchTap(5,2);
  batchTap(13,0);
  CHECK(commits==0);
  batchTap(14,2);
  CHECK(rows[0].fx[0].value==0);
  openBatch(int(BatchOp::fill));
  batchTap(5,2);
  batchTap(13,0);
  batchTap(13,0);
  CHECK(commits==1);
  CHECK(rows[2].fx[0].command==fxGGR);
  CHECK(rows[2].fx[0].value==1);
  rows[0].fx[0]={fxLST,255};
  rows[2].fx[0]={FX_ID_EMPTY,0};
  openBatch(int(BatchOp::fill));
  CHECK(std::string(batchText(5,1)).find("-1")!=std::string::npos);
  batchTap(5,0);
  batchTap(13,0);
  CHECK(commits==2);
  CHECK(rows[2].fx[0].value==254);
}

TEST_CASE_FIXTURE(Editor,"Drift editor targets the track, auditions, cancels and applies once") {
  auto& g=chipnomadState->project.grooveSettings;
  g.global=61;
  g.drift[0]={8,3,80};
  track=2;
  for (int h:{640,800,915}) {
    Surface menu{360,h,Page::phrase,Dock::menu};
    REQUIRE(menu.columnsAt(12)==5);
    auto b=menu.bounds(12,4);
    CHECK(menu.hit(b.left+1,b.top+1)==100+8*12+4);
  }
  openBatch(int(BatchOp::drift));
  REQUIRE(driftMenu);
  CHECK(std::string(batchText(1,0)).find("Track 3")!=std::string::npos);
  CHECK(std::string(batchText(4,0))=="Off");
  CHECK(std::string(batchText(6,0))=="2 Beats");
  CHECK(originalBatch());
  Surface panel{360,800,Page::batch,Dock::menu};
  for (int r:{4,6,8}) {
    CHECK(panel.columnsAt(r)==1);
    auto b=panel.bounds(r,0);
    CHECK(panel.hit(354,b.bottom-1)==100+8*r);
  }
  rhythmControl(4).set(12);
  rhythmControl(6).set(0);
  rhythmControl(8).set(20);
  auto wet=hear();
  CHECK(wet.groove.drift[2].amount==12);
  CHECK(wet.groove.drift[0].amount==8);
  CHECK(wet.phrase.rows[0].timing==0);
  CHECK(g.drift[2].amount==0);
  batchTap(10,0);
  CHECK(hear().groove.drift[2].amount==0);
  batchTap(10,0);
  CHECK(hear().groove.drift[2].amount==12);
  batchTap(14,2);
  CHECK_FALSE(driftMenu);
  CHECK(commits==0); CHECK(refreshes==1);
  openBatch(int(BatchOp::drift));
  rhythmControl(4).set(24);
  batchTap(13,0);
  CHECK(commits==1); CHECK(refreshes==2);
  CHECK(g.drift[2].amount==24); CHECK(g.drift[2].pull==35);
  CHECK(g.global==61); CHECK(g.drift[0].amount==8);
  openBatch(int(BatchOp::drift));
  CHECK(batch.driftAmount==24);
  batchTap(13,0);
  CHECK(commits==1);
  openBatch(int(BatchOp::drift));
  batchTap(10,0);
  batchTap(13,0);
  CHECK(g.drift[2].amount==0);
  CHECK(commits==2); CHECK_FALSE(driftMenu);
}
}

namespace touch::rhythm_test {
TEST_CASE_FIXTURE(Editor,"Drift panel maps units, slider endpoints, limit, audition and cancel") {
  chipnomadState->project.tickRate=32;
  openBatch(int(BatchOp::drift));
  Surface panel{360,800,Page::batch,Dock::menu};
  for (int r:{2,3,9}) {
    REQUIRE(panel.columnsAt(r)==(r==3 ? 2:4));
    for (int c=0;c<panel.columnsAt(r);++c) {
      auto b=panel.bounds(r,c);
      CHECK(panel.hit(b.left+1,b.top+1)==100+8*r+c);
    }
  }
  batchTap(2,DriftSettings::Behind);
  auto field=rhythmControl(5);
  CHECK(field.at(0,360)==0);
  CHECK(field.at(359,360)==500);
  CHECK(field.at(45,360)==8);
  field.set(375);
  batchTap(4,1);
  auto d=hear().groove.drift[0];
  CHECK(d.amount==5); CHECK(d.beats==1); CHECK(d.direction==DriftSettings::Behind);
  CHECK(std::string(batchText(5,0))=="Amount  1/2 Beat");
  batchTap(4,0);
  CHECK(batch.driftAmount==375);
  batchTap(4,1);
  rhythmControl(5).set(8);
  batchTap(9,DriftSettings::Continue);
  CHECK(hear().groove.drift[0].limit==DriftSettings::Continue);
  batchTap(13,0);
  CHECK(commits==1);
  openBatch(int(BatchOp::drift));
  CHECK(batch.driftAmount==8); CHECK(batch.driftLimit==DriftSettings::Continue);
  batchTap(2,DriftSettings::Pendulum);
  CHECK(hear().groove.drift[0].limit==0);
  batchTap(14,2);
  CHECK(chipnomadState->project.grooveSettings.drift[0].direction==DriftSettings::Behind);
  CHECK(commits==1);
}
}

namespace touch::rhythm_test {
TEST_CASE_FIXTURE(Editor,"Drift Link direct source, amount, cancel, apply and own") {
  auto& g=chipnomadState->project.grooveSettings;
  g.drift[0]={12,1,35}; g.drift[1]={230,3,20,DriftSettings::Ahead,0,0};
  track=1;
  openBatch(int(BatchOp::drift));
  batchTap(1,1);
  REQUIRE(followMenu);
  Surface panel{320,640,Page::batch,Dock::menu};
  for (int r:{1,2,3,5,6}) {
    CHECK(panel.columnsAt(r)==(r==1 ? 2:r==5 ? 1:r==6 ? 5:4));
    for (int c=0;c<panel.columnsAt(r);++c) {
      auto b=panel.bounds(r,c);
      CHECK(panel.hit(b.left+1,b.top+1)==100+8*r+c);
    }
  }
  batchTap(2,1); // self
  CHECK(batch.followSource==0);
  batchTap(2,0);
  CHECK(batch.followSource==1); CHECK(batch.followAmount==100);
  CHECK(hear().groove.links[1].percent==100);
  CHECK(g.links[1].source==0);
  auto slider=rhythmControl(5);
  CHECK(slider.at(0,320)==-100); CHECK(slider.at(160,320)==0); CHECK(slider.at(319,320)==100);
  slider.set(-37);
  CHECK(hear().groove.links[1].percent==-37);
  batchTap(10,0);
  CHECK(hear().groove.links[1].source==0);
  batchTap(14,2);
  CHECK(commits==0); CHECK_FALSE(followMenu);
  openBatch(int(BatchOp::drift)); batchTap(1,1);
  batchTap(3,3); CHECK(batch.followSource==8);
  batchTap(2,0); batchTap(6,1); batchTap(13,0);
  CHECK(commits==1); CHECK(g.links[1].percent==-50);
  CHECK(g.drift[1].amount==230);
  track=0;
  openBatch(int(BatchOp::drift)); batchTap(1,1);
  CHECK_FALSE(followMenu);
  batchTap(14,2);
  track=1;
  openBatch(int(BatchOp::drift));
  CHECK(followMenu); CHECK(batch.followSource==1); CHECK(batch.followAmount==-50);
  batchTap(1,0);
  CHECK_FALSE(followMenu);
  CHECK(hear().groove.drift[1].amount==230);
  batchTap(13,0);
  CHECK(commits==2); CHECK(g.links[1].source==0);
  CHECK(g.drift[1].amount==230); CHECK(g.drift[0].amount==12);
}
}

namespace touch::rhythm_test {
TEST_CASE_FIXTURE(Editor,"Drift Rate and Full Cycle panel keeps targets and speed separate") {
  using D=DriftSettings;
  auto& p=chipnomadState->project;
  p.tickRate=32;
  p.song[0][0]=0;
  p.chains[0].rows[0].phrase=0;
  p.chains[0].rows[1].phrase=1;
  p.phrases[0].length=16;
  p.phrases[1].length=64;
  Surface panel{320,640,Page::batch,Dock::menu};
  openBatch(int(BatchOp::drift));
  batchTap(2,D::Behind);
  REQUIRE(panel.columnsAt(3)==3);
  REQUIRE(std::string(batchText(3,2))=="Full Cycle");
  batchTap(3,D::Rate);
  CHECK(std::string(batchText(5,0))=="Rate  10 ms");
  CHECK(std::string(batchText(6,0))=="Every  4 Bars");
  CHECK(std::string(batchText(8,0))=="Limit  100 ms");
  auto checkSurface=[&]() {
    for (int r=1;r<=14;++r) for (int c=0;c<panel.columnsAt(r);++c) {
      auto b=panel.bounds(r,c);
      CHECK(panel.hit(b.left+1,b.top+1)==100+8*r+c);
      CHECK(batchText(r,c)!=nullptr);
    }
  };
  checkSurface();
  rhythmControl(8).set(215);
  rhythmControl(6).set(3);
  auto d=hear().groove.drift[0];
  CHECK(d.amount==10); CHECK(d.target==215); CHECK(d.speed==3);
  batchTap(7,1);
  rhythmControl(8).set(5);
  CHECK(std::string(batchText(8,0))=="Limit  1/2 Beat");
  CHECK(hear().groove.drift[0].beats==0);
  batchTap(4,1);
  batchTap(7,0);
  CHECK(hear().groove.drift[0].target==215);
  batchTap(9,D::Continue);
  CHECK_FALSE(rhythmControl(8).field);
  batchTap(7,2);
  CHECK(hear().groove.drift[0].end==D::Phrase);
  batchTap(3,D::FullCycle);
  checkSurface();
  CHECK(std::string(batchText(6,0))=="Cycle time  32 Bars");
  CHECK(std::string(batchText(9,3))=="Repeat");
  CHECK_FALSE(rhythmControl(5).field);
  batchTap(4,2);
  CHECK(std::string(batchText(5,0))=="Full Chain  80 steps");
  CHECK(rhythmControl(6).low==4);
  rhythmControl(6).set(1);
  d=hear().groove.drift[0];
  CHECK(d.mode==D::FullCycle); CHECK(d.end==D::Chain); CHECK(d.target==16);
  CHECK(d.valid());
  batchTap(13,0);
  CHECK(commits==1);
  openBatch(int(BatchOp::drift));
  CHECK(originalBatch());
  CHECK(std::string(batchText(6,0))=="Cycle time  16 Bars");
  batchTap(4,0);
  rhythmControl(6).set(2);
  CHECK(hear().groove.drift[0].target==4);
  batchTap(14,2);
  CHECK(commits==1);
  CHECK(p.grooveSettings.drift[0].target==16);
}
}

namespace touch::rhythm_test {
TEST_CASE_FIXTURE(Editor,"Evolve editor protects holes, auditions, cancels and reopens saved settings") {
  auto& p=chipnomadState->project;
  auto& inst=p.instruments[0];
  getInstrumentFunctions(InstrumentType::Sample).init(&inst);
  auto& sample=inst.chip.sample;
  sample.frameCount=64;
  sample.data=static_cast<int16_t*>(calloc(64,sizeof(int16_t)));
  auto& phrase=p.phrases[0];
  for (int i=0;i<4;i++) phrase.rows[i].instrument=0;
  REQUIRE(evolveEligible(p,phrase.rows[0]));
  openBatch(int(BatchOp::evolve));
  REQUIRE(evolveMenu);
  CHECK(batch.evolveCount==2);
  using E=EvolvePanel;
  CHECK_FALSE(hear().phrase.evolve.enabled());
  CHECK(originalBatch());
  CHECK(std::string(evolveCell(evolvePanel.rowFor(E::Info),0))=="2 hits selected");
  for (int id:{E::Velocity,E::Duration,E::Recovery,E::Switches,E::Progress,E::Apply})
    CHECK(evolvePanel.rowFor(id)<0);
  evolveTap(evolvePanel.rowFor(E::Add),0);
  CHECK_FALSE(rhythmDirty);
  evolveTap(evolvePanel.rowFor(E::Pick+E::Velocity),0);
  const auto initial=hear().phrase.evolve;
  CHECK(initial.velocity==50);
  CHECK(initial.velocityMode==EvolveSettings::Rotate);
  CHECK(initial.duration==2);
  CHECK(initial.recovery==3);
  CHECK(std::string(batchText(3,0))=="Velocity  50 %");
  REQUIRE(evolvePanel.detail==E::Velocity);
  CHECK(std::string(batchText(EvolvePanel::Info,0))=="Softest  22 %");
  CHECK(phrase.evolve.velocity==0);
  CHECK(initial.timing==0);
  rhythmControl(3).set(70);
  rhythmControl(4).set(18);
  CHECK(std::string(batchText(4,0))=="Timing  +/- 18 ms");
  rhythmControl(7).set(8);
  rhythmControl(8).set(0);
  auto first=hear().phrase.evolve;
  CHECK(first.velocity==70); CHECK(first.timing==18); CHECK(first.duration==8); CHECK(first.recovery==0);
  CHECK(first.selected(0)); CHECK_FALSE(first.selected(1)); CHECK(first.selected(2));
  batchTap(14,2);
  CHECK(!batchOpen);
  CHECK(phrase.evolve.velocity==0);
  CHECK(commits==0);
  openBatch(int(BatchOp::evolve));
  rhythmControl(3).set(50);
  batchTap(13,0);
  REQUIRE(commits==1);
  CHECK(phrase.evolve.velocity==50);
  tools=Dock::menu;
  batch.range(0,15);
  openBatch(int(BatchOp::evolve));
  CHECK(batch.evolveCount==2);
  CHECK(batch.evolveVelocity==50);
  batchTap(12,0);
  CHECK(hear().phrase.evolve.bypass==1);
  CHECK(phrase.evolve.bypass==0);
  rhythmControl(3).set(0);
  CHECK(evolvePanel.rowFor(E::Apply)>=0);
  CHECK(evolvePanel.rowFor(E::Duration)<0);
  CHECK(evolvePanel.rowFor(E::Recovery)<0);
  CHECK(std::string(batchText(13,0))=="Apply off");
  batchTap(13,0);
  CHECK(phrase.evolve.velocity==0);
  CHECK(commits==2);
  openBatch(int(BatchOp::evolve));
  rhythmControl(4).set(299);
  rhythmControl(3).set(0);
  CHECK(std::string(batchText(13,0))=="Apply to Phrase 0");
  CHECK(hear().phrase.evolve.velocity==0);
  batchTap(13,0);
  CHECK(phrase.evolve.timing==250);
  CHECK(phrase.evolve.velocity==0);
  openBatch(int(BatchOp::evolve));
  CHECK(batch.evolveVelocity==0);
  CHECK(batch.evolveTiming==250);
  CHECK(originalBatch());
  rhythmControl(4).set(23);
  CHECK_FALSE(originalBatch());
  batchTap(12,0);
  CHECK(hear().phrase.evolve.bypass==1);
  batchTap(14,2);
  CHECK(phrase.evolve.timing==250);
  CHECK(commits==3);
}
}

namespace touch::rhythm_test {
TEST_CASE_FIXTURE(Editor,"Evolve Activity slider works alone, reflects Cycle, previews and applies exactly once") {
  auto& p=chipnomadState->project;
  auto& inst=p.instruments[0];
  getInstrumentFunctions(InstrumentType::Sample).init(&inst);
  auto& sample=inst.chip.sample;
  sample.frameCount=64;
  sample.data=static_cast<int16_t*>(calloc(64,sizeof(int16_t)));
  auto& ph=p.phrases[0];
  for (int i=0;i<16;++i) ph.rows[i].instrument=0;
  tools=Dock::menu;
  ph.cycle=8;
  openBatch(int(BatchOp::evolve));
  REQUIRE(evolveMenu);
  CHECK(std::string(batchText(5,0))=="Activity  Off");
  CHECK(std::string(evolveCell(evolvePanel.rowFor(EvolvePanel::Info),0))=="8/16 hits inside Cycle");
  rhythmControl(3).set(0);
  rhythmControl(5).set(75);
  CHECK(std::string(batchText(5,0))=="Activity  75 %");
  CHECK(std::string(evolveCell(evolvePanel.rowFor(EvolvePanel::Activity),0))=="Activity  75 %  8/16");
  CHECK(std::string(batchText(EvolvePanel::Info,0))=="At peak  2 of 8 play");
  REQUIRE(evolveNameGesture(5,132,132,360,800,true,false));
  CHECK(std::string(batchText(EvolvePanel::Info,0))=="Cycle limits selection");
  CHECK(hear().phrase.evolve.activity==75);
  CHECK_FALSE(ph.evolve.enabled());
  batchTap(12,0);
  CHECK(hear().phrase.evolve.bypass==1);
  batchTap(14,2);
  CHECK_FALSE(ph.evolve.enabled());
  CHECK(commits==0);
  openBatch(int(BatchOp::evolve));
  rhythmControl(3).set(0);
  rhythmControl(5).set(101);
  CHECK(std::string(batchText(EvolvePanel::Info,0))=="At peak  1 of 8 play");
  batchTap(13,0);
  REQUIRE(ph.evolve.activity==100);
  CHECK(ph.evolve.velocity==0);
  CHECK(ph.evolve.timing==0);
  CHECK(commits==1);
  openBatch(int(BatchOp::evolve));
  CHECK(originalBatch());
  CHECK(batch.evolveActivity==100);
  rhythmControl(5).set(25);
  CHECK_FALSE(originalBatch());
  rhythmControl(5).set(0);
  CHECK(std::string(batchText(13,0))=="Apply off");
  batchTap(13,0);
  CHECK_FALSE(ph.evolve.enabled());
  CHECK(commits==2);
  tools=Dock::selection;
  batch.mask=1;
  openBatch(int(BatchOp::evolve));
  rhythmControl(5).set(100);
  CHECK(std::string(batchText(EvolvePanel::Info,0))=="Select 2 or more hits");
}

TEST_CASE_FIXTURE(Editor,"Evolve Follow Velocity is contextual and supports audition, cancel, bypass and apply") {
  auto& p=chipnomadState->project;
  auto& inst=p.instruments[0];
  getInstrumentFunctions(InstrumentType::Sample).init(&inst);
  auto& sample=inst.chip.sample;
  sample.frameCount=64;
  sample.data=static_cast<int16_t*>(calloc(64,sizeof(int16_t)));
  auto& ph=p.phrases[0];
  ph.rows[0].instrument=ph.rows[2].instrument=0;
  openBatch(int(BatchOp::evolve));
  REQUIRE(evolveMenu);
  CHECK_FALSE(batch.canFollowVelocity());
  rhythmControl(3).set(50);
  rhythmControl(5).set(50);
  REQUIRE(batch.canFollowVelocity());
  CHECK(std::string(batchText(10,0))=="Weakest");
  CHECK(std::string(batchText(10,1))=="Follow Velocity");
  CHECK(batch.activityMode==EvolveSettings::Weakest);
  batchTap(12,0);
  batchTap(10,1);
  auto preview=hear().phrase.evolve;
  CHECK(preview.followsVelocity());
  CHECK_FALSE(preview.bypass);
  batchTap(14,2);
  CHECK_FALSE(ph.evolve.enabled());
  CHECK(commits==0);
  openBatch(int(BatchOp::evolve));
  rhythmControl(3).set(50);
  rhythmControl(5).set(50);
  batchTap(10,1);
  batchTap(13,0);
  CHECK(commits==1);
  CHECK(ph.evolve.followsVelocity());
  openBatch(int(BatchOp::evolve));
  CHECK(batch.activityMode==EvolveSettings::FollowVelocity);
  CHECK(originalBatch());
  batchTap(10,0);
  CHECK_FALSE(originalBatch());
  CHECK_FALSE(hear().phrase.evolve.activityMode);
  batchTap(10,1);
  rhythmControl(3).set(0);
  CHECK_FALSE(batch.canFollowVelocity());
  CHECK_FALSE(hear().phrase.evolve.activityMode);
  rhythmControl(3).set(50);
  CHECK(hear().phrase.evolve.followsVelocity());
  rhythmControl(5).set(0);
  CHECK_FALSE(batch.canFollowVelocity());
  batchTap(13,0);
  CHECK_FALSE(ph.evolve.activityMode);
  CHECK(ph.evolve.velocity==50);
  CHECK(commits==2);
}
}

namespace touch::rhythm_test {
TEST_CASE_FIXTURE(Editor,"Evolve Freeze requires the playing phrase and restores an exact tick after Apply") {
  auto& p=chipnomadState->project;
  auto& inst=p.instruments[0];
  getInstrumentFunctions(InstrumentType::Sample).init(&inst);
  auto& sample=inst.chip.sample;
  sample.frameCount=64;
  sample.data=static_cast<int16_t*>(calloc(64,sizeof(int16_t)));
  auto& ph=p.phrases[0];
  ph.rows[0].instrument=ph.rows[2].instrument=0;
  openBatch(int(BatchOp::evolve));
  REQUIRE(evolveMenu);
  rhythmControl(3).set(50);
  CHECK(std::string(batchText(12,1))=="Freeze");
  batchTap(12,1);
  CHECK_FALSE(batch.evolveFrozen);
  auto& status=chipnomadState->uiPlaybackStatus;
  status.transportPlaying=1;
  status.evolve[0]={2,75,true,481};
  batchTap(12,1);
  CHECK_FALSE(batch.evolveFrozen);
  status.evolve[0].phrasePlusOne=1;
  batchTap(12,0);
  batchTap(12,1);
  CHECK_FALSE(batch.evolveFrozen);
  batchTap(12,0);
  batchTap(12,1);
  REQUIRE(batch.evolveFrozen);
  CHECK(batch.evolveFrozenTick==481);
  CHECK(std::string(batchText(12,1))=="Unfreeze");
  CHECK(std::string(batchText(9,0))=="Frozen  75 %  Return");
  CHECK_FALSE(rhythmControl(7).field);
  CHECK_FALSE(rhythmControl(8).field);
  CHECK(hear().phrase.evolve.frozenTick==481);
  CHECK_FALSE(ph.evolve.frozen);
  batchTap(14,2);
  CHECK_FALSE(ph.evolve.enabled());
  CHECK(commits==0);
  openBatch(int(BatchOp::evolve));
  rhythmControl(3).set(50);
  batchTap(12,1);
  batchTap(13,0);
  REQUIRE(ph.evolve.frozen);
  CHECK(ph.evolve.frozenTick==481);
  CHECK(commits==1);
  status.transportPlaying=0;
  status.evolve[0]={};
  openBatch(int(BatchOp::evolve));
  CHECK(originalBatch());
  CHECK(std::string(batchText(9,0))=="Frozen  75 %  Return");
  batchTap(12,1);
  CHECK_FALSE(originalBatch());
  CHECK(rhythmControl(7).field!=nullptr);
  CHECK(rhythmControl(8).field!=nullptr);
  CHECK_FALSE(hear().phrase.evolve.frozen);
  batchTap(14,2);
  CHECK(ph.evolve.frozen);
  openBatch(int(BatchOp::evolve));
  batchTap(12,1);
  batchTap(13,0);
  CHECK_FALSE(ph.evolve.frozen);
  CHECK(ph.evolve.frozenTick==0);
  CHECK(commits==2);
}
}

namespace touch::rhythm_test {
TEST_CASE_FIXTURE(Editor,"Evolve Save as Phrase is offered only for a frozen audible draft and saves without Apply") {
  auto& p=chipnomadState->project;
  p.viewMode=ViewMode::classic;
  p.song[0][0]=0;
  p.chains[0].rows[0].phrase=0;
  auto& inst=p.instruments[0];
  getInstrumentFunctions(InstrumentType::Sample).init(&inst);
  auto& sample=inst.chip.sample;
  sample.frameCount=64;
  sample.data=static_cast<int16_t*>(calloc(64,sizeof(int16_t)));
  auto& ph=p.phrases[0];
  ph.rows[0].instrument=ph.rows[2].instrument=0;
  openBatch(int(BatchOp::evolve));
  REQUIRE(evolveMenu);
  rhythmControl(3).set(50);
  CHECK_FALSE(canSaveEvolvedPhrase());
  auto& status=chipnomadState->uiPlaybackStatus;
  status.transportPlaying=1;
  status.evolve[0]={1,100,false,384};
  evolveTap(evolvePanel.rowFor(EvolvePanel::Switches),1);
  CHECK(std::string(evolveCell(evolvePanel.rowFor(EvolvePanel::Save),0))=="Save as Phrase (copy)");
  evolveTap(evolvePanel.rowFor(EvolvePanel::Switches),0);
  CHECK_FALSE(canSaveEvolvedPhrase());
  batchTap(11,0);
  CHECK(commits==0); REQUIRE(evolveMenu);
  evolveTap(evolvePanel.rowFor(EvolvePanel::Switches),0);
  rhythmControl(3).set(75);
  evolveTap(evolvePanel.rowFor(EvolvePanel::Save),0);
  CHECK_FALSE(batchOpen); CHECK_FALSE(evolveMenu);
  CHECK(commits==1); CHECK(refreshes==1);
  CHECK_FALSE(ph.evolve.enabled());
  CHECK(ph.rows[0].volume==80);
  const int id=p.chains[0].rows[0].phrase;
  REQUIRE(id>0); REQUIRE(id<PROJECT_MAX_PHRASES);
  CHECK_FALSE(p.phrases[id].evolve.enabled());
  CHECK(p.phrases[id].rows[0].volume==5);
}
}

namespace touch::rhythm_test {
struct EvolveEditor : Editor {
  EvolveEditor() {
    auto& p=chipnomadState->project;
    auto& inst=p.instruments[0];
    getInstrumentFunctions(InstrumentType::Sample).init(&inst);
    auto& sample=inst.chip.sample;
    sample.frameCount=64;
    sample.data=static_cast<int16_t*>(calloc(64,sizeof(int16_t)));
    batch.mask=0;
    for (int i=0;i<16;i+=2) {
      p.phrases[0].rows[i].instrument=0;
      // This fixture represents eight hits with gaps, not sixteen hits
      // alternating explicit instruments and inherited instruments.
      p.phrases[0].rows[i+1].note=EMPTY_VALUE_8;
      batch.mask|=StepMask::single(i);
    }
    openBatch(int(BatchOp::evolve));
    rhythmControl(3).set(50);
    rhythmControl(5).set(75);
  }
};

TEST_CASE_FIXTURE(EvolveEditor,"Evolve compact controls and chooser share a hit map for every combination") {
  using E=EvolvePanel;
  // Include all six parameter types even on the tiny sample in this fixture.
  batch.evolveStarts=batch.evolvePitches=8;
  auto checkRows=[] {
    REQUIRE(evolvePanel.size<=Surface::count);
    REQUIRE(evolvePanel.action(evolvePanel.size-1)==E::Transport);
    CHECK((evolvePanel.rowFor(E::Apply)>=0)==batch.evolveOn());
    CHECK((evolvePanel.rowFor(E::Switches)>=0)==batch.evolveOn());
    if (!batch.evolveOn() || batch.onlyMemory()) {
      CHECK(evolvePanel.rowFor(E::Duration)<0);
      CHECK(evolvePanel.rowFor(E::Recovery)<0);
    }
    CHECK((evolvePanel.rowFor(E::Save)>=0)==canSaveEvolvedPhrase());
    CHECK((evolvePanel.rowFor(E::Progress)>=0)==batch.evolveOn());
    for (int w:{320,412,591,1080}) {
      Surface grid{w,w*19/10,Page::batch};
      for (int r=0;r<evolvePanel.size;r++) {
        const int id=evolvePanel.action(r);
        CHECK(evolvePanel.rowFor(id)==r);
        for (int c=0;c<grid.columnsAt(r);++c) {
          const auto box=grid.bounds(r,c);
          CHECK(*evolveCell(r,c)!='\0');
          CHECK(grid.hit((box.left+box.right)/2,(box.top+box.bottom)/2)==100+8*r+c);
        }
      }
      CHECK(grid.y(evolvePanel.size)==grid.y(Surface::count));
    }
  };
  for (int mask=0;mask<64;mask++) for (bool frozen:{false,true}) {
    CAPTURE(mask);
    CAPTURE(frozen);
    evolvePanel={};
    for (auto param:evolveParameters)
      rhythmControl(param.id).set((mask & (param.id==E::Memory ? 32:1<<(param.id-1))) ? param.initial:0);
    batch.evolveFrozen=frozen && mask;
    layoutEvolve();
    checkRows();
    const bool more=(mask|(batch.evolveFrozen ? 32:0))!=63;
    CHECK((evolvePanel.rowFor(E::Add)>=0)==more);
    if (more) {
      evolveTap(evolvePanel.rowFor(E::Add),0);
      checkRows();
      for (auto param:evolveParameters)
        CHECK((evolvePanel.rowFor(E::Pick+param.id)>=0)==(evolvePanel.rowFor(param.id)<0 && !(batch.evolveFrozen && param.id==E::Memory)));
      evolveTap(evolvePanel.rowFor(E::Add),0);
    }
    for (auto param:evolveParameters) {
      const bool active=(mask & (param.id==E::Memory ? 32:1<<(param.id-1)))!=0;
      evolvePanel.detail=0;
      layoutEvolve();
      CHECK((evolvePanel.rowFor(param.id)>=0)==active);
      if (!active) continue;
      evolvePanel.detail=param.id;
      layoutEvolve();
      checkRows();
      CHECK((evolvePanel.rowFor(E::Direction)>=0)==(param.id==E::Pitch));
      CHECK((evolvePanel.rowFor(E::Motion)>=0)==(param.id==E::Velocity));
      CHECK((evolvePanel.rowFor(E::TimePattern)>=0)==(param.id==E::Timing));
      if (param.id==E::Timing) {
        evolveTap(evolvePanel.rowFor(E::TimeUnit),1);
        checkRows();
        REQUIRE(evolvePanel.rowFor(E::Division)>0);
        evolveTap(evolvePanel.rowFor(E::TimeUnit),0);
      }
      int activeCount=0;
      for (int bits=mask;bits;bits>>=1) activeCount+=bits&1;
      const bool shortcut=batch.evolveFrozen || activeCount<5;
      CHECK((evolvePanel.rowFor(E::Order)>=0)==
        (param.id==E::Activity || (batch.canFollowVelocity() && param.id==E::Velocity && shortcut)));
    }
  }
}

TEST_CASE_FIXTURE(EvolveEditor,"Evolve picker, help and dragging through zero never edit the next row") {
  using E=EvolvePanel;
  auto tap=[](int id,int c=0) {
    const int row=evolvePanel.rowFor(id);
    REQUIRE(row>=0);
    evolveTap(row,c);
  };
  hear();
  CHECK(evolvePanel.rowFor(E::Timing)<0);
  tap(E::Add);
  CHECK(evolvePanel.rowFor(E::Pick+E::Velocity)<0);
  CHECK(evolvePanel.rowFor(E::Pick+E::Timing)>=0);
  tap(E::Add);
  CHECK_FALSE(rhythmDirty);
  tap(E::Add);
  tap(E::Pick+E::Timing);
  CHECK(hear().phrase.evolve.timing==10);
  CHECK(evolvePanel.detail==E::Timing);
  tap(E::Help);
  bool dragging=false;
  const int row=evolvePanel.rowFor(E::Timing);
  REQUIRE(row>=0);
  CHECK(adjustEvolve(row,265,265,400,850,true,dragging));
  CHECK_FALSE(rhythmDirty);
  CHECK(adjustEvolve(row,265,305,400,850,false,dragging));
  const auto moved=hear().phrase.evolve.timing;
  CHECK(moved>10); CHECK(moved<30);
  CHECK(adjustEvolve(row,265,0,400,850,false,dragging));
  CHECK(hear().phrase.evolve.timing==0);
  CHECK(evolvePanel.rowFor(E::Timing)==row);
  CHECK(adjustEvolve(row,265,305,400,850,true,dragging));
  CHECK(hear().phrase.evolve.timing==moved);
  CHECK(adjustEvolve(row,380,0,400,850,true,dragging));
  CHECK(evolvePanel.rowFor(E::Timing)<0);
  CHECK(hear().phrase.evolve.activity==75);
  tap(E::Add);
  tap(E::Pick+E::Timing);
  tap(E::Help,1);
  CHECK(hear().phrase.evolve.timing==0);
  CHECK(commits==0);
  tap(E::Transport,2);
  CHECK_FALSE(batchOpen);
  CHECK_FALSE(chipnomadState->project.phrases[0].evolve.enabled());
}

TEST_CASE_FIXTURE(EvolveEditor,"Evolve rails respect Android gestures and keep their row until release") {
  using E=EvolvePanel;
  struct RestoreMetrics {
    uint32_t previous=waveMetrics.load();
    ~RestoreMetrics() { waveMetrics.store(previous); }
  } restore;
  for (int w:{320,360,412,1080}) {
    CAPTURE(w);
    const int margin=w/9;
    waveMetrics.store((margin<<16)|48);
    rhythmControl(E::Velocity).set(50);
    const int r=evolvePanel.rowFor(E::Velocity);
    REQUIRE(r>0);
    const int right=w-1-margin;
    bool dragging=false;
    for (int v:{50,100,99,1,0,1,100,0}) {
      const int x=margin+((right-margin)*v+50)/100;
      CHECK(adjustEvolve(r,margin,x,w,2*w,false,dragging));
      CHECK(batch.evolveVelocity==v);
      CHECK(evolvePanel.rowFor(E::Velocity)==r);
    }
    CHECK(adjustEvolve(r,margin,margin,w,2*w,true,dragging));
    CHECK(evolvePanel.rowFor(E::Velocity)<0);
    CHECK(batch.evolveActivity==75);
    // Starting on the printed amount also reaches both safe endpoints.
    rhythmControl(E::Velocity).set(20);
    const int valueX=2*w/3;
    REQUIRE(evolveHit(E::Velocity,valueX,w,w*2)==EvolveHit::Value);
    CHECK(adjustEvolve(r,valueX,right,w,2*w,false,dragging));
    CHECK(batch.evolveVelocity==100);
    CHECK(adjustEvolve(r,valueX,margin,w,2*w,true,dragging));
    CHECK(batch.evolveVelocity==0);
  }
  CHECK(commits==0);
}

TEST_CASE_FIXTURE(EvolveEditor,"Evolve compact Follow, Freeze, Bypass and Apply survive reopening") {
  using E=EvolvePanel;
  auto tap=[](int id,int c=0) {
    const int row=evolvePanel.rowFor(id);
    REQUIRE(row>=0);
    evolveTap(row,c);
  };
  CHECK(evolvePanel.rowFor(E::Order)<0);
  REQUIRE(evolveNameGesture(E::Activity,140,140,400,800,true,false));
  tap(E::Order,1);
  CHECK(hear().phrase.evolve.followsVelocity());
  tap(E::Help);
  CHECK(evolvePanel.rowFor(E::Order)<0);
  CHECK(evolvePanel.rowFor(E::Save)<0);
  auto& status=chipnomadState->uiPlaybackStatus;
  status.transportPlaying=1;
  status.evolve[0]={1,50,true,576};
  tap(E::Switches,1);
  CHECK(evolvePanel.rowFor(E::Save)>=0);
  tap(E::Switches,0);
  CHECK(evolvePanel.rowFor(E::Save)<0);
  tap(E::Switches,0);
  tap(E::Apply);
  CHECK(commits==1);
  openBatch(int(BatchOp::evolve));
  CHECK(originalBatch());
  CHECK(evolvePanel.detail==0);
  CHECK(evolvePanel.rowFor(E::Timing)<0);
  CHECK(evolvePanel.rowFor(E::Save)>=0);
  CHECK(batch.evolveFrozenTick==576);
  tap(E::Switches,1);
  for (int id:{E::Activity,E::Velocity}) {
    REQUIRE(evolveNameGesture(id,140,140,400,800,true,false));
    tap(E::Help,1);
  }
  CHECK(std::string(evolveCell(evolvePanel.rowFor(E::Apply),0))=="Apply off");
  tap(E::Apply);
  CHECK_FALSE(chipnomadState->project.phrases[0].evolve.enabled());
}

TEST_CASE_FIXTURE(EvolveEditor,"Evolve names explain on release without editing or stealing slider drags") {
  REQUIRE(evolveMenu);
  rhythmControl(4).set(10);
  hear();
  CHECK(std::string(batchText(EvolvePanel::Info,0))=="At peak  2 of 8 play");
  for (int w:{320,412,591,1080}) for (int h:{w*16/10,w*21/10}) {
    for (int row:{3,4,5,7,8}) {
      const auto label=std::string(batchText(row,0));
      const int x=w*36/100;
      CHECK(evolveNameGesture(row,x,x+1,w,h,false,false));
      CHECK(evolvePanel.detail==0);
      CHECK(evolveNameGesture(row,x,x+1,w,h,true,false));
      CHECK(std::string(evolveCell(evolvePanel.rowFor(EvolvePanel::Help),0))==evolveHint(row));
      CHECK(std::string(batchText(row,0))==label);
      CHECK_FALSE(evolveNameGesture(row,x,x+w/8,w,h,false,false));
      CHECK_FALSE(evolveNameGesture(row,x,x,w,h,true,true));
      CHECK_FALSE(evolveNameGesture(row,0,0,w,h,true,false));
      CHECK_FALSE(evolveNameGesture(row,w-1,w-1,w,h,true,false));
      CHECK(evolveNameGesture(row,x,x,w,h,true,false));
      CHECK(evolvePanel.detail==0);
    }
  }
  CHECK_FALSE(rhythmDirty);
  CHECK(commits==0);
  CHECK(evolveNameGesture(5,140,140,400,800,true,false));
  CHECK(std::string(evolveCell(evolvePanel.rowFor(EvolvePanel::Help),0))=="Quiet hits rest");
  rhythmControl(5).set(0);
  CHECK(evolvePanel.detail==0);
  batch.evolveShared=true;
  CHECK(std::string(batchText(13,0))=="Apply to shared phrase");
  batchTap(14,2);
  CHECK_FALSE(chipnomadState->project.phrases[0].evolve.enabled());
}

TEST_CASE_FIXTURE(EvolveEditor,"Evolve counter follows exact ticks, track, bypass, recovery and stopped Freeze") {
  auto& status=chipnomadState->uiPlaybackStatus;
  rhythmControl(3).set(0);
  status.transportPlaying=1;
  status.evolve[1]={1,100,false,384};
  status.evolve[0]={2,100,false,384};
  CHECK(std::string(batchText(EvolvePanel::Info,0))=="At peak  2 of 8 play");
  CHECK(std::string(batchText(9,0))=="Waiting for phrase");
  status.evolve[0]={1,8,false,31};
  CHECK(evolvePanel.rowFor(EvolvePanel::Save)<0);
  CHECK(std::string(batchText(EvolvePanel::Info,0))=="Now 8/8  Peak 2/8");
  status.evolve[0].ticks=32; // same displayed 8%, first rest
  CHECK(std::string(batchText(EvolvePanel::Info,0))=="Now 7/8  Peak 2/8");
  status.evolve[0]={1,100,false,384};
  CHECK(std::string(batchText(EvolvePanel::Info,0))=="Now 2/8  Peak 2/8");
  status.evolve[0]={1,50,true,576};
  CHECK(std::string(batchText(EvolvePanel::Info,0))=="Now 5/8  Peak 2/8");
  status.transportPlaying=0;
  CHECK(std::string(batchText(EvolvePanel::Info,0))=="At peak  2 of 8 play");
  status.transportPlaying=1;
  batchTap(12,1);
  status.transportPlaying=0;
  status.evolve[0]={};
  CHECK(std::string(batchText(EvolvePanel::Info,0))=="Now 5/8  Peak 2/8");
  CHECK(std::string(batchText(9,0))=="Frozen  50 %  Return");
  CHECK(std::string(batchText(11,0))=="Save as Phrase (copy)");
  CHECK(std::string(batchText(13,0))=="Apply to Phrase 0");
  batchTap(12,0);
  CHECK(std::string(batchText(EvolvePanel::Info,0))=="Bypass  8/8 play");
  CHECK_FALSE(canSaveEvolvedPhrase());
  batchTap(12,0);
  batchTap(13,0);
  CHECK(chipnomadState->project.phrases[0].evolve.frozenTick==576);
}

TEST_CASE_FIXTURE(EvolveEditor,"Evolve row marks match frozen copies and preserve playhead, offsets and rests") {
  auto& p=chipnomadState->project;
  auto& ph=p.phrases[0];
  auto& status=chipnomadState->uiPlaybackStatus;
  rhythmControl(4).set(20);
  batchTap(10,1);
  batchTap(13,0);
  EvolveMarks view;
  CHECK_FALSE(view.update(p,0,0,status,1));
  CHECK_FALSE(view.legend());
  status.transportPlaying=1;
  for (unsigned tick:{0,31,32,192,384,576,768,960,1152}) {
    status.evolve[0]={1,0,false,tick};
    view.update(p,0,0,status,1);
    auto draft=ph.evolve;
    draft.frozen=true;
    draft.frozenTick=tick;
    Phrase copy;
    REQUIRE(renderFrozenPhrase(p,0,draft,copy));
    for (int i=0;i<16;++i) {
      const auto& d=copy.rows[i].dynamics;
      CHECK(view.resting.has(i)==bool(d.rest));
      CHECK(view.changed.has(i)==(!d.rest && (d.micros || copy.rows[i].hasTrim())));
      CHECK_FALSE(ph.rows[i].dynamics.rest);
    }
  }
  CHECK(std::string(view.legend())=="Evolve  x Rest  ~ Changed");
  CHECK(view.update(p,0,1,status,1));
  CHECK_FALSE(view.legend());
  ph.evolve.frozen=true;
  ph.evolve.frozenTick=192;
  status.transportPlaying=0;
  CHECK(view.update(p,0,0,status,2));
  CHECK_FALSE(view.update(p,0,0,status,2));
  ph.cycle=1;
  CHECK(view.update(p,0,0,status,3));
  CHECK(std::string(view.rowLabel(0,true,-1))==">01-~");
  CHECK_FALSE(view.rowLabel(2,false,0));
  ph.rows[0].dynamics.rest=1;
  CHECK(view.update(p,0,0,status,4));
  CHECK_FALSE(view.legend());
  ph.length=128;
  ph.cycle=0;
  ph.rows[127]=ph.rows[2];
  ph.evolve.select(127,true);
  ph.evolve.velocity=ph.evolve.timing=0;
  ph.evolve.activity=100;
  ph.evolve.frozenTick=384;
  ph.rows[127].volume=1;
  CHECK(view.update(p,0,0,status,5));
  CHECK(std::string(view.rowLabel(127,true,1))==">128+x");
  CHECK(std::string(view.legend())=="Evolve  x Rest");
  CHECK(view.update(p,-1,0,status,6));
  CHECK_FALSE(view.legend());
}
}

namespace touch::rhythm_test {
TEST_CASE_FIXTURE(Editor,"Evolve Sample Start saves chop 128 alone and reopens without losing Freeze") {
  auto& p=chipnomadState->project;
  auto& inst=p.instruments[0];
  getInstrumentFunctions(InstrumentType::Sample).init(&inst);
  auto& a=inst.chip.sample;
  a.sampleRate=48000;
  a.frameCount=128*1024;
  a.data=static_cast<int16_t*>(calloc(a.frameCount,sizeof(int16_t)));
  a.slice=sampleEncodeSlice(sliceModeEqual,128);
  auto& ph=p.phrases[0];
  REQUIRE(writeChop(ph.rows[0],127,0,p.pitchTable.length));
  batch.mask=1;
  openBatch(int(BatchOp::evolve));
  REQUIRE(evolveMenu);
  REQUIRE(batch.evolveStarts==1);
  REQUIRE(batch.evolveCount==0);
  REQUIRE(rhythmControl(1).field!=nullptr);
  CHECK(std::string(batchText(1,0))=="Sample Start  Off");
  CHECK_FALSE(hear().phrase.evolve.enabled());
  CHECK(evolvePanel.rowFor(EvolvePanel::Velocity)<0);
  evolveTap(evolvePanel.rowFor(EvolvePanel::Add),0);
  CHECK(evolvePanel.rowFor(EvolvePanel::Pick+EvolvePanel::Activity)<0);
  evolveTap(evolvePanel.rowFor(EvolvePanel::Pick+EvolvePanel::Start),0);
  REQUIRE(batch.evolveStartMs==10);
  evolveTap(evolvePanel.rowFor(EvolvePanel::Help),0);
  for (int w:{320,412,591,1080}) {
    int x=w*48/100;
    CHECK(evolveNameGesture(1,x,x,w,w*2,true,false));
    CHECK(std::string(evolveCell(evolvePanel.rowFor(EvolvePanel::Help),0))=="Skip attack");
    CHECK_FALSE(evolveNameGesture(1,x,x+w/4,w,w*2,false,false));
    CHECK(evolveNameGesture(1,x,x,w,w*2,true,false));
    CHECK(rhythmControl(1).at(0,w)==0);
    CHECK(rhythmControl(1).at(w-1,w)==50);
  }
  rhythmControl(1).set(22);
  REQUIRE_FALSE(originalBatch());
  const auto sound=hear().phrase.evolve;
  CHECK(sound.velocity==0);
  CHECK(sound.startMs==22);
  CHECK(sound.selected(0));
  CHECK(std::string(batchText(EvolvePanel::Info,0))=="Start  1 of 1");
  CHECK(std::string(batchText(13,0))=="Apply to Phrase 0");
  auto& status=chipnomadState->uiPlaybackStatus;
  status.transportPlaying=1;
  status.evolve[0]={1,50,false,192,51};
  CHECK(std::string(batchText(EvolvePanel::Info,0))=="Last start  5.0 ms");
  CHECK(rhythmControl(3).field!=nullptr);
  batchTap(12,1);
  REQUIRE(batch.evolveFrozen);
  CHECK(hear().phrase.evolve.frozenTick==192);
  CHECK(std::string(batchText(9,0))=="Frozen  50 %");
  CHECK(canSaveEvolvedPhrase());
  CHECK(std::string(batchText(11,0))=="Save as Phrase (copy)");
  batchTap(12,0);
  CHECK(hear().phrase.evolve.bypass==1);
  CHECK_FALSE(canSaveEvolvedPhrase());
  batchTap(12,0);
  batchTap(13,0);
  REQUIRE(batchOpen); REQUIRE(evolveMenu); REQUIRE(commits==1);
  REQUIRE(ph.evolve.startMs==22);
  CHECK(ph.evolve.frozenTick==192);
  CHECK(ph.evolve.selected(0));
  EvolveMarks view;
  CHECK(view.update(p,0,0,status,1));
  CHECK(view.changed.has(0));
  CHECK_FALSE(view.resting.has(0));
  openBatch(int(BatchOp::evolve));
  CHECK(originalBatch());
  CHECK(batch.evolveFrozen);
  CHECK(batch.evolveStartMs==22);
  CHECK(canSaveEvolvedPhrase());
  rhythmControl(1).set(9);
  batchTap(14,2);
  CHECK(ph.evolve.startMs==22);
  openBatch(int(BatchOp::evolve));
  rhythmControl(1).set(0);
  CHECK_FALSE(canSaveEvolvedPhrase());
  CHECK(std::string(batchText(13,0))=="Apply off");
  batchTap(13,0);
  CHECK(batchOpen); CHECK(evolveMenu); CHECK(commits==2);
  CHECK_FALSE(ph.evolve.enabled());
}

TEST_CASE_FIXTURE(Editor,"Evolve Sample Start off restores the original mask, Apply and Save as Phrase") {
  auto& p=chipnomadState->project;
  auto& inst=p.instruments[0];
  getInstrumentFunctions(InstrumentType::Sample).init(&inst);
  auto& a=inst.chip.sample;
  a.sampleRate=44100; a.frameCount=128*1024;
  a.data=static_cast<int16_t*>(calloc(a.frameCount,sizeof(int16_t)));
  a.slice=sampleEncodeSlice(sliceModeEqual,128);
  auto& ph=p.phrases[0];
  REQUIRE(writeChop(ph.rows[0],1,0,p.pitchTable.length));
  REQUIRE(writeChop(ph.rows[2],127,0,p.pitchTable.length));
  batch.mask=5;
  openBatch(int(BatchOp::evolve));
  CHECK(batch.evolveCount==1); CHECK(batch.evolveStarts==2);
  using E=EvolvePanel;
  evolveTap(evolvePanel.rowFor(E::Add),0);
  CHECK(std::string(evolveCell(evolvePanel.rowFor(E::Pick+E::Velocity),0))=="+ Velocity");
  CHECK(std::string(evolveCell(evolvePanel.rowFor(E::Pick+E::Start),0))=="+ Sample Start");
  evolveTap(evolvePanel.rowFor(E::Pick+E::Velocity),0);
  CHECK(hear().phrase.evolve.selected(2));
  evolveTap(evolvePanel.rowFor(E::Motion),3);
  CHECK(batch.evolveMode==EvolveSettings::Classic);
  CHECK(std::string(evolveCell(evolvePanel.rowFor(E::Velocity),0))=="Velocity  50 %  1/2");
  CHECK(std::string(evolveCell(evolvePanel.rowFor(E::Info),0))=="Slice FX hits excluded");
  CHECK_FALSE(hear().phrase.evolve.selected(2));
  rhythmControl(1).set(10);
  CHECK(hear().phrase.evolve.selected(2));
  batch.evolveFrozen=true; batch.evolveFrozenTick=96;
  CHECK(canSaveEvolvedPhrase());
  rhythmControl(1).set(0);
  CHECK(commits==0);
  CHECK(canSaveEvolvedPhrase());
  const auto sound=hear().phrase.evolve;
  CHECK_FALSE(sound.startMs);
  CHECK_FALSE(sound.selected(2));
  CHECK(sound.selected(0));
  batchTap(13,0);
  CHECK(commits==1);
  CHECK_FALSE(ph.evolve.startMs);
  CHECK_FALSE(ph.evolve.selected(2));
  CHECK(ph.evolve.frozenTick==96);
  openBatch(int(BatchOp::evolve));
  CHECK(originalBatch());
  rhythmControl(1).set(15);
  CHECK_FALSE(originalBatch());
  CHECK(hear().phrase.evolve.startMs==15);
  batchTap(14,2);
  CHECK(commits==1); CHECK_FALSE(batchOpen);
  CHECK_FALSE(ph.evolve.startMs);
  CHECK_FALSE(ph.evolve.selected(2));
}
}

namespace touch::rhythm_test {
TEST_CASE_FIXTURE(Editor,"Evolve Pitch can select a lone high chop, preview, switch units, cancel, freeze and apply") {
  auto& p=chipnomadState->project;
  auto& inst=p.instruments[0];
  getInstrumentFunctions(InstrumentType::Sample).init(&inst);
  auto& a=inst.chip.sample;
  a.sampleRate=48000;
  a.frameCount=128*1024;
  a.data=static_cast<int16_t*>(calloc(a.frameCount,sizeof(int16_t)));
  a.slice=sampleEncodeSlice(sliceModeEqual,128);
  auto& ph=p.phrases[0];
  REQUIRE(writeChop(ph.rows[0],127,0,p.pitchTable.length));
  batch.mask=1;
  openBatch(int(BatchOp::evolve));
  REQUIRE(evolveMenu);
  REQUIRE(batch.evolvePitches==1);
  REQUIRE(batch.evolveCount==0);
  auto pitch=rhythmControl(2);
  REQUIRE(pitch.field);
  CHECK(std::string(batchText(2,0))=="Pitch  Off");
  pitch.set(37);
  Surface grid{360,800,Page::batch};
  for (auto w:{320,360,412,591,1080}) {
    CHECK(pitch.at(0,w)==0);
    CHECK(pitch.at(w-1,w)==1200);
    CHECK(pitch.at(w/10,w)<15);
    const int x=w*41/100;
    CHECK(evolveNameGesture(2,x,x,w,w*2,true,false));
    CHECK(std::string(evolveCell(evolvePanel.rowFor(EvolvePanel::Help),0))==evolveHint(2));
    CHECK_FALSE(evolveNameGesture(2,x,x+w/4,w,w*2,false,false));
    CHECK(evolveNameGesture(2,x,x,w,w*2,true,false));
  }
  CHECK(evolvePanel.rowFor(EvolvePanel::Direction)<0);
  REQUIRE(evolveNameGesture(2,145,145,360,800,true,false));
  CHECK(grid.columnsAt(evolvePanel.rowFor(EvolvePanel::Direction))==4);
  CHECK(hear().phrase.evolve.pitchCents==37);
  evolveTap(evolvePanel.rowFor(EvolvePanel::Direction),3);
  REQUIRE(hear().phrase.evolve.pitchCents==100);
  CHECK(pitch.at(359,360)==1200);
  for (int i=0;i<360;i++) CHECK(pitch.at(i,360)%100==0);
  pitch.set(700);
  evolveTap(evolvePanel.rowFor(EvolvePanel::Direction),2);
  const auto draft=hear().phrase.evolve;
  CHECK(draft.pitchDirection==2);
  CHECK(draft.semitones);
  CHECK(draft.selected(0));
  CHECK(std::string(batchText(2,0))=="Pitch  -7 st");
  batchTap(14,2);
  CHECK_FALSE(ph.evolve.enabled());
  CHECK(commits==0);
  openBatch(int(BatchOp::evolve));
  CHECK(evolvePanel.rowFor(EvolvePanel::Direction)<0);
  pitch.set(300);
  batchTap(6,1);
  batchTap(6,3);
  auto& status=chipnomadState->uiPlaybackStatus;
  status.transportPlaying=1; status.evolve[0]={1,100,false,384,0};
  batchTap(12,1);
  REQUIRE(canSaveEvolvedPhrase());
  batchTap(13,0);
  CHECK(commits==1);
  CHECK(ph.evolve.pitchCents==300);
  CHECK(ph.evolve.pitchDirection==1);
  CHECK(ph.evolve.frozen);
  EvolveMarks view;
  CHECK(view.update(p,0,0,status,1));
  CHECK(view.changed.has(0));
  openBatch(int(BatchOp::evolve));
  CHECK(originalBatch());
  batchTap(6,0); CHECK_FALSE(originalBatch());
  batchTap(6,1); CHECK(originalBatch());
  batchTap(6,3); CHECK_FALSE(originalBatch());
  batchTap(12,0); CHECK(hear().phrase.evolve.bypass);
  pitch.set(0);
  CHECK_FALSE(batch.evolveOn());
  batchTap(13,0);
  CHECK_FALSE(ph.evolve.enabled());
}
}

namespace touch::rhythm_test {
TEST_CASE_FIXTURE(Editor,"Memory appears on demand, starts without Velocity and Freeze captures the track") {
  using E=EvolvePanel;
  auto& p=chipnomadState->project;
  auto& inst=p.instruments[0];
  getInstrumentFunctions(InstrumentType::Sample).init(&inst);
  auto& a=inst.chip.sample;
  a.sampleRate=48000;
  a.frameCount=1024;
  a.data=static_cast<int16_t*>(calloc(a.frameCount,sizeof(int16_t)));
  auto& ph=p.phrases[0];
  ph.rows[0].instrument=ph.rows[2].instrument=0;
  openBatch(int(BatchOp::evolve));
  REQUIRE(evolveMenu);
  auto tap=[](int id,int c=0) {
    const int row=evolvePanel.rowFor(id);
    REQUIRE(row>=0);
    evolveTap(row,c);
  };
  SUBCASE("Explicit Velocity stays on") {
    rhythmControl(E::Velocity).set(33);
    tap(E::Add);tap(E::Pick+E::Memory);
    CHECK(batch.evolveVelocity==33);
    CHECK(evolvePanel.rowFor(E::Duration)>=0);
    tap(E::Transport,2);
    CHECK_FALSE(ph.evolve.enabled());
    return;
  }
  CHECK(evolvePanel.rowFor(E::Memory)<0);
  tap(E::Add);tap(E::Pick+E::Memory);
  CHECK(batch.evolveVelocity==0);
  CHECK(batch.evolveMemory==60);
  CHECK(evolvePanel.rowFor(E::Healing)>0);
  CHECK(evolvePanel.rowFor(E::Duration)<0);
  CHECK(std::string(batchText(E::Healing,0))=="Healing  4 turns");
  rhythmControl(E::Healing).set(4);
  CHECK(hear().phrase.evolve.healing==4);
  auto& status=chipnomadState->uiPlaybackStatus;
  status.transportPlaying=1;
  auto& current=status.evolve[0];
  current.phrasePlusOne=1;
  current.memoryRow=3;current.memoryLevel=70;
  current.memoryLoad[2]=120;current.memoryLoad[0]=240;
  CHECK(std::string(batchText(E::Progress,0))=="Row 03   70 % left");
  tap(E::Switches,1);
  CHECK(evolvePanel.rowFor(E::Healing)<0);
  CHECK(evolvePanel.rowFor(E::Save)>0);
  tap(E::Apply);
  REQUIRE(ph.evolve.frozen);
  CHECK(ph.evolve.heldLoad[0]==240);
  CHECK(ph.evolve.heldLoad[2]==120);
  CHECK(ph.evolve.memory==60);
  CHECK(ph.evolve.healing==4);
  CHECK(commits==1);
}
}

namespace touch::rhythm_test {
TEST_CASE_FIXTURE(Editor,"Evolve Velocity mode auditions, cancels and reopens without changing other settings") {
  using E=EvolvePanel;
  auto& p=chipnomadState->project;
  auto& inst=p.instruments[0];
  getInstrumentFunctions(InstrumentType::Sample).init(&inst);
  auto& a=inst.chip.sample;
  a.sampleRate=48000;
  a.frameCount=128*1024;
  a.data=static_cast<int16_t*>(calloc(a.frameCount,sizeof(int16_t)));
  a.slice=sampleEncodeSlice(sliceModeEqual,128);
  auto& ph=p.phrases[0];
  REQUIRE(writeChop(ph.rows[0],127,0,p.pitchTable.length));
  batch.mask=1;
  auto tap=[](int id,int column=0) {
    const int row=evolvePanel.rowFor(id);
    REQUIRE(row>=0);
    REQUIRE(evolvePanel.columns(row)>column);
    evolveTap(row,column);
  };
  openBatch(int(BatchOp::evolve));
  tap(E::Add); tap(E::Pick+E::Velocity);
  CHECK(evolvePanel.columns(evolvePanel.rowFor(E::Motion))==3);
  CHECK(batch.hasEvolveTarget());
  CHECK(hear().phrase.evolve.velocityMode==EvolveSettings::Rotate);
  tap(E::Motion,1);
  CHECK(hear().phrase.evolve.velocityMode==EvolveSettings::Wander);
  tap(E::Apply);
  REQUIRE(ph.evolve.velocityMode==EvolveSettings::Wander);
  REQUIRE(ph.evolve.selected(0));
  openBatch(int(BatchOp::evolve));
  CHECK(originalBatch());
  CHECK(evolvePanel.rowFor(E::Motion)<0);
  REQUIRE(evolveNameGesture(E::Velocity,132,132,360,800,true,false));
  tap(E::Motion,2);
  CHECK_FALSE(originalBatch());
  CHECK(hear().phrase.evolve.velocityMode==EvolveSettings::Random);
  tap(E::Transport,2);
  CHECK(ph.evolve.velocityMode==EvolveSettings::Wander);
  auto& status=chipnomadState->uiPlaybackStatus;
  status.transportPlaying=1;
  status.evolve[0]={1,100,false,384};
  openBatch(int(BatchOp::evolve));
  tap(E::Switches,1);
  REQUIRE(canSaveEvolvedPhrase());
  tap(E::Apply);
  CHECK(ph.evolve.frozen);
  EvolveMarks view;
  view.update(p,0,0,status,1);
  CHECK(view.changed.has(0));
  CHECK(ph.rows[0].fx[0].value==128);
  openBatch(int(BatchOp::evolve));
  REQUIRE(originalBatch());
  CHECK(batch.evolveMode==EvolveSettings::Wander);
  CHECK(batch.evolveFrozenTick==384);
  tap(E::Transport,2);
  REQUIRE(writeChop(ph.rows[0],10,0,p.pitchTable.length));
  ph.rows[0].fx[0]={FX_ID_EMPTY,0};
  ph.evolve.velocityMode=EvolveSettings::Classic;
  openBatch(int(BatchOp::evolve));
  CHECK(originalBatch());
  REQUIRE(evolveNameGesture(E::Velocity,132,132,360,800,true,false));
  CHECK(evolvePanel.columns(evolvePanel.rowFor(E::Motion))==4);
  CHECK(batch.evolveMode==EvolveSettings::Classic);
  tap(E::Motion,0);
  CHECK_FALSE(originalBatch());
  tap(E::Motion,3);
  CHECK(originalBatch());
}
}

namespace touch::rhythm_test {
TEST_CASE_FIXTURE(EvolveEditor,"Evolve Timing mode, direction, unit and presets audition, cancel and persist") {
  using E=EvolvePanel;
  auto tap=[](int id,int c=0) {
    const auto row=evolvePanel.rowFor(id);
    REQUIRE(row>=0);
    REQUIRE(c<evolvePanel.columns(row));
    evolveTap(row,c);
  };
  auto& ph=chipnomadState->project.phrases[0];
  chipnomadState->project.tickRate=32;
  tap(E::Add);tap(E::Pick+E::Timing);
  CHECK(hear().phrase.evolve.timingMode==EvolveSettings::Turn);
  auto slider=rhythmControl(E::Timing);
  CHECK(slider.at(0,321)==0);
  CHECK(slider.at(160,321)==30);
  CHECK(slider.at(320,321)==250);
  slider.set(137);
  tap(E::TimeUnit,1);
  tap(E::TimeUnit,0);
  CHECK(batch.evolveTiming==137);
  for (int mode=1;mode<=5;++mode) for (int side=0;side<3;++side) {
    tap(mode<=3 ? E::TimePattern:E::TimePattern2,(mode-1)%3);
    tap(E::TimeSide,side);
    tap(E::TimeUnit,1);
    for (int c=0;c<6;++c) {
      tap(E::Division,c);
      const auto e=hear().phrase.evolve;
      CHECK(e.timing==c+1);
      CHECK(e.timingMode==mode);
      CHECK(e.timingDirection==side);
      CHECK(e.timingBeats==1);
      CHECK(e.timingLimitMs(32)==doctest::Approx(750.f/(32>>c)));
    }
    tap(E::TimeUnit,0);
    CHECK(hear().phrase.evolve.timing==250);
  }
  tap(E::TimeSide,1);
  tap(E::TimeUnit,1);
  tap(E::Division,4);
  CHECK(std::string(batchText(E::Timing,0))=="Timing  -1/2 Beat");
  tap(E::Help);
  CHECK(evolvePanel.rowFor(E::Velocity)>=0);
  CHECK(evolvePanel.rowFor(E::TimeUnit)<0);
  tap(E::Apply);
  REQUIRE(ph.evolve.timingMode==EvolveSettings::Together);
  REQUIRE(ph.evolve.timingDirection==EvolveSettings::Ahead);
  REQUIRE(ph.evolve.timingBeats);
  openBatch(int(BatchOp::evolve));
  CHECK(originalBatch());
  evolvePanel.detail=E::Timing; layoutEvolve();
  tap(E::TimePattern2,2);
  CHECK(hear().phrase.evolve.timing==30);
  CHECK_FALSE(batch.timingBeats);
  CHECK_FALSE(originalBatch());
  tap(E::Transport,2);
  CHECK(ph.evolve.timingMode==EvolveSettings::Together);
  CHECK(ph.evolve.timing==5);
}
}

namespace touch::rhythm_test {
TEST_CASE_FIXTURE(Editor,"Evolve Pitch key editor previews, inherits, cancels and applies both scopes once") {
  using E=EvolvePanel;
  auto& p=chipnomadState->project;
  auto& inst=p.instruments[0];
  getInstrumentFunctions(InstrumentType::Sample).init(&inst);
  auto& a=inst.chip.sample;
  a.sampleRate=48000;
  a.frameCount=8192;
  a.data=static_cast<int16_t*>(calloc(a.frameCount,sizeof(int16_t)));
  auto& ph=p.phrases[0];
  ph.rows[0].instrument=0;
  batch.mask=1;
  auto tap=[](int id,int c=0) {
    const int row=evolvePanel.rowFor(id);
    REQUIRE(row>=0);
    REQUIRE(c<evolvePanel.columns(row));
    evolveTap(row,c);
  };
  auto start=[&] {
    openBatch(int(BatchOp::evolve));
    tap(E::Add); tap(E::Pick+E::Pitch);
    REQUIRE(batch.evolvePitch==500);
    REQUIRE(batch.evolveSemitones);
    for (int mode=1;mode<=5;++mode) {
      tap(mode<=3 ? E::PitchPattern:E::PitchPattern2,(mode-1)%3);
      CHECK(hear().phrase.evolve.pitchMode==mode);
    }
    tap(E::PitchKey);
    tap(E::RootA,2);
    tap(E::ScalesB,0);
    const auto draft=hear();
    CHECK(draft.groove.pitchKey.root==2);
    CHECK(draft.groove.pitchKey.scale==EvolveKey::Minor);
    CHECK_FALSE(draft.phrase.evolve.ownKey);
    CHECK(std::string(pitchHint())=="Relative (no root)");
    tap(E::KeyScope,1);
    CHECK(batch.selectedKey()==draft.groove.pitchKey);
    tap(E::ScalesA,0);
    tap(E::RootB,1);
    tap(E::ScalesC,1);
    tap(E::CustomB,1); // Cannot remove the last allowed tone.
    CHECK(batch.selectedKey().mask==1);
    tap(E::CustomA,2);
    CHECK(batch.selectedKey().mask==129);
    CHECK(pitchKeyFocus(E::CustomA,2));
    CHECK(pitchKeyFocus(E::CustomB,1));
    CHECK(evolvePanel.size==15);
    for (int w:{320,412,591,1080}) {
      Surface grid{w,w*19/10,Page::batch};
      for (int r=0;r<evolvePanel.size;++r) for (int c=0;c<grid.columnsAt(r);++c) {
        const auto box=grid.bounds(r,c);
        CHECK(*evolveCell(r,c)!='\0');
        CHECK(grid.hit((box.left+box.right)/2,(box.top+box.bottom)/2)==100+8*r+c);
      }
    }
    tap(E::Switches);
    CHECK(hear().groove.pitchKey==EvolveKey{});
    tap(E::Switches);
    CHECK(hear().phrase.evolve.ownKey==1);
    CHECK(p.grooveSettings.pitchKey==EvolveKey{});
  };
  start();
  tap(E::Transport,2);
  CHECK(commits==0);
  CHECK_FALSE(ph.evolve.enabled());
  CHECK(p.grooveSettings.pitchKey==EvolveKey{});
  start();
  tap(E::Apply);
  REQUIRE(commits==1);
  CHECK(ph.evolve.pitchKey.mask==129);
  CHECK(ph.evolve.ownKey==1);
  CHECK(p.grooveSettings.pitchKey.root==2);
  openBatch(int(BatchOp::evolve));
  CHECK(originalBatch());
  REQUIRE(evolveNameGesture(E::Pitch,145,145,360,800,true,false));
  tap(E::PitchKey);
  tap(E::Inherit);
  const auto linked=hear();
  CHECK_FALSE(linked.phrase.evolve.ownKey);
  CHECK(linked.phrase.evolve.key(linked.groove.pitchKey)==p.grooveSettings.pitchKey);
  tap(E::KeyBack);
  tap(E::Apply);
  CHECK(commits==2);
  CHECK_FALSE(ph.evolve.ownKey);
}

TEST_CASE_FIXTURE(Editor,"Musical Key paste targets only the Evolve Pitch phrase and respects Cancel") {
  using E=EvolvePanel;
  auto& p=chipnomadState->project;
  auto& inst=p.instruments[2];
  getInstrumentFunctions(InstrumentType::Sample).init(&inst);
  auto& a=inst.chip.sample;
  a.sampleRate=8000; a.channels=1; a.end=255;
  a.frameCount=16000;
  a.data=static_cast<int16_t*>(calloc(a.frameCount,sizeof(int16_t)));
  auto& ph=p.phrases[0];
  auto& target=p.instruments[0];
  getInstrumentFunctions(InstrumentType::Sample).init(&target);
  auto& sound=target.chip.sample;
  sound.sampleRate=8000; sound.channels=1; sound.end=255;
  sound.frameCount=8000;
  sound.data=static_cast<int16_t*>(calloc(sound.frameCount,sizeof(int16_t)));
  sound.rootMidi=62;
  ph.rows[0].instrument=0;
  batch.mask=1;
  struct Guard { ~Guard(){ music::copiedKey.clear(); } } guard;
  const EvolveKey key{2,EvolveKey::Minor,0};
  music::copiedKey={2,key,a.path,std::make_shared<music::Input>(music::Input::copy(a))};
  REQUIRE(music::copiedKey.available(p));
  auto tap=[](int id,int c=0) {
    const int row=evolvePanel.rowFor(id);
    REQUIRE(row>=0);
    REQUIRE(c<evolvePanel.columns(row));
    evolveTap(row,c);
  };
  auto start=[&] {
    openBatch(int(BatchOp::evolve));
    tap(E::Add); tap(E::Pick+E::Pitch); tap(E::PitchKey);
    tap(E::KeyScope,1);
    tap(E::ScalesC,1);
    CHECK(evolvePanel.size==15);
    CHECK(evolvePanel.rowFor(E::Transport)==14);
    REQUIRE(evolvePanel.rowFor(E::CopiedKey)>=0);
    CHECK(std::string(evolveCell(evolvePanel.rowFor(E::CopiedKey),0))=="Paste 02 D Minor to Ph");
    tap(E::KeyScope,0);
    tap(E::CopiedKey);
    const auto draft=hear();
    CHECK(draft.phrase.evolve.ownKey);
    CHECK(draft.phrase.evolve.pitchKey==key);
    CHECK(draft.groove.pitchKey==EvolveKey{});
    CHECK(p.grooveSettings.pitchKey==EvolveKey{});
    CHECK_FALSE(ph.evolve.ownKey);
  };
  start();
  tap(E::Transport,2);
  CHECK(commits==0);
  CHECK_FALSE(ph.evolve.enabled());
  start();
  tap(E::Apply);
  CHECK(commits==1);
  CHECK(ph.evolve.ownKey);
  CHECK(ph.evolve.pitchKey==key);
  CHECK(p.grooveSettings.pitchKey==EvolveKey{});
  CHECK(ph.rows[0].instrument==0);
  CHECK(sound.rootMidi==62);
  a.data[0]=100;
  CHECK_FALSE(music::copiedKey.available(p));
  CHECK(ph.evolve.pitchKey==key);
}
}

namespace touch::rhythm_test {
TEST_CASE_FIXTURE(Editor,"Sample Start opens the same draft for Whole Sample, All Chops and Current") {
  using E=EvolvePanel;
  auto& p=chipnomadState->project;
  auto& inst=p.instruments[0];
  getInstrumentFunctions(InstrumentType::Sample).init(&inst);
  auto& a=inst.chip.sample;
  a.channels=1; a.sampleRate=8000; a.frameCount=16000;
  a.data=static_cast<int16_t*>(calloc(a.frameCount,sizeof(int16_t)));
  a.slice=sampleEncodeSlice(sliceModeEqual,8);
  auto& ph=p.phrases[0];
  REQUIRE(writeChop(ph.rows[0],2,0,p.pitchTable.length));
  batch.mask=1;
  openBatch(int(BatchOp::evolve));
  auto tap=[&](int id,int c=0) {
    int r=evolvePanel.rowFor(id);
    REQUIRE(r>=0);
    REQUIRE(c<evolvePanel.columns(r));
    evolveTap(r,c);
  };
  tap(E::Add); tap(E::Pick+E::Start);
  tap(E::CutScope,2);
  REQUIRE(evolvePanel.cutOpen);
  CHECK(evolvePanel.size==15);
  CHECK(cutGraph().last==16000);
  CHECK(std::string(cutFreezeLabel())=="Freeze 0/1");
  auto plan=hear().phrase.evolve.range;
  CHECK(plan.length==480);
  CHECK(plan.eachHit==1);
  tap(E::CutUnit,2);
  CHECK(hear().phrase.evolve.range.length==uint32_t(std::lround(480.*625000./cutBPM())));
  tap(E::CutUnit);
  tap(E::CutKeys1); tap(E::CutKeys2,1); tap(E::CutKeys4,1); tap(E::CutEnter,1);
  CHECK(hear().phrase.evolve.range.length==150000);
  const auto left=waveArea(400).left;
  CHECK(cutContact(Contact::down,4,left,190,400,800));
  CHECK(cutContact(Contact::motion,4,200,160,400,800));
  CHECK(cutContact(Contact::up,4,200,160,400,800));
  CHECK(hear().phrase.evolve.range.low==500000);
  tap(E::CutScope,1);
  CHECK(hear().phrase.evolve.range.high==8);
  CHECK(cutGraph().count==7);
  tap(E::CutScope,0);
  CHECK(cutGraph().last-cutGraph().first==2000);
  tap(E::CutUnit,1);
  CHECK(hear().phrase.evolve.range.high==400);
  tap(E::CutBack);
  CHECK_FALSE(evolvePanel.cutOpen);
  tap(E::Transport,2);
  CHECK_FALSE(ph.evolve.enabled());
}
}

namespace touch::rhythm_test {
TEST_CASE_FIXTURE(Editor,"Evolve Transient editor filters cached markers while dragging and switches length without mutating chops") {
  using E=EvolvePanel;
  auto& p=chipnomadState->project;
  auto& inst=p.instruments[0];
  getInstrumentFunctions(InstrumentType::Sample).init(&inst);
  auto& a=inst.chip.sample;
  a.channels=1; a.sampleRate=8000; a.frameCount=16000;
  a.data=static_cast<int16_t*>(calloc(a.frameCount,sizeof(int16_t)));
  a.slice=sampleEncodeSlice(sliceModeEqual,8);
  auto& ph=p.phrases[0];
  REQUIRE(writeChop(ph.rows[0],2,0,p.pitchTable.length));
  batch.mask=1;
  openBatch(int(BatchOp::evolve));
  auto tap=[&](int id,int c=0) {
    int r=evolvePanel.rowFor(id);
    REQUIRE(r>=0);
    REQUIRE(c<evolvePanel.columns(r));
    evolveTap(r,c);
  };
  tap(E::Add); tap(E::Pick+E::Start); tap(E::CutScope,2);
  CHECK(evolvePanel.rowFor(E::CutSensitivity)<0);
  CHECK_FALSE(cutContact(Contact::down,5,310,140,400,800));
  tap(E::CutType,1);
  REQUIRE(evolvePanel.size==15);
  REQUIRE(evolvePanel.rowFor(E::Transport)==14);
  CHECK(batch.sensitivity==65);
  CHECK(batch.startPlan.natural==1);
  CHECK_FALSE(cutReady());
  tap(E::Apply);
  CHECK(commits==0);
  p.onsets[0]={sampleMotion::onsetSource(a),{80,4000,8000,14000},{100,30,65,20},4};
  CHECK(cutReady());
  CHECK(cutGraph().count==2);
  auto slider=evolvePanel.rowFor(E::CutSensitivity);
  REQUIRE(slider>0);
  bool dragging=false;
  REQUIRE(adjustEvolve(slider,20,390,400,800,false,dragging));
  CHECK(hear().phrase.evolve.range.transient==101);
  CHECK(cutGraph().count==4);
  REQUIRE(adjustEvolve(slider,20,0,400,800,true,dragging));
  CHECK(hear().phrase.evolve.range.transient==1);
  CHECK(cutGraph().count==1);
  tap(E::CutUnit,1);
  CHECK_FALSE(batch.startPlan.natural);
  tap(E::CutUnit,3);
  CHECK(batch.startPlan.natural==1);
  tap(E::CutType,0);
  CHECK_FALSE(batch.startPlan.transient);
  CHECK_FALSE(batch.startPlan.natural);
  tap(E::CutType,1);
  CHECK(batch.startPlan.transient==1);
  CHECK(a.slice==sampleEncodeSlice(sliceModeEqual,8));
  tap(E::Transport,2);
  CHECK_FALSE(ph.evolve.enabled());
}
}

#include "tempo_fixture.h"
#include <thread>
namespace touch::rhythm_test {
TEST_CASE("Evolve Beat tempo worker reports measured pulse or an explicit manual correction") {
  std::atomic<bool> stop(false);
  for (int rate:{8000,44100,48000,96000,192000}) {
    tempo_fixture::Signal clip(rate,9,2);
    clip.pulses(86.4,.137);
    const auto result=beat::analyse(tempo::Input::copy(clip.s),stop);
    CHECK(result.state==beat::Suggested);
    CHECK(std::abs(int(result.milliBpm)-86400)<100);
    CHECK(std::abs(result.first/double(rate)-.137)<.005);
  }
  tempo_fixture::Signal silent(8000,3),shortClip(8000,1.3);
  CHECK(beat::analyse(tempo::Input::copy(silent.s),stop).state==beat::Unclear);
  CHECK(beat::analyse(tempo::Input::copy(shortClip.s),stop).state==beat::Short);
  tempo_fixture::Signal tempoChange(44100,12);
  tempoChange.pulses(120,.137,6);
  tempoChange.pulses(90,6.137,12);
  CHECK(beat::analyse(tempo::Input::copy(tempoChange.s),stop).state==beat::Variable);
  beat::Worker task;
  for (int k=0;k<3;++k) {
    auto& a=tempoChange.s;
    const auto sig=sampleMotion::onsetSource(a);
    BeatSource b{sig,0,0};
    beat::Draft d{beat::Working,false};
    task.start(a,0,0,sig);
    if (!k) task.cancel();
    if (k==1) a.data[301]=a.data[301]?0:1;
    if (k==2) { b.milliBpm=160000; d.state=beat::Manual; }
    for (int i=0;i<2000 && !task.finish(&a,b,d);++i)
      std::this_thread::sleep_for(std::chrono::milliseconds(1));
    CHECK_FALSE(task.busy());
    CHECK(b.milliBpm==(k==2?160000:0));
    CHECK(d.state==(k==2?beat::Manual:beat::Idle));
  }
}

TEST_CASE_FIXTURE(Editor,"Evolve Beat touch analysis, dragging, decimal entry, count and cancellation") {
  using E=EvolvePanel;
  auto& p=chipnomadState->project;
  auto& inst=p.instruments[0];
  getInstrumentFunctions(InstrumentType::Sample).init(&inst);
  auto& a=inst.chip.sample;
  tempo_fixture::Signal clip(8000,8);
  clip.pulses(120);
  a.channels=1; a.sampleRate=8000; a.frameCount=clip.s.frameCount;
  a.data=static_cast<int16_t*>(calloc(a.frameCount,sizeof(int16_t)));
  std::copy(clip.pcm.begin(),clip.pcm.end(),a.data);
  auto& ph=p.phrases[0];
  ph.rows[0].instrument=0;
  batch.mask=1;
  const auto original=p.tickRate;
  openBatch(int(BatchOp::evolve));
  auto tap=[&](int id,int c=0) {
    const int row=evolvePanel.rowFor(id);
    REQUIRE(row>=0);
    REQUIRE(c<evolvePanel.columns(row));
    evolveTap(row,c);
  };
  tap(E::Add); tap(E::Pick+E::Start); tap(E::CutScope,2); tap(E::CutType,2);
  REQUIRE(evolvePanel.size==15);
  CHECK(evolvePanel.rowFor(E::Transport)==14);
  CHECK(batch.startPlan.grid==4);
  CHECK(batch.startPlan.natural==1);
  tap(E::Apply);
  CHECK(commits==0);
  for (int i=0;i<1000 && !beatReady(false);++i) {
    beatTick();
    std::this_thread::sleep_for(std::chrono::milliseconds(1));
  }
  REQUIRE(beatReady(false));
  REQUIRE(batch.beatDraft[0].state==beat::Suggested);
  CHECK(std::abs(int(batch.beats[0].milliBpm)-120000)<100);
  auto graph=cutGraph();
  CHECK(graph.count==16);
  auto rail=waveArea(400);
  const Surface view{400,800,Page::batch,Dock::closed};
  int x=rail.left,y=view.y(evolvePanel.rowFor(E::CutGraph))+3;
  REQUIRE(cutContact(Contact::down,5,x,y,400,800));
  REQUIRE(cutContact(Contact::motion,5,x+rail.width/4,y,400,800));
  REQUIRE(cutContact(Contact::up,5,x+rail.width/4,y,400,800));
  CHECK(batch.beats[0].first==graph.beatOne+16000);
  CHECK(batch.startPlan.low==0);
  CHECK(batch.startPlan.high==1000000);
  tap(E::CutBeat,1);
  CHECK(evolvePanel.rowFor(E::Transport)==14);
  tap(E::CutAnchor);
  tap(E::CutKeys1,0); tap(E::CutKeys1,2); tap(E::CutKeys3,0);
  tap(E::CutEnter,1);
  CHECK(batch.beats[0].first==1096);
  tap(E::CutTempo);
  tap(E::CutKeys2,1);
  tap(E::CutEnter,0);
  tap(E::CutTempo);
  tap(E::CutKeys1,0);tap(E::CutKeys1,1);tap(E::CutKeys4,1);
  tap(E::CutKeys4,0);tap(E::CutKeys2,1);tap(E::CutEnter,1);
  CHECK(batch.beats[0].milliBpm==120500);
  tap(E::CutListen);
  CHECK(beatFirst==1096);
  CHECK(beatLast==1096+3983);
  tap(E::CutRatio,0);
  CHECK(beatLast==0);
  CHECK(batch.beats[0].milliBpm==60250);
  tap(E::CutRatio,2);
  CHECK(batch.beats[0].milliBpm==120500);
  tap(E::CutGridA,1);
  CHECK(batch.startPlan.grid==2);
  CHECK(cutGraph().count==31);
  CHECK(batch.evolveValues(true).beats[0].first==1096);
  tap(E::CutUnit,1);
  CHECK(batch.startPlan.natural==0);
  tap(E::CutUnit,3);
  CHECK(batch.startPlan.natural==1);
  CHECK(p.tickRate==original);
  tap(E::Transport,2);
  CHECK_FALSE(ph.evolve.enabled());
  CHECK(commits==0);
}

TEST_CASE_FIXTURE(Editor,"Evolve Beat touch setup on short samples, multiple instruments and dense waveform") {
  using E=EvolvePanel;
  auto& p=chipnomadState->project;
  auto& ph=p.phrases[0];
  for (int i=0;i<2;++i) {
    auto& inst=p.instruments[i];
    getInstrumentFunctions(InstrumentType::Sample).init(&inst);
    auto& a=inst.chip.sample;
    a.channels=1; a.sampleRate=8000; a.frameCount=i?8000:8000*180;
    a.data=static_cast<int16_t*>(calloc(a.frameCount,sizeof(int16_t)));
    ph.rows[i].instrument=i;
  }
  batch.mask=3;
  openBatch(int(BatchOp::evolve));
  auto tap=[&](int id,int c=0) {
    const int row=evolvePanel.rowFor(id);
    REQUIRE(row>=0);
    evolveTap(row,c);
  };
  tap(E::Add); tap(E::Pick+E::Start); tap(E::CutScope,2); tap(E::CutType,2);
  tap(E::CutBeat);tap(E::CutTempo);
  tap(E::CutKeys1,0);tap(E::CutKeys1,1);tap(E::CutKeys4,1);
  tap(E::CutEnter,1);
  tap(E::CutDone);
  auto graph=cutGraph();
  CHECK(beatGrid(cutSource()).count()==360);
  CHECK(graph.count<=128);
  CHECK(graph.count>100);
  CHECK_FALSE(beatReady(false));
  tap(E::Apply);
  CHECK(commits==0);
  CHECK(cutEditor.row==1);
  tap(E::CutBeat);tap(E::CutTempo);
  tap(E::CutKeys3,1);tap(E::CutKeys4,1);
  tap(E::CutEnter,1);
  tap(E::CutGridB,2);
  CHECK_FALSE(beatReady(false));
  tap(E::CutBeat);tap(E::CutGridA,2);
  REQUIRE(beatReady(false));
  tap(E::Apply);
  CHECK(commits==1);
  CHECK(ph.evolve.beats[0].milliBpm==120000);
  CHECK(ph.evolve.beats[1].milliBpm==80000);
  CHECK(ph.evolve.range.grid==4);
}
}

namespace touch::rhythm_test {
TEST_CASE_FIXTURE(Editor,"Evolve Beat retry distinguishes an estimate, absent pulse and manual entry") {
  using E=EvolvePanel;
  auto& p=chipnomadState->project;
  auto& inst=p.instruments[0];
  getInstrumentFunctions(InstrumentType::Sample).init(&inst);
  auto& a=inst.chip.sample;
  tempo_fixture::Signal clip(24000,14,2);
  clip.bed();
  clip.pulses(97,.08,14,900,.004);
  a.channels=2; a.sampleRate=24000; a.frameCount=clip.s.frameCount;
  a.data=static_cast<int16_t*>(calloc(clip.pcm.size(),sizeof(int16_t)));
  std::copy(clip.pcm.begin(),clip.pcm.end(),a.data);
  p.phrases[0].rows[0].instrument=0;
  batch.mask=1;
  const auto original=p.tickRate;
  openBatch(int(BatchOp::evolve));
  auto tap=[&](int id,int c=0) {
    const auto row=evolvePanel.rowFor(id);
    REQUIRE(row>=0);
    evolveTap(row,c);
  };
  auto finish=[&] {
    beatTick();
    for (int i=0;i<4000 && batch.beatDraft[0].pending();++i) {
      std::this_thread::sleep_for(std::chrono::milliseconds(1));
      beatTick();
    }
    REQUIRE_FALSE(batch.beatDraft[0].pending());
  };
  tap(E::Add); tap(E::Pick+E::Start); tap(E::CutScope,2); tap(E::CutType,2);
  tap(E::CutBeat);
  tap(E::CutRatio,1);
  CHECK(std::string(cutText(E::CutTempo,0))=="Analysing...");
  finish();
  REQUIRE(batch.beatDraft[0].state==beat::Estimate);
  CHECK(std::abs(int(batch.beats[0].milliBpm)-97000)<300);
  CHECK(std::string(cutText(E::CutTempo,0)).find("Estimate")!=std::string::npos);
  std::fill_n(a.data,clip.pcm.size(),0);
  tap(E::CutRatio,1);
  finish();
  REQUIRE_FALSE(beatReady(false));
  CHECK(std::string(cutText(E::CutBeatInfo,0))=="No pulse - tap BPM");
  tap(E::CutTempo); tap(E::CutKeys3,1); tap(E::CutKeys4,1); tap(E::CutEnter,1);
  tap(E::CutAnchor); tap(E::CutKeys2,1); tap(E::CutEnter,1);
  REQUIRE(batch.beats[0].first==120);
  tap(E::CutRatio,1);
  CHECK_FALSE(beatReady(false));
  finish();
  CHECK(beatReady(false));
  CHECK(batch.beats[0].milliBpm==80000);
  CHECK(batch.beats[0].first==120);
  CHECK(std::string(cutText(E::CutBeatInfo,0))=="No pulse - BPM kept");
  CHECK(p.tickRate==original);
  tap(E::Transport,2);
  CHECK_FALSE(p.phrases[0].evolve.enabled());
}
}

#include "touch_root.h"
#include "key_fixture.h"
namespace touch::rhythm_test {
static int screenSampleSettings,screenInstrument,musicSlot=-1;
static struct {
  bool home=false;
  int started=-1;
  bool active() const { return home; }
  bool choosingTool() const { return home; }
  void startBeat(const InstrumentSample&,const source::Result&,bool smart) { started=smart; }
} chop;
static void openSampleMusic(int beatMode=-1);
static bool projectModified;
static void silence() {}
static bool appHasProject() { return true; }
static bool recording() { return false; }
#include "touch_sample_music.inc"

struct MusicEditor: Editor {
  Project& project=chipnomadState->project;
  InstrumentSample& sample=project.instruments[0].chip.sample;
  MusicEditor() {
    currentScreen=&screenSampleSettings;
    source::library.reset();
    cInstrument=0;
    projectModified=false;
    auto& inst=project.instruments[0];
    getInstrumentFunctions(InstrumentType::Sample).init(&inst);
    tempo_fixture::Signal clip(8000,8);
    clip.pulses(120,.125);
    sample.channels=1; sample.sampleRate=8000; sample.frameCount=clip.s.frameCount;
    sample.data=static_cast<int16_t*>(calloc(sample.frameCount,sizeof(int16_t)));
    std::copy(clip.pcm.begin(),clip.pcm.end(),sample.data);
    sample.rootMidi=62;
    project.phrases[0].rows[0].instrument=0;
    batch.mask=1;
  }
  ~MusicEditor() {
    source::library.reset();
    closeSampleMusic();
    currentScreen=&screenPhrase;
  }
  void marker(uint32_t first=4000,uint32_t bpm=120000) {
    sample.trimFirst=4000;
    sample.trimLast=52000;
    sample.slice=8;
    sample.sliceBounds[1]=10000;
    sample.music={source::identity(sample),first,bpm,15};
    openSampleMusic();
    sampleMusicTap(4,0);
    REQUIRE(beatMarkerOpen);
    REQUIRE_FALSE(musicPad);
  }
  bool contact(Contact action,int x,unsigned now,int id=1,int y=350) {
    return beatMarkerContact(action,id,waveArea(400).left+x,y,400,800,now);
  }
  void finishScan() {
    for (int i=0;i<5000 && musicDetect;++i) {
      pollSampleMusic();
      std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }
    REQUIRE_FALSE(musicDetect);
    REQUIRE(sampleMusicCurrent());
  }
  void tap(int action,int c=0) {
    const int row=evolvePanel.rowFor(action);
    REQUIRE(row>=0);
    REQUIRE(c<evolvePanel.columns(row));
    evolveTap(row,c);
  }
};

TEST_CASE_FIXTURE(MusicEditor,"Beat Chop returns from setting tempo to the requested tool only on Apply") {
  chop.home=true;
  chop.started=-1;
  openSampleMusic(1);
  finishScan();
  sampleMusicTap(14,0);
  CHECK(chop.started==-1);
  openSampleMusic(1);
  sampleMusicTap(14,1);
  CHECK(chop.started==1);
  CHECK(sample.music.milliBpm>0);
  CHECK(musicSlot==-1);
  chop.home=false;
}

TEST_CASE_FIXTURE(MusicEditor,"Sample music two entry points, decimal values, Cancel and exact loop") {
  const float clock=project.tickRate;
  pollSampleMusic();
  openSampleMusic();
  finishScan();
  CHECK(std::abs(int(musicDraft.data.milliBpm)-120000)<100);
  CHECK_FALSE(sample.music.valid());
  CHECK_FALSE(projectModified);
  sampleMusicTap(3,0);
  sampleMusicTap(14,0);
  CHECK_FALSE(sample.music.valid());
  currentScreen=&screenInstrument;
  openSampleMusic();
  sampleMusicTap(6,1);
  CHECK(musicDraft.data.milliBpm==60000);
  sampleMusicTap(2,0);
  REQUIRE(musicPad);
  sampleMusicTap(7,1); sampleMusicTap(6,2); sampleMusicTap(8,0); sampleMusicTap(6,0);
  sampleMusicTap(10,1);
  CHECK(musicDraft.data.milliBpm==86400);
  sampleMusicTap(4,0);
  REQUIRE(beatMarkerOpen);
  sampleMusicTap(12,0);
  REQUIRE(musicPad);
  sampleMusicTap(5,0); sampleMusicTap(5,1); sampleMusicTap(6,1);
  sampleMusicTap(10,1);
  REQUIRE_FALSE(musicPad);
  CHECK(beatMarker.frame==1000);
  sampleMusicTap(14,1);
  CHECK(musicDraft.data.first==1000);
  sampleMusicTap(12,1);
  CHECK(beatFirst==1000);
  CHECK(beatLast==6556);
  sampleMusicTap(8,2); sampleMusicTap(10,1);
  CHECK(sampleMusicFocus(8,2));
  CHECK(sampleMusicFocus(10,1));
  sampleMusicTap(14,1);
  CHECK(projectModified);
  CHECK(sample.music.key==15);
  CHECK(sample.music.milliBpm==86400);
  CHECK(sample.music.first==1000);
  CHECK(sample.rootMidi==62);
  CHECK(project.tickRate==clock);
  CHECK(project.grooveSettings.pitchKey==EvolveKey{});
  CHECK(std::string(sampleMusicLabel(true))=="86.4 BPM\nDm");
  currentScreen=&screenSampleSettings;
  CHECK(std::string(sampleMusicLabel(false))=="86.4 BPM  Dm");
  projectModified=false;
  openSampleMusic();
  sampleMusicTap(14,1);
  CHECK_FALSE(projectModified);
  openSampleMusic();
  sampleMusicTap(3,1);
  finishScan();
  CHECK(std::abs(int(musicDraft.data.milliBpm)-120000)<100);
  sampleMusicTap(14,0);
  CHECK(sample.music.milliBpm==86400);
}

TEST_CASE_FIXTURE(MusicEditor,"Beat marker taps play from trim and keep the original until Apply") {
  const int w=waveArea(400).width;
  marker();
  CHECK(beatMarkerGraph().first==4000);
  CHECK(beatMarkerGraph().cursor==UINT32_MAX);
  CHECK(beatMarkerGraph().last==52000);
  CHECK(beatMarkerGraph().beatOne==4000);
  CHECK_FALSE(contact(Contact::down,w/2,80,1,1));
  CHECK_FALSE(contact(Contact::down,w/2,85,1,750));
  REQUIRE(contact(Contact::down,w/2,100));
  CHECK(beatLast==0);
  REQUIRE(contact(Contact::up,w/2,120));
  CHECK(beatMarkerGraph().beatOne==28000);
  CHECK(beatMarkerGraph().cursor==28001);
  CHECK(beatFirst==28000);
  CHECK(beatLast==32000);
  CHECK(musicDraft.data.first==4000);
  sampleMusicTap(14,0);
  CHECK_FALSE(beatMarkerOpen);
  CHECK(beatLast==0);
  CHECK(musicDraft.data.first==4000);
  sampleMusicTap(4,0);
  REQUIRE(contact(Contact::down,w/4,400));
  REQUIRE(contact(Contact::up,w/4,450));
  sampleMusicTap(14,1);
  CHECK(musicDraft.data.first==16000);
  CHECK(sample.music.first==4000);
  CHECK_FALSE(projectModified);
  sampleMusicTap(14,0);
  CHECK(sample.music.first==4000);
  CHECK_FALSE(projectModified);
  openSampleMusic(); sampleMusicTap(4,0);
  REQUIRE(contact(Contact::down,w/2,600));
  REQUIRE(contact(Contact::up,w/2,630));
  sampleMusicTap(14,1); sampleMusicTap(14,1);
  CHECK(projectModified);
  CHECK(sample.music.first==28000);
  CHECK(sample.music.key==15);
  CHECK(sample.music.milliBpm==120000);
  CHECK(sample.trimFirst==4000);
  CHECK(sample.trimLast==52000);
  CHECK(sample.sliceBounds[1]==10000);
  CHECK(sample.slice==8);
}
TEST_CASE_FIXTURE(MusicEditor,"Beat marker drag previews bounded probes and a final beat on release") {
  currentScreen=&screenInstrument;
  const int w=waveArea(400).width;
  marker();
  REQUIRE(contact(Contact::down,10,100));
  REQUIRE(contact(Contact::motion,10+w/4,240));
  CHECK(beatFirst==16000);
  CHECK(beatLast==16800);
  REQUIRE(contact(Contact::motion,10+w/2,260));
  CHECK(beatMarkerGraph().beatOne==28000);
  CHECK(beatFirst==16000);
  REQUIRE(contact(Contact::motion,10+w/2+1,380));
  CHECK(beatFirst>28000);
  CHECK(beatLast-beatFirst==800);
  REQUIRE(contact(Contact::up,10+w/2,410));
  CHECK(beatFirst==28000);
  CHECK(beatLast==32000);
  REQUIRE(contact(Contact::down,w/2,600));
  REQUIRE(contact(Contact::up,w+15,645));
  CHECK(beatFirst==51999);
  CHECK(beatLast==52000);
  sampleMusicTap(13,0);
  CHECK(beatMarker.frame==4000);
  CHECK(beatFirst==4000);
  CHECK(beatLast==8000);
}
TEST_CASE_FIXTURE(MusicEditor,"Beat marker pinch and pan never place, play or apply a beat") {
  const int w=waveArea(400).width;
  marker(16000);
  REQUIRE(contact(Contact::down,w/4,0));
  REQUIRE(contact(Contact::motion,w/4+10,140));
  CHECK(beatFirst>16000);
  REQUIRE(contact(Contact::down,w*3/4,150,2));
  CHECK(beatLast==0);
  REQUIRE(contact(Contact::motion,0,180));
  REQUIRE(contact(Contact::motion,w,190,2));
  REQUIRE(contact(Contact::up,0,250));
  REQUIRE(contact(Contact::motion,w-10,280,2));
  REQUIRE(contact(Contact::up,w,300,2));
  CHECK(beatLast==0);
  CHECK(beatMarker.frame==16000);
  CHECK(beatMarker.view.span()<48000);
  const auto left=beatMarker.view.first;
  REQUIRE(contact(Contact::down,w*3/4,400));
  REQUIRE(contact(Contact::motion,w/2,570));
  REQUIRE(contact(Contact::up,w/2,600));
  CHECK(beatMarker.view.first>left);
  CHECK(beatMarker.view.first>beatMarker.frame);
  CHECK(std::string(sampleMusicText(1,0)).front()=='<');
  CHECK(beatMarker.view.last<=52000);
  CHECK(beatMarker.frame==16000);
  CHECK(beatLast==0);
  sampleMusicTap(13,1);
  CHECK(beatFirst==16000);
  CHECK(beatMarker.view.first<=beatMarker.frame);
  CHECK(beatMarker.view.last>beatMarker.frame);
  sampleMusicTap(13,0);
  CHECK(beatMarkerGraph().first==4000);
  CHECK(beatMarkerGraph().beatOne==4000);
}
TEST_CASE_FIXTURE(MusicEditor,"Beat marker interrupt and stale source discard the gesture") {
  const int w=waveArea(400).width;
  marker();
  REQUIRE(contact(Contact::down,0,0));
  REQUIRE(contact(Contact::motion,w/2,151));
  CHECK(beatFirst==28000);
  cancelBeatContact();
  CHECK(beatLast==0);
  CHECK(beatMarker.frame==4000);
  CHECK_FALSE(contact(Contact::up,w/2,200));
  REQUIRE(contact(Contact::down,0,300));
  REQUIRE(contact(Contact::motion,w/2,500));
  sample.trimLast=51000;
  CHECK_FALSE(beatMarkerGraph().pcm);
  pollSampleMusic();
  CHECK(beatLast==0);
  CHECK_FALSE(beatMarkerOpen);
  CHECK(sample.music.first==4000);
}
TEST_CASE_FIXTURE(MusicEditor,"Beat marker manual offset and preview work with no source tempo") {
  marker(4000,0);
  sampleMusicTap(12,0);
  REQUIRE(musicPad);
  CHECK_FALSE(beatMarkerGraph().pcm);
  sampleMusicTap(5,0); sampleMusicTap(8,0); sampleMusicTap(6,1);
  sampleMusicTap(10,1);
  CHECK(beatMarker.frame==4012);
  CHECK(beatFirst==4012);
  CHECK(beatLast==8012);
  sampleMusicTap(12,0);
  for (int i=0;i<4;i++) sampleMusicTap(7,2);
  sampleMusicTap(10,1);
  CHECK(musicPad);
  sampleMusicTap(10,0);
  CHECK(beatMarkerOpen);
  CHECK(beatMarker.frame==4012);
  sampleMusicTap(14,1);
  sampleMusicTap(10,2);
  sampleMusicTap(14,1);
  CHECK(musicSlot==0);
  CHECK_FALSE(projectModified);
  sampleMusicTap(2,0);
  sampleMusicTap(7,1); sampleMusicTap(8,1); sampleMusicTap(10,1);
  sampleMusicTap(14,1);
  CHECK(sample.music.first==4012);
  CHECK(sample.music.milliBpm==80000);
}

TEST_CASE_FIXTURE(MusicEditor,"Sample music provides new Beat defaults but keeps local edits and timing") {
  using E=EvolvePanel;
  currentScreen=&screenPhrase;
  sample.music={source::identity(sample),441,86425,15};
  openBatch(int(BatchOp::evolve));
  tap(E::Add); tap(E::Pick+E::Start); tap(E::CutScope,2); tap(E::CutType,2);
  beatTick();
  REQUIRE(beatReady(false));
  CHECK(batch.beats[0].milliBpm==86425);
  CHECK(batch.beats[0].first==441);
  tap(E::Apply);
  REQUIRE(commits==1);
  sample.music.milliBpm=160000;
  sample.music.first=80;
  openBatch(int(BatchOp::evolve));
  beatTick();
  CHECK(batch.beats[0].milliBpm==86425);
  CHECK(batch.beats[0].first==441);
  int x=0;
  while (x<400 && evolveHit(E::Start,x,400,800)!=EvolveHit::Name) ++x;
  REQUIRE(evolveNameGesture(E::Start,x,x,400,800,true,false));
  tap(E::CutScope,2); tap(E::CutBeat);
  tap(E::CutDone,1);
  CHECK(batch.beats[0].milliBpm==160000);
  CHECK(batch.beats[0].first==80);
  tap(E::Transport,2);
  CHECK(project.phrases[0].evolve.beats[0].milliBpm==86425);
  CHECK(sample.music.milliBpm==160000);
}

TEST_CASE_FIXTURE(MusicEditor,"Sample music pitch uses a source key only on request, preserving project and root") {
  using E=EvolvePanel;
  currentScreen=&screenPhrase;
  sample.music={source::identity(sample),0,0,15};
  openBatch(int(BatchOp::evolve));
  tap(E::Add); tap(E::Pick+E::Pitch); tap(E::PitchKey);
  CHECK_FALSE(batch.localKey);
  tap(E::SourceKey);
  CHECK(batch.localKey);
  CHECK(batch.phraseKey==EvolveKey{2,EvolveKey::Minor,0});
  CHECK(project.grooveSettings.pitchKey==EvolveKey{});
  tap(E::Apply);
  CHECK(project.phrases[0].evolve.ownKey);
  CHECK(project.phrases[0].evolve.pitchKey==EvolveKey{2,EvolveKey::Minor,0});
  CHECK(sample.rootMidi==62);
}

TEST_CASE_FIXTURE(MusicEditor,"Sample music rejects a stale result and survives chop edits") {
  source::Library scans;
  scans.request(0,sample);
  sample.data[111]^=123;
  for (int i=0;i<3000 && scans.working(0,source::identity(sample));++i) {
    CHECK_FALSE(scans.poll(project));
    std::this_thread::sleep_for(std::chrono::milliseconds(1));
  }
  CHECK(scans.get(0,sample).pulse==beat::Idle);
  sample.music={source::identity(sample),10,97225,22};
  sample.slice=8;
  sample.sliceBounds[1]=500;
  CHECK(scans.get(0,sample).saved);
  openSampleMusic();
  sample.trimFirst=32; sample.trimLast=500;
  CHECK_FALSE(scans.get(0,sample).saved);
  pollSampleMusic();
  CHECK(musicSlot==-1);
  openSampleMusic();
  finishScan();
  CHECK(musicDraft.pulse==beat::Short);
  CHECK(!musicDraft.data.key);
}

TEST_CASE("Sample music keeps both major and minor candidates and uses the strongest suggestion") {
  for (int id=1;id<=24;++id) CHECK(source::keyCode(source::keyOf(id))==unsigned(id));
  CHECK(source::keyCode(EvolveKey{})==0);
  key_fixture::PCM audio;
  const std::atomic<bool> stop(false);
  for (int id:{0,2,12,14}) {
    audio.fill(id);
    auto keys=music::detect(music::Input::copy(audio.s),stop);
    REQUIRE(keys.count>=2);
    CHECK(keys.choices[0].scale==EvolveKey::Major);
    CHECK(keys.choices[1].scale==EvolveKey::Minor);
    CHECK(source::keyCode(keys.choices[keys.preferred])==unsigned(id+1));
  }
}
}

namespace touch::rhythm_test {
TEST_CASE_FIXTURE(EvolveEditor,"Evolve editor commits the preview timeline only on Apply") {
  auto& status=chipnomadState->uiPlaybackStatus;
  status.transportPlaying=1;
  status.evolve[0]={1,50,false,192};
  batchTap(12,1);
  batchTap(12,1);
  batchTap(14,2);
  CHECK(appliedEvolve==-1);
  openBatch(int(BatchOp::evolve));
  rhythmControl(3).set(50);
  batchTap(12,1);
  batchTap(12,1);
  batchTap(13,0);
  CHECK(appliedEvolve==0);
}

TEST_CASE_FIXTURE(EvolveEditor,"Evolve inherited hits correct the counter, Protect and explanation without changing priority") {
  using E=EvolvePanel;
  auto& ph=chipnomadState->project.phrases[0];
  ph.rows[3].note=48;
  ph.rows[3].instrument=EMPTY_VALUE_8;
  auto& status=chipnomadState->uiPlaybackStatus;
  status.transportPlaying=1;
  status.evolve[0]={1,100,false,384};
  batch.protectedRows=batch.activityRows;
  batch.protectedRows^=StepMask::single(2);
  CHECK(evolvePlaying(status)==8);
  CHECK(std::string(activityHint())=="03 plays for next hit");
  CHECK(std::string(activityText(E::ActivityDirection,0))=="Thin 8>8");
  REQUIRE(evolveNameGesture(E::Activity,140,140,400,800,true,false));
  evolveTap(evolvePanel.rowFor(E::Protect),0);
  REQUIRE(evolvePanel.protectOpen);
  CHECK(std::string(activityText(E::ProtectGrid,2))=="03");
  ph.rows[3].instrument=0;
  CHECK(evolvePlaying(status)==7);
  CHECK(std::string(activityText(E::ProtectGrid,2))=="03x");
}

TEST_CASE_FIXTURE(EvolveEditor,"Evolve Activity details audition six modes, Build, protection and cancel or commit") {
  using E=EvolvePanel;
  auto tap=[](int id,int c=0) {
    const int row=evolvePanel.rowFor(id);
    REQUIRE(row>=0);
    evolveTap(row,c);
  };
  auto& ph=chipnomadState->project.phrases[0];
  auto& status=chipnomadState->uiPlaybackStatus;
  REQUIRE(evolveNameGesture(E::Activity,140,140,400,800,true,false));
  CHECK(std::string(activityText(E::ActivityDirection,0))=="Thin 8>2");
  CHECK(std::string(activityText(E::ActivityDirection,1))=="Build 2>8");
  for (int mode=0;mode<6;++mode) {
    tap(mode<2 ? E::Order:E::ActivityModes,mode<2 ? mode:mode-2);
    CHECK(hear().phrase.evolve.activityMode==mode);
    CHECK_FALSE(ph.evolve.activity);
  }
  tap(E::ActivityDirection,1);
  CHECK(hear().phrase.evolve.buildActivity);
  status.transportPlaying=1;
  status.evolve[0]={1,0,false,0};
  CHECK(evolvePlaying(status)==2);
  tap(E::Protect);
  REQUIRE(evolvePanel.protectOpen);
  CHECK(std::string(activityText(E::ProtectGrid,1))=="--");
  tap(E::ProtectGrid,1);
  CHECK_FALSE(rhythmDirty);
  tap(E::ProtectGrid,0);
  tap(E::ProtectGrid+2,0);
  CHECK(batch.protectedCount()==2);
  CHECK(activityFocus(E::ProtectGrid+2,0));
  CHECK(std::string(activityText(E::ProtectGrid,0))=="01*");
  CHECK(std::string(activityText(E::ProtectGrid,2))=="03x");
  tap(E::ProtectGrid,2);
  CHECK(evolvePlaying(status)==3);
  auto draft=hear().phrase.evolve;
  CHECK(draft.protectedHit(2));
  status.evolve[0].ticks=384;
  CHECK(evolvePlaying(status)==8);
  tap(E::ProtectDone,1);
  CHECK_FALSE(evolvePanel.protectOpen);
  tap(E::Transport,2);
  CHECK_FALSE(ph.evolve.enabled());
  CHECK(commits==0);
  openBatch(int(BatchOp::evolve));
  tap(E::Add); tap(E::Pick+E::Activity);
  CHECK(batch.activityOrder()==EvolveSettings::Weakest);
  CHECK_FALSE(batch.buildActivity);
  CHECK_FALSE(batch.protectedCount());
  tap(E::Order,1);
  CHECK(batch.activityOrder()==EvolveSettings::Weakest);
  tap(E::ActivityModes,2);
  tap(E::ActivityDirection,1);
  tap(E::Protect);
  tap(E::ProtectGrid,0);
  tap(E::ProtectBack);
  tap(E::Apply);
  REQUIRE(commits==1);
  CHECK(ph.evolve.activityMode==EvolveSettings::RestWander);
  CHECK(ph.evolve.buildActivity);
  CHECK(ph.evolve.protectedHit(0));
  openBatch(int(BatchOp::evolve));
  CHECK(originalBatch());
  REQUIRE(evolveNameGesture(E::Activity,140,140,400,800,true,false));
  tap(E::Protect); tap(E::ProtectDone,0);
  CHECK_FALSE(originalBatch());
  tap(E::ProtectBack); tap(E::Transport,2);
  CHECK(ph.evolve.protectedHit(0));
  CHECK(commits==1);
}

TEST_CASE_FIXTURE(EvolveEditor,"Evolve Activity Protect scrolls through 128 steps and taps never leak from a drag") {
  using E=EvolvePanel;
  cancelBatch();
  auto& ph=chipnomadState->project.phrases[0];
  ph.length=128;
  tools=Dock::selection;
  batch.mask={};
  for (int i=0;i<128;++i) {
    ph.rows[i].instrument=0;
    batch.mask|=StepMask::single(i);
  }
  openBatch(int(BatchOp::evolve));
  rhythmControl(E::Activity).set(50);
  evolvePanel.detail=E::Activity;
  layoutEvolve();
  evolveTap(evolvePanel.rowFor(E::Protect),0);
  REQUIRE(evolvePanel.protectOpen);
  for (int w:{320,390,591,1080}) {
    Surface grid{w,w*2,Page::batch};
    int r=evolvePanel.rowFor(E::ProtectLast);
    REQUIRE(r>0);
    const auto box=grid.bounds(r,3);
    const int x=(box.left+box.right)/2,y=(box.top+box.bottom)/2;
    auto contact=[&](Contact event,int py){ REQUIRE(protectContact(event,1,x,py,w,2*w)); };
    evolvePanel.protectTop=0;
    contact(Contact::down,y);
    contact(Contact::motion,grid.y(2));
    CHECK(evolvePanel.protectTop>0);
    contact(Contact::up,y);
    CHECK_FALSE(batch.protectedCount());
    for (int i=0;i<3;++i) evolveTap(evolvePanel.rowFor(E::ProtectRange),2);
    REQUIRE(evolvePanel.protectTop==24);
    contact(Contact::down,y); contact(Contact::up,y);
    CHECK(batch.protectedRows.has(127));
    CHECK(std::string(activityText(E::ProtectLast,3))=="128*");
    contact(Contact::down,y); contact(Contact::up,y);
    CHECK_FALSE(batch.protectedCount());
  }
}
}

namespace touch::rhythm_test {
TEST_CASE_FIXTURE(Editor,"Fill touch editor offers a single donor, bounded levels, live edits, Cancel and Apply") {
  using E=EvolvePanel;
  auto& p=chipnomadState->project;
  auto& ph=p.phrases[0];
  phraseClear(&ph);
  auto& inst=p.instruments[0];
  getInstrumentFunctions(InstrumentType::Sample).init(&inst);
  auto& sample=inst.chip.sample;
  sample.frameCount=64; sample.sampleRate=8000;
  sample.data=static_cast<int16_t*>(calloc(64,sizeof(int16_t)));
  ph.rows[0].note=48; ph.rows[0].instrument=0; ph.rows[0].volume=100;
  auto tap=[](int id,int c=0) {
    const int row=evolvePanel.rowFor(id);
    REQUIRE(row>=0);
    evolveTap(row,c);
  };
  auto open=[] {
    tools=Dock::selection;
    batch.mask=StepMask(255);
    openBatch(int(BatchOp::evolve));
    REQUIRE(evolveMenu);
  };
  open();
  CHECK(batch.fillPlan.count==7);
  tap(E::Add); tap(E::Pick+E::Activity);
  REQUIRE(batch.filling());
  CHECK(batch.fillGoal()==1);
  CHECK(evolvePanel.rowFor(E::Order)<0);
  CHECK(evolvePanel.rowFor(E::ActivityModes)<0);
  CHECK(evolvePanel.rowFor(E::Protect)<0);
  CHECK(activityFocus(E::ActivityDirection,2));
  for (int w:{320,390,591,1080}) {
    Surface panel{w,w*2,Page::batch};
    int row=evolvePanel.rowFor(E::ActivityDirection);
    REQUIRE(row>=0);
    CHECK(evolvePanel.columns(row)==3);
    CHECK(panel.hit(w*5/6,panel.y(row)+1)==100+8*row+2);
    CHECK(evolvePanel.action(evolvePanel.size-1)==E::Transport);
    bool dragging=false;
    const auto rail=waveArea(w);
    REQUIRE(adjustEvolve(evolvePanel.rowFor(E::Activity),rail.left+rail.width-1,
                         rail.left+rail.width-1,w,2*w,true,dragging));
    CHECK(batch.fillExtra==7);
  }
  rhythmControl(E::GhostLow).set(67);
  CHECK(batch.ghostHigh==67);
  rhythmControl(E::GhostHigh).set(27);
  CHECK(batch.ghostLow==27);
  auto draft=hear().phrase.evolve;
  CHECK(draft.fill.low==27);
  CHECK(draft.fill.range==StepMask(255));
  CHECK(draft.fill.extra==7);
  CHECK_FALSE(ph.evolve.enabled());
  tap(E::Ghost);
  CHECK_FALSE(hear().phrase.evolve.fill.ghost);
  CHECK(evolvePanel.rowFor(E::GhostLow)<0);
  tap(E::Transport,2);
  CHECK_FALSE(commits);
  open();
  tap(E::Add); tap(E::Pick+E::Activity);
  rhythmControl(E::Activity).set(3);
  tap(E::Apply);
  REQUIRE(commits==1);
  CHECK(ph.evolve.fill.extra==3);
  CHECK(ph.evolve.fill.range==StepMask(255));
  tools=Dock::menu;
  openBatch(int(BatchOp::evolve));
  CHECK(originalBatch());
  CHECK(batch.fillPlan.count==7);
  rhythmControl(E::Activity).set(0);
  CHECK_FALSE(batch.evolveOn());
  tap(E::Apply);
  CHECK_FALSE(ph.evolve.enabled());
  CHECK_FALSE(ph.evolve.fill.extra);
}

TEST_CASE_FIXTURE(Editor,"Fill keeps Thin, Build and Protect independent and reopens high chops") {
  using E=EvolvePanel;
  auto& p=chipnomadState->project;
  auto& ph=p.phrases[0];
  phraseClear(&ph);
  auto& inst=p.instruments[0];
  getInstrumentFunctions(InstrumentType::Sample).init(&inst);
  auto& sample=inst.chip.sample;
  sample.frameCount=8192; sample.sampleRate=48000;
  sample.data=static_cast<int16_t*>(calloc(8192,sizeof(int16_t)));
  for (int i=0;i<16;i+=4) {
    ph.rows[i].note=48; ph.rows[i].instrument=0; ph.rows[i].volume=100;
  }
  tools=Dock::menu;
  openBatch(int(BatchOp::evolve));
  rhythmControl(5).set(75);
  auto tap=[](int id,int c=0) {
    const int row=evolvePanel.rowFor(id);
    REQUIRE(row>=0);
    evolveTap(row,c);
  };
  evolvePanel.detail=E::Activity;
  layoutEvolve();
  tap(E::Protect); tap(E::ProtectGrid); tap(E::ProtectDone,1);
  tap(E::ActivityDirection,2);
  REQUIRE(batch.filling());
  CHECK(batch.fillGoal()==4);
  CHECK(hear().phrase.evolve.protectedHit(0));
  CHECK(std::string(batchText(E::Info,0))=="Repeat  4 > 8 hits");
  tap(E::ActivityDirection,1);
  CHECK(batch.buildActivity);
  CHECK_FALSE(batch.filling());
  CHECK(batch.evolveActivity==75);
  CHECK(batch.protectedCount()==1);
  tap(E::ActivityDirection,2);
  tap(E::Apply);
  REQUIRE(ph.evolve.filling());
  REQUIRE(ph.evolve.protectedHit(0));
  phraseClear(&ph);
  sample.slice=sampleEncodeSlice(sliceModeEqual,128);
  ph.rows[0].note=48; ph.rows[0].volume=100; ph.rows[0].instrument=0;
  ph.rows[0].fx[1]={fxSLI,128};
  tools=Dock::menu;
  openBatch(int(BatchOp::evolve));
  REQUIRE(batch.evolveReachable==0);
  tap(E::Add); tap(E::Pick+E::Activity);
  REQUIRE(batch.filling());
  tap(E::Apply);
  CHECK(ph.evolve.selected(0));
  CHECK(ph.evolve.fill.extra==1);
  openBatch(int(BatchOp::evolve));
  CHECK(originalBatch());
}
}

namespace touch::rhythm_test {
namespace {
struct ExistingEditor:Editor {
  using E=EvolvePanel;
  Project& p=chipnomadState->project;
  Phrase& ph=p.phrases[0];
  ExistingEditor() {
    phraseClear(&ph);
    auto& inst=p.instruments[0];
    getInstrumentFunctions(InstrumentType::Sample).init(&inst);
    auto& sample=inst.chip.sample;
    sample.frameCount=8192; sample.sampleRate=48000;
    sample.data=static_cast<int16_t*>(calloc(8192,sizeof(int16_t)));
    for (int i=0;i<16;i+=4) {
      auto& row=ph.rows[i];
      row.note=48+(i/4)%3; row.instrument=0; row.volume=100;
    }
  }
  void open(bool selection=false) {
    tools=selection ? Dock::selection:Dock::menu;
    openBatch(int(BatchOp::evolve));
    REQUIRE(evolveMenu);
  }
  void tap(int id,int c=0) {
    const int row=evolvePanel.rowFor(id);
    REQUIRE(row>=0);
    evolveTap(row,c);
  }
  void fill() {
    tap(E::Add);tap(E::Pick+E::Activity);tap(E::ActivityDirection,2);
    REQUIRE(batch.filling());
  }
  void details() {
    evolvePanel.detail=E::Activity;
    layoutEvolve();
  }
};
}
TEST_CASE_FIXTURE(ExistingEditor,"Existing source row is direct, preserves Remove and switches without committing") {
  open(); fill();
  REQUIRE(batch.firstExisting==1);
  CHECK(!batch.fillExisting);
  const int row=evolvePanel.rowFor(E::FillSource);
  REQUIRE(row>=0);
  REQUIRE(evolvePanel.columns(row)==4);
  CHECK(evolvePanel.rowFor(E::Help)<0);
  CHECK(std::string(evolveCell(row,0))=="Repeat");
  CHECK(std::string(evolveCell(row,1))=="Existing");
  CHECK(std::string(evolveCell(row,2))=="Scale");
  CHECK(std::string(evolveCell(row,3))=="Remove");
  for (int w:{320,390,591,1080}) {
    Surface panel{w,2*w,Page::batch};
    for (int c=0;c<4;c++) {
      const int x=panel.x(row,c),end=panel.x(row,c+1);
      CHECK(end-x>=48);
      CHECK(panel.hit((x+end)/2,panel.y(row)+1)==100+8*row+c);
    }
  }
  tap(E::FillSource,1);
  CHECK(activityFocus(E::FillSource,1));
  CHECK(!activityFocus(E::FillSource,0));
  CHECK(hear().phrase.evolve.fill.existing==1);
  CHECK(std::string(batchText(E::Info,0))=="Existing  4 > 8 hits");
  CHECK_FALSE(ph.evolve.enabled());
  tap(E::ActivityDirection,0);
  CHECK_FALSE(hear().phrase.evolve.fill.existing);
  tap(E::ActivityDirection,2);
  CHECK(hear().phrase.evolve.fill.existing);
  tap(E::Ghost);
  CHECK_FALSE(hear().phrase.evolve.fill.ghost);
  tap(E::Transport,2);
  CHECK(!commits);
  CHECK_FALSE(ph.evolve.enabled());
  open(); fill();
  CHECK(!batch.fillExisting);
  tap(E::FillSource,1);
  tap(E::Apply);
  REQUIRE(commits==1);
  REQUIRE(ph.evolve.fill.existing==1);
  CHECK(ph.rows[2].note==EMPTY_VALUE_8);
  open();
  CHECK(originalBatch());
  details();
  tap(E::FillSource,0);
  CHECK_FALSE(originalBatch());
  CHECK(!hear().phrase.evolve.fill.existing);
  tap(E::FillSource,1);
  CHECK(originalBatch());
  tap(E::FillSource,3);
  CHECK(!batch.evolveOn());
  tap(E::Apply);
  CHECK(!ph.evolve.enabled());
  CHECK(!ph.evolve.fill.existing);
}
TEST_CASE_FIXTURE(ExistingEditor,"Existing marks only the selected steps and retains saved fallback") {
  batch.mask=StepMask(255);
  open(true);fill();
  tap(E::FillSource,1);
  tap(E::Apply);
  REQUIRE(ph.evolve.fill.range==StepMask(255));
  REQUIRE(ph.evolve.fill.existing);
  ph.rows[4].note=48;
  open(); details();
  CHECK(batch.firstExisting==0);
  CHECK(batch.fillExisting);
  CHECK(std::string(batchText(E::Info,0))=="Repeat only");
  tap(E::FillSource,0);
  tap(E::Apply);
  REQUIRE(ph.evolve.filling());
  REQUIRE_FALSE(ph.evolve.fill.existing);
  open();details();
  REQUIRE(evolvePanel.rowFor(E::FillSource)>=0);
  CHECK(std::string(evolveCell(evolvePanel.rowFor(E::FillSource),2))=="Scale");
  CHECK(evolvePanel.rowFor(E::Mutation)<0);
  tap(E::Transport,2);
  ph.rows[4].note=49;
  open(); details();
  tap(E::FillSource,1);
  for (int frozen:{0,1}) for (int ghost:{0,1}) {
    batch.evolveFrozen=frozen;
    batch.ghostNotes=ghost;
    layoutEvolve();
    CHECK(evolvePanel.size<=Surface::count);
    CHECK(evolvePanel.rowFor(E::FillSource)>=0);
    CHECK(evolvePanel.rowFor(E::Apply)>=0);
    CHECK(evolvePanel.action(evolvePanel.size-1)==E::Transport);
  }
}
}

namespace touch::rhythm_test {
namespace {
TEST_CASE_FIXTURE(ExistingEditor,"Mutation editor starts off, uses the Existing detail and applies one draft") {
  open(); fill();
  CHECK(evolvePanel.rowFor(E::Mutation)<0);
  tap(E::FillSource,1);
  REQUIRE(evolvePanel.rowFor(E::Mutation)>=0);
  CHECK(!batch.mutationHits);
  CHECK_FALSE(hear().phrase.evolve.fill.mutation);
  tap(E::Mutation);
  REQUIRE(evolvePanel.mutationOpen);
  const auto initial=hear().phrase.evolve;
  CHECK(initial.fill.mutation==1);
  CHECK(initial.fill.every==2);
  CHECK(initial.fill.returnPercent==50);
  CHECK_FALSE(ph.evolve.enabled());
  CHECK(std::string(activityText(E::MutationAmount,0))=="Amount  1 of 4");
  CHECK(std::string(activityText(E::MutationHint,0))=="Back 1 in 3 turns");
  CHECK(evolvePanel.rowFor(E::Ghost)<0);
  for(int id:{E::MutationAmount,E::MutationEvery,E::MutationReturn}) {
    const int row=evolvePanel.rowFor(id);
    REQUIRE(row>=0);
    for(int w:{320,390,591,1080}) {
      bool dragging=false;
      const auto rail=waveArea(w);
      int left=rail.left,right=rail.left+rail.width-1;
      REQUIRE(adjustEvolve(row,left,left,w,2*w,true,dragging));
      CHECK(rhythmControl(id).value()==rhythmControl(id).low);
      REQUIRE(adjustEvolve(row,left,right,w,2*w,true,dragging));
      CHECK(rhythmControl(id).value()==rhythmControl(id).high);
    }
  }
  auto latest=hear().phrase.evolve;
  CHECK(latest.fill.mutation==4);
  CHECK(latest.fill.every==8);
  CHECK(latest.fill.returnPercent==100);
  CHECK(!commits);
  tap(E::MutationBack);
  CHECK_FALSE(evolvePanel.mutationOpen);
  REQUIRE(evolvePanel.rowFor(E::Ghost)>=0);
  tap(E::Ghost);
  tap(E::FillSource,0);
  CHECK_FALSE(hear().phrase.evolve.fill.mutation);
  tap(E::FillSource,1);
  CHECK(hear().phrase.evolve.fill.mutation==4);
  tap(E::Apply);
  REQUIRE(commits==1);
  CHECK(ph.evolve.fill.mutation==4);
  CHECK_FALSE(ph.evolve.fill.ghost);
  open(); details();
  CHECK(originalBatch());
  tap(E::Mutation);
  CHECK(originalBatch());
  rhythmControl(E::MutationEvery).set(1);
  CHECK_FALSE(originalBatch());
  tap(E::Transport,2);
  CHECK(ph.evolve.fill.every==8);
  open();details();tap(E::Mutation);tap(E::MutationBack,1);
  CHECK(!batch.mutationHits);
  tap(E::Apply);
  CHECK(ph.evolve.fill.existing);
  CHECK(!ph.evolve.fill.mutation);
  CHECK(!ph.evolve.fill.every);
  CHECK(!ph.evolve.fill.returnPercent);
}

TEST_CASE_FIXTURE(ExistingEditor,"Mutation shows only useful controls and preserves the footer at capacity") {
  open();fill();tap(E::FillSource,1);tap(E::Mutation);
  for(int frozen:{0,1}) for(int ghost:{0,1}) for(int expanded:{0,1}) {
    batch.evolveFrozen=frozen;
    batch.evolveFrozenTick=frozen ? 576:0;
    batch.ghostNotes=ghost;
    evolvePanel.mutationOpen=expanded;
    layoutEvolve();
    CHECK(evolvePanel.size<=Surface::count);
    CHECK(evolvePanel.action(evolvePanel.size-1)==E::Transport);
    CHECK(evolvePanel.rowFor(E::Apply)>=0);
    CHECK(evolvePanel.rowFor(E::Switches)>=0);
    CHECK(evolvePanel.rowFor(E::FillSource)>=0);
    if(frozen) CHECK(evolvePanel.rowFor(E::Save)>=0);
  }
  tap(E::Transport,2);
  ph.rows[8].note=48;
  open();fill();tap(E::FillSource,1);tap(E::Mutation);
  CHECK(evolvePanel.rowFor(E::MutationReturn)<0);
  CHECK(std::string(activityText(E::MutationHint,0))=="Two sounds alternate");
  rhythmControl(E::Activity).set(1);
  CHECK(batch.mutationCount()==1);
  CHECK(!rhythmControl(E::MutationAmount).field);
  tap(E::Apply);
  ph.rows[4].note=48;
  open();details();
  REQUIRE(batch.mutationHits==1);
  CHECK(batch.mutationCount()==0);
  tap(E::Mutation);
  CHECK(evolvePanel.rowFor(E::MutationAmount)<0);
  CHECK(std::string(activityText(E::MutationHint,0))=="No alternate sounds");
  tap(E::MutationBack,1);
  CHECK(evolvePanel.rowFor(E::Mutation)<0);
  CHECK(!hear().phrase.evolve.fill.mutation);
  tap(E::Transport,2);
  CHECK(ph.evolve.fill.mutation==1);
}
}
}

namespace touch::rhythm_test {
namespace {
TEST_CASE_FIXTURE(ExistingEditor,"Scale Fill chooses a phrase key without enabling Pitch and keeps changes in the draft") {
  for (int i=4;i<16;i+=4) ph.rows[i].note=48;
  auto& sample=p.instruments[0].chip.sample;
  sample.rootMidi=45;
  p.grooveSettings.pitchKey={};
  open();fill();
  REQUIRE(!batch.firstExisting);
  tap(E::FillSource,2);
  REQUIRE(batch.scaling());
  CHECK(!batch.fillExisting);
  CHECK(!batch.mutationHits);
  CHECK(batch.scaleRange==5);
  CHECK(activityFocus(E::ScaleRange,1));
  CHECK(std::string(scaleHint())=="Choose a scale");
  tap(E::PitchKey);
  CHECK(std::string(pitchKeyText(E::KeyBack,0))=="< Scale");
  tap(E::KeyScope,1);
  tap(E::RootB,3);
  tap(E::ScalesB,0);
  tap(E::KeyBack);
  CHECK(!batch.evolvePitch);
  REQUIRE(batch.mutationCount()==4);
  const auto audition=hear();
  CHECK(audition.phrase.evolve.ownKey==1);
  CHECK(audition.phrase.evolve.pitchMode==0);
  CHECK(audition.phrase.evolve.pitchKey.root==9);
  CHECK(audition.phrase.evolve.pitchKey.scale==EvolveKey::Minor);
  CHECK(audition.groove.pitchKey==EvolveKey{});
  CHECK(!ph.evolve.enabled());
  for (int c=0;c<4;c++) {
    tap(E::ScaleRange,c);
    CHECK(hear().phrase.evolve.fill.scaleRange==scaleRanges[c]);
    CHECK(evolvePanel.action(evolvePanel.size-1)==E::Transport);
    CHECK(evolvePanel.rowFor(E::Apply)>=0);
  }
  tap(E::ScaleMotion,1);
  CHECK(hear().phrase.evolve.fill.scaleWide);
  tap(E::Mutation);
  REQUIRE(evolvePanel.mutationOpen);
  CHECK(hear().phrase.evolve.fill.mutation==1);
  tap(E::MutationBack);
  tap(E::ScaleBack);
  tap(E::Ghost);
  CHECK(!hear().phrase.evolve.fill.ghost);
  tap(E::Apply);
  REQUIRE(ph.evolve.fill.scaleRange==12);
  CHECK(ph.evolve.fill.mutation==1);
  CHECK(!ph.evolve.pitchCents);
  CHECK(p.grooveSettings.pitchKey==EvolveKey{});
  open();details();
  CHECK(originalBatch());
  tap(E::FillSource,2);
  tap(E::PitchKey);
  tap(E::Inherit);
  tap(E::RootA,3);
  tap(E::ScalesA,2);
  CHECK(hear().groove.pitchKey.scale==EvolveKey::Major);
  tap(E::Transport,2);
  CHECK(p.grooveSettings.pitchKey==EvolveKey{});
  CHECK(ph.evolve.ownKey);
  open();details();tap(E::FillSource,2);
  tap(E::PitchKey);tap(E::Inherit);tap(E::ScalesA,2);tap(E::Apply);
  CHECK(!ph.evolve.ownKey);
  CHECK(p.grooveSettings.pitchKey.scale==EvolveKey::Major);
}
TEST_CASE_FIXTURE(ExistingEditor,"Connect in Scale shows both anchors and explains Near without changing written notes") {
  p.instruments[0].chip.sample.rootMidi=45;
  ph.rows[4].note=51;ph.rows[8].note=48;ph.rows[12].note=55;
  p.grooveSettings.pitchKey={9,EvolveKey::Minor,0};
  open();fill();tap(E::FillSource,2);
  REQUIRE(evolvePanel.columns(evolvePanel.rowFor(E::ScaleMotion))==4);
  CHECK(std::string(activityText(E::ScaleMotion,3))=="Connect");
  tap(E::ScaleMotion,3);
  CHECK(activityFocus(E::ScaleMotion,3));
  CHECK_FALSE(activityFocus(E::ScaleMotion,0));
  CHECK(hear().phrase.evolve.fill.scaleConnect);
  CHECK_FALSE(ph.evolve.enabled());
  CHECK(evolvePanel.rowFor(E::Mutation)<0);
  tap(E::Progress,1);
  REQUIRE(evolvePanel.stepsOpen);
  CHECK(std::string(fillSteps[2].sound)=="B2");
  CHECK(std::string(fillSteps[2].from)=="01>05");
  CHECK(std::string(fillSteps[2].why).find("Pass to C3")!=std::string::npos);
  CHECK(std::string(fillSteps[6].why).find("Pass to A2")!=std::string::npos);
  CHECK(std::string(fillSteps[10].why).find("Toward E3")!=std::string::npos);
  CHECK(std::string(fillSteps[14].why).find("Near: no target")!=std::string::npos);
  tap(E::StepsBack);tap(E::Apply);
  REQUIRE(ph.evolve.fill.scaleConnect);
  CHECK(evolveFill::blank(ph.rows[2]));
  open();details();tap(E::FillSource,2);
  CHECK(activityFocus(E::ScaleMotion,3));
  tap(E::ScaleMotion,2);
  CHECK(hear().phrase.evolve.fill.scaleRelative);
  CHECK_FALSE(batch.scaleConnect);
  tap(E::ScaleMotion,3);
  CHECK_FALSE(hear().phrase.evolve.fill.scaleRelative);
  tap(E::ScaleMotion,0);tap(E::Mutation);tap(E::MutationBack);
  tap(E::ScaleMotion,3);
  CHECK_FALSE(batch.scaleConnect);
  CHECK(hear().phrase.evolve.fill.mutation==1);
  tap(E::Transport,2);
  CHECK(ph.evolve.fill.scaleConnect);
  CHECK_FALSE(ph.evolve.fill.mutation);
}
TEST_CASE_FIXTURE(ExistingEditor,"Scale Fill Relative keeps the control surface reachable from one explicit chop") {
  auto& a=p.instruments[0].chip.sample;
  a.slice=sampleEncodeSlice(sliceModeEqual,128);
  phraseClear(&ph);ph.rows[0].note=48;ph.rows[0].volume=100;ph.rows[0].instrument=0;
  ph.rows[0].fx[1]={fxSLI,128};
  p.grooveSettings.pitchKey={0,EvolveKey::Major,0};
  open();tap(E::Add);tap(E::Pick+E::Activity);
  tap(E::FillSource,2);
  CHECK(!batch.scalePlan.count);
  CHECK(std::string(scaleHint()).find("Relative")!=std::string::npos);
  tap(E::Apply);
  CHECK(!ph.evolve.enabled());
  tap(E::ScaleMotion,2);
  CHECK(batch.scalePlan.count==15);
  CHECK(batch.mutationCount()==1);
  CHECK(hear().phrase.evolve.fill.scaleRelative);
  for(bool freeze:{false,true}) for(bool ghost:{false,true}) for(bool settings:{false,true}) {
    batch.evolveFrozen=freeze;batch.ghostNotes=ghost;
    evolvePanel.scaleOpen=settings;layoutEvolve();
    REQUIRE(evolvePanel.action(evolvePanel.size-1)==E::Transport);
    REQUIRE(evolvePanel.rowFor(E::Apply)>=0);
    if(freeze) CHECK(evolvePanel.rowFor(E::Save)>=0);
    if(!settings) continue;
    for(int w:{320,390,591,1080}) {
      Surface surface{w,w*2,Page::batch};
      for(int action:{E::ScaleRange,E::ScaleMotion,E::FillSource}) {
        int row=evolvePanel.rowFor(action);
        REQUIRE(row>=0);
        for(int c=0;c<evolvePanel.columns(row);++c) {
          auto start=surface.x(row,c),end=surface.x(row,c+1);
          CHECK(end-start>=48);
          CHECK(surface.hit((start+end)/2,surface.y(row)+1)==100+8*row+c);
        }
      }
    }
  }
  tap(E::Transport,2);
}
}
}

namespace touch::rhythm_test {
TEST_CASE_FIXTURE(Editor,"Print to Phrase captures an uncommitted draft without altering a shared original") {
  using E=EvolvePanel;
  auto& p=chipnomadState->project;
  projectFree(&p);
  projectInitTouchSong(&p);
  p.viewMode=ViewMode::classic;
  p.tickRate=32;
  p.song[0][0]=p.song[1][0]=0;
  chainClear(&p.chains[0]);
  p.chains[0].rows[0].phrase=0;
  p.chains[0].rows[1].phrase=1;
  auto& ph=p.phrases[0];
  phraseClear(&ph);
  auto& inst=p.instruments[0];
  getInstrumentFunctions(InstrumentType::Sample).init(&inst);
  inst.volume=160;
  auto& sample=inst.chip.sample;
  sample.frameCount=720; sample.channels=1; sample.sampleRate=8000;
  sample.data=static_cast<int16_t*>(calloc(720,sizeof(int16_t)));
  for (int i:{0,2}) { ph.rows[i].instrument=0; ph.rows[i].note=48; ph.rows[i].volume=100; }
  chipnomadInitChips(chipnomadState,8000,nullptr);
  openBatch(int(BatchOp::evolve));
  REQUIRE(evolveMenu);
  rhythmControl(E::Velocity).set(100);
  layoutEvolve();
  auto tap=[](int action,int c=0) {
    const auto r=evolvePanel.rowFor(action);
    REQUIRE(r>=0);
    evolveTap(r,c);
  };
  tap(E::Print);
  REQUIRE(evolvePanel.printing);
  CHECK(evolvePanel.columns(evolvePanel.rowFor(E::PrintBars))==4);
  tap(E::PrintStop);
  CHECK_FALSE(evolvePanel.printing);
  CHECK(commits==0);
  tap(E::Print);
  tap(E::PrintBars,2);
  REQUIRE(evolvePanel.printBars==4);
  RhythmPreview edit(p,0,0,batch,false);
  REQUIRE(chipnomadQueueRhythmPreview(chipnomadState,0,edit.phrase,edit.groove));
  printTick();
  float audio[500];
  for (int tick=0;tick<400;++tick) chipnomadRender(chipnomadState,audio,250);
  printTick();
  REQUIRE(evolvePanel.printStatus==PhrasePrint::Ready);
  CHECK(commits==0);
  CHECK(p.song[0][0]==0);
  tap(E::PrintUse);
  CHECK(commits==1);
  CHECK_FALSE(evolveMenu);
  CHECK_FALSE(ph.evolve.enabled());
  CHECK(ph.steps()==16);
  CHECK(p.song[1][0]==0);
  CHECK(p.chains[0].rows[0].phrase==0);
  REQUIRE(p.song[0][0]!=0);
  const auto& chain=p.chains[p.song[0][0]];
  CHECK(chain.rows[1].phrase==1);
  const auto& copy=p.phrases[chain.rows[0].phrase];
  CHECK(copy.steps()==64);
  CHECK_FALSE(copy.evolve.enabled());
  CHECK(copy.rows[50].instrument==0);
  CHECK((copy.rows[48].hasTrim() || copy.rows[50].hasTrim()));
}
}

#include "touch_step_editor.h"
namespace touch::rhythm_test {
static StepEditor steps;
static EvolveMarks evolveMarks;
static int stepField,stepTop,stepPreviews;
static int soundForTap(const PhraseRow& row) { return tapInstrument(chipnomadState->project,row,0,-1); }
static bool touchTapNote(PhraseRow& row,int inst) { return writeTapNote(row,chipnomadState->project,inst,48); }
static void auditionNote(const PhraseRow&,int) { ++stepPreviews; }
static constexpr int MESSAGE_TIME_ERROR=1;
static void touchSelectStep(int row,int) { step=row; }
static bool touchCommitSteps(int id,const Phrase& preview) {
  ++commits;
  chipnomadState->project.phrases[id]=preview;
  return true;
}
#include "touch_step_editor.inc"

TEST_CASE_FIXTURE(Editor,"Step Editor keeps exact sub-tick offsets and changes speed without reinterpreting input") {
  auto& p=chipnomadState->project;
  p.tickRate=32;
  auto& inst=p.instruments[0];
  getInstrumentFunctions(InstrumentType::Sample).init(&inst);
  auto& sample=inst.chip.sample;
  sample.frameCount=720; sample.channels=1; sample.sampleRate=8000;
  sample.data=static_cast<int16_t*>(calloc(720,sizeof(int16_t)));
  auto& row=p.phrases[0].rows[2];
  row.instrument=0;
  row.dynamics.micros=-12500;
  row.dynamics.wideTiming=1;
  REQUIRE(beginSteps(StepMask::single(2),false));
  REQUIRE(steps.fine);
  steps.ticks=true;
  CHECK(std::string(stepCell(stepFirstRail,2))=="~-0.40 t");
  steps.choose(StepEditor::Milliseconds);
  stepTap(stepFirstRail,2);
  stepTap(9,0);
  REQUIRE(tools==Dock::stepPad);
  PlaybackTrackState slow{};
  slow.mode=PlaybackMode::song;
  slow.speedRatio=p.signedTrackSpeed ? 1:10;
  refreshStepClock(&slow);
  CHECK(tools==Dock::stepEdit);
  CHECK(steps.ticks);
  CHECK(std::string(stepCell(1,0)).find("timing inactive")!=std::string::npos);
  CHECK(std::string(stepCell(stepFirstRail,2)).find("stored")!=std::string::npos);
  CHECK_FALSE(steps.changed(p));
  stepTap(stepFirstRail+1,2);
  stepTap(9,1);
  refreshStepClock(nullptr);
  REQUIRE(steps.fine);
  REQUIRE(tools==Dock::stepPad);
  stepTap(13,1);
  CHECK(visibleStep(2).volume==2);
  CHECK(noteShift(2)==-12500);
  closeSteps(false);
  CHECK(row.volume==80);
  CHECK(row.dynamics.micros==-12500);
}

TEST_CASE_FIXTURE(Editor,"Step Editor restores only committed or previously heard edits") {
  auto& p=chipnomadState->project;
  for (int i=0;i<10;++i) {
    REQUIRE(beginSteps(StepMask::single(8),false));
    stepTap(13,1);
  }
  CHECK(refreshes==0);
  REQUIRE(beginSteps(StepMask::single(8),false));
  steps.published(p); // Play or an unrelated project update, draft is identical
  steps.set(p,StepEditor::Velocity,49);
  closeSteps(false); // preview not accepted
  CHECK(refreshes==0);
  REQUIRE(beginSteps(StepMask::single(8),false));
  steps.set(p,StepEditor::Velocity,49);
  steps.published(p);
  steps.set(p,StepEditor::Velocity,80);
  REQUIRE_FALSE(steps.changed(p));
  closeSteps(false);
  CHECK(refreshes==1);
  CHECK(commits==0);
  REQUIRE(beginSteps(StepMask::single(8),false));
  steps.set(p,StepEditor::Velocity,54);
  closeSteps(true);
  CHECK(refreshes==2);
  CHECK(commits==1);
  CHECK(p.phrases[0].rows[8].volume==54);
  REQUIRE(beginSteps(StepMask::single(8),false));
  closeSteps(true);
  CHECK(refreshes==2);
}

TEST_CASE_FIXTURE(Editor,"Step Editor keypad, labels, switch row, Cancel, Done and contextual tools") {
  auto& p=chipnomadState->project;
  p.tickRate=32;
  tools=Dock::closed;
  REQUIRE(beginSteps(StepMask::single(8),false));
  CHECK(tools==Dock::stepEdit);
  CHECK(stepTop==5);
  CHECK(std::string(stepCell(stepFirstRail,2))=="+0 ticks");
  CHECK(stepTap(stepFirstRail,2));
  REQUIRE(tools==Dock::stepPad);
  stepTap(12,0);
  stepTap(10,2);
  stepTap(13,1);
  CHECK(tools==Dock::stepPad);
  stepTap(12,3);
  stepTap(9,1);
  stepTap(13,1);
  CHECK(tools==Dock::stepEdit);
  CHECK(noteShift(8)==-62500);
  CHECK(stepTap(3,0));
  CHECK(step==5);
  CHECK(noteShift(8)==-62500);
  stepTap(stepFirstRail+1,2);
  stepTap(10,0);
  stepTap(9,2);
  stepTap(13,1);
  CHECK(visibleStep(5).volume==43);
  CHECK(p.phrases[0].rows[5].volume==80);
  CHECK(stepTap(13,0));
  CHECK(commits==0);
  CHECK(noteShift(8)==0);
  tools=Dock::selection;
  REQUIRE(beginSteps(5,true));
  Surface layout{360,800,Page::phrase,Dock::stepEdit};
  auto rail=layout.bounds(stepFirstRail+1,1);
  for (auto event:{Contact::down,Contact::up}) REQUIRE(stepContact(event,1,rail.right-1,rail.top+3,360,800,100));
  CHECK(stepThumb(1)==255);
  CHECK(visibleStep(0).volume==127);
  CHECK(visibleStep(1).volume==80);
  CHECK(visibleStep(2).volume==127);
  for (unsigned time:{200,290}) for (auto event:{Contact::down,Contact::up})
    REQUIRE(stepContact(event,1,20,rail.top+3,360,800,time));
  stepTap(13,2);
  CHECK(commits==1);
  CHECK(p.phrases[0].rows[2].volume==100);
  REQUIRE(beginSteps(StepMask::single(5),false));
  stepTap(13,1);
  CHECK(tools==Dock::step);
  CHECK_FALSE(steps.active());
  tools=Dock::closed;
  CHECK(swipeStep(2,75,360,false));
  CHECK(noteShift(2)==31250);
  cancelSwipe();
  CHECK(noteShift(2)==0);
  CHECK(swipeStep(2,-75,360,true));
  CHECK(noteShift(2)==-31250);
  CHECK(commits==2);
}
}

namespace touch::rhythm_test {
namespace {
TEST_CASE_FIXTURE(ExistingEditor,"Fill Steps keeps the draft intact and shows Target, Existing and Frozen donors") {
  for (int i=0;i<16;i+=4) ph.rows[i].note=48+i/4;
  auto& s=p.instruments[0].chip.sample;
  sampleSliceInitEven(&s,sliceModeEqual,4);
  const Phrase original=ph;
  open(); fill();
  batch.ghostLow=batch.ghostHigh=40;
  batch.evolveDuration=batch.evolveRecovery=0;
  REQUIRE(evolvePanel.stepsLink);
  REQUIRE(std::string(evolveCell(evolvePanel.rowFor(E::Progress),1))=="Steps >");
  const auto before=hear().phrase.evolve;
  tap(E::Progress,1);
  REQUIRE(evolvePanel.stepsOpen);
  CHECK(evolvePanel.stepsSelected==2);
  CHECK(std::string(fillHeading)=="< Fill  Target  +4/4");
  CHECK(std::string(fillSteps[2].from)=="01");
  CHECK(std::string(fillSteps[2].sound)=="Chop 1");
  CHECK(std::string(fillSteps[2].detail)=="Gap 1/4  Ghost 40%");
  CHECK(std::string(fillSteps[0].from)=="Own");
  CHECK_FALSE(fillSteps[0].extra);
  tap(E::StepsFirst+1,2);
  CHECK(evolvePanel.stepsSelected==1);
  tap(E::StepsBack);
  CHECK_FALSE(evolvePanel.stepsOpen);
  CHECK(batch.evolveValues(true).fill==before.fill);
  CHECK_FALSE(rhythmDirty);
  CHECK(refreshes==0);
  CHECK(commits==0);
  tap(E::FillSource,1);
  tap(E::Mutation);
  batch.mutationSpeed=0;
  (void)hear();
  tap(E::Progress,1);
  CHECK(evolvePanel.stepsSelected==1);
  CHECK(std::string(fillSteps[2].from)=="05");
  CHECK(std::string(fillSteps[2].sound)=="Chop 2");
  tap(E::StepsBack);
  REQUIRE(evolvePanel.mutationOpen);
  batch.evolveFrozen=true;
  batch.evolveFrozenTick=192;
  layoutEvolve();
  tap(E::Progress,1);
  CHECK(std::string(fillHeading)=="< Fill  Frozen  +4/4");
  CHECK(std::string(fillSteps[2].from)=="13");
  CHECK(std::string(fillSteps[2].sound)=="Chop 4");
  CHECK(std::string(fillSteps[2].why).find("Mutation")!=std::string::npos);
  Phrase copy;
  REQUIRE(renderFrozenPhrase(p,0,batch.evolveValues(true),copy));
  for (int i=0;i<16;++i) {
    if (i%4==0) continue;
    CHECK(fillSteps[i].extra==(copy.rows[i].note!=EMPTY_VALUE_8));
    if (fillSteps[i].extra) CHECK(std::string(fillSteps[i].sound)=="Chop "+std::to_string(1+chosenChop(copy.rows[i],4)));
  }
  tap(E::StepsBack);
  CHECK(!rhythmDirty);
  CHECK(std::memcmp(&ph,&original,sizeof(Phrase))==0);
  CHECK(refreshes==0);
  CHECK(commits==0);
  tap(E::Transport,2);
  CHECK(commits==0);
}
TEST_CASE_FIXTURE(ExistingEditor,"Fill Steps reflects scale context, blocked places and inactive steps") {
  for (int i=0;i<16;i+=4) ph.rows[i].note=48;
  auto& s=p.instruments[0].chip.sample;
  s.rootMidi=45;
  p.grooveSettings.pitchKey={9,EvolveKey::Minor,0};
  open();fill();tap(E::FillSource,2);
  tap(E::Progress,1);
  CHECK(std::string(fillSteps[0].sound)=="A2");
  CHECK(std::string(fillSteps[2].sound)=="G2");
  CHECK(std::string(fillSteps[2].why).find("-200 ct")!=std::string::npos);
  tap(E::StepsBack);
  CHECK(evolvePanel.scaleOpen);
  batch.evolveFrozen=true;
  batch.evolveDuration=0;
  batch.evolveFrozenTick=48;
  layoutEvolve();
  tap(E::Progress,1);
  CHECK(std::string(fillHeading)=="< Fill  Frozen  +2/4");
  CHECK(std::string(fillSteps[6].why)=="07  Waiting");
  tap(E::StepsBack);
  batch.evolveBypass=true;
  tap(E::Progress,1);
  CHECK(std::string(fillSteps[2].why)=="03  Fill bypassed");
  tap(E::StepsBack); tap(E::Transport,2);
  s.rootMidi=0;
  open();fill();tap(E::FillSource,2);tap(E::Progress,1);
  CHECK(std::string(fillSteps[2].why)=="03  Needs Root Note");
  tap(E::StepsBack);
  tap(E::ScaleMotion,2);
  tap(E::Progress,1);
  CHECK(std::string(fillSteps[2].why).find("Relative")!=std::string::npos);
  tap(E::StepsBack); tap(E::Transport,2);
  ph.rows[2].timing=1;
  ph.cycle=7;
  batch.mask=0xfffe;
  open(true);fill();tap(E::Progress,1);
  CHECK(std::string(fillSteps[0].why)=="01  Outside selection");
  CHECK(std::string(fillSteps[2].why)=="03  Row has timing");
  CHECK(std::string(fillSteps[3].why)=="04  No earlier source");
  CHECK(std::string(fillSteps[8].why)=="09  Outside Cycle");
  tap(E::StepsBack); tap(E::Apply);
  CHECK(commits==1);
  CHECK(ph.rows[2].timing==1);
  CHECK(ph.evolve.filling());
}
TEST_CASE_FIXTURE(ExistingEditor,"Fill Steps follows transposition, keeps the ordinary Activity panel and returns from Scale") {
  for (int i=0;i<16;i+=4) ph.rows[i].note=48;
  auto& inst=p.instruments[0];
  inst.transposeEnabled=1;
  inst.chip.sample.rootMidi=45;
  p.grooveSettings.pitchKey={9,EvolveKey::Minor,0};
  p.song[0][0]=0;
  p.chains[0].rows[0].transpose=12;
  p.patterns[0].bars[0].transpose=12;
  open();tap(E::Add);tap(E::Pick+E::Activity);
  CHECK_FALSE(evolvePanel.stepsLink);
  CHECK(evolvePanel.columns(evolvePanel.rowFor(E::Progress))==1);
  tap(E::ActivityDirection,2);
  tap(E::FillSource,2);
  tap(E::Progress,1);
  CHECK(std::string(fillSteps[0].sound)=="A3");
  CHECK(std::string(fillSteps[2].sound)=="G3");
  tap(E::StepsBack);tap(E::ScaleBack);tap(E::ActivityDirection,0);
  CHECK_FALSE(evolvePanel.stepsLink);
  CHECK_FALSE(evolvePanel.stepsOpen);
  CHECK(evolvePanel.rowFor(E::Protect)>=0);
}
TEST_CASE_FIXTURE(ExistingEditor,"Fill Steps scrolls 128 steps without changing notes, handles high chops and resizes") {
  ph.length=128;
  auto& s=p.instruments[0].chip.sample;
  sampleSliceInitEven(&s,sliceModeEqual,128);
  ph.rows[0].fx[1]={fxSLI,128};
  open();fill();(void)hear();
  waveMetrics.store((40u<<16)|48);
  for (const int height:{568,640,720,800}) {
    updateGridSize(height);
    Surface grid{320,height,Page::batch};
    int pos=evolvePanel.rowFor(E::Progress);
    CHECK(grid.hit(310,grid.y(pos)+2)==100+8*pos+1);
    tap(E::Progress,1);
    CHECK(std::string(fillSteps[0].sound)=="Chop 128");
    REQUIRE(evolvePanel.stepsCount==128);
    REQUIRE(evolvePanel.size<=E::capacity);
    CHECK(evolvePanel.action(evolvePanel.size-1)==E::StepsPlay);
    for (int r=0;r<evolvePanel.size;++r) {
      CHECK(grid.y(r+1)-grid.y(r)>=48);
      for (int c=0;c<evolvePanel.columns(r);++c) {
        const auto bounds=grid.bounds(r,c);
        CHECK(bounds.right-bounds.left>=48);
        CHECK(grid.hit(bounds.left+1,bounds.top+1)==100+r*8+c);
        REQUIRE(evolveCell(r,c)!=nullptr);
      }
    }
    const int selected=evolvePanel.stepsSelected;
    const int bottom=grid.y(evolvePanel.rowFor(E::StepsRange))-5;
    for (int j=0;j<40 && evolvePanel.stepsTop<evolvePanel.stepsLimit();++j) {
      REQUIRE(protectContact(Contact::down,2,128,bottom,320,height));
      REQUIRE(protectContact(Contact::motion,2,128,0,320,height));
      REQUIRE(protectContact(Contact::up,2,128,0,320,height));
      CHECK(evolvePanel.stepsSelected==selected);
    }
    REQUIRE(evolvePanel.stepsTop==evolvePanel.stepsLimit());
    CHECK(evolvePanel.listedStep(evolvePanel.rowFor(E::StepsRange)-1)==127);
    CHECK(evolvePanel.listedStep(evolvePanel.rowFor(E::StepsRange))==-1);
    for (auto event:{Contact::down,Contact::up}) REQUIRE(protectContact(event,3,200,bottom,320,height));
    CHECK(evolvePanel.stepsSelected==127);
    tap(E::StepsBack);
    CHECK_FALSE(rhythmDirty);
    CHECK_FALSE(commits);
    CHECK_FALSE(refreshes);
  }
  waveMetrics.store(0);
  updateGridSize(800);
}
}
}

namespace touch::rhythm_test {
namespace {
TEST_CASE_FIXTURE(ExistingEditor,"Euclid touch previews the exact grid, manual turns and Current without committing") {
  for (int i:{4,8,12}) ph.rows[i]=ph.rows[1];
  auto original=ph;
  open();fill();
  rhythmControl(E::Activity).set(4);
  const auto current=hear().phrase.evolve;
  REQUIRE(current.fill.rhythm==0);
  CHECK(std::string(activityText(E::Ghost,1))=="Rhythm >");
  tap(E::Ghost,1);
  CHECK_FALSE(rhythmDirty);
  CHECK(activityFocus(E::RhythmMode,0));
  CHECK(evolvePanel.rowFor(E::Rotation)<0);
  tap(E::RhythmMode,1);
  CHECK(hear().phrase.evolve.fill.rhythm==1);
  CHECK(std::string(activityText(E::Rotation,0))=="Rotation  Auto 0");
  CHECK(std::string(activityText(E::RhythmResult,0))=="5 of 16  Exact");
  tap(E::Progress,1);
  CHECK(std::string(fillGrid)=="Exact R0");
  for (int i=0;i<16;++i) CHECK(fillSteps[i].extra==bool(i && (i*5)%16<5));
  CHECK(std::string(fillSteps[7].from)=="01");
  CHECK(std::string(fillSteps[7].detail).find("Order 1/4")==0);
  tap(E::StepsBack);
  CHECK(evolvePanel.rhythmOpen);
  rhythmControl(E::Rotation).set(1);
  CHECK(hear().phrase.evolve.fill.rhythm==3);
  tap(E::Progress,1);
  CHECK(std::string(fillGrid)=="Adapted R1");
  for (int i:{8,5,11,14}) CHECK(fillSteps[i].extra);
  CHECK_FALSE(fillSteps[0].extra);
  tap(E::StepsBack);
  tap(E::RhythmMode,0);
  CHECK(hear().phrase.evolve.fill==current.fill);
  tap(E::RhythmMode,1);
  rhythmControl(E::Activity).set(2);
  const auto after=hear().phrase.evolve;
  evolveFill::Plan same;
  same.prepareFor(p,ph,after);
  CHECK(!std::memcmp(batch.repeatPlan.rank,same.rank,sizeof(same.rank)));
  tap(E::Transport,2);
  CHECK(!commits);
  CHECK(!std::memcmp(&original,&ph,sizeof(ph)));
}

TEST_CASE_FIXTURE(ExistingEditor,"Euclid touch keeps existing donors, Ghost, Scale, Mutation, Steps and footer reachable") {
  p.instruments[0].chip.sample.rootMidi=45;
  p.grooveSettings.pitchKey={9,EvolveKey::Minor,0};
  open();fill();tap(E::FillSource,1);
  rhythmControl(E::Activity).set(1);
  tap(E::Ghost,1);tap(E::RhythmMode,1);
  CHECK(std::string(activityText(E::RhythmResult,0))=="5 of 16  Adapted");
  tap(E::Progress,1);
  CHECK(fillSteps[10].extra);
  CHECK(std::string(fillSteps[10].from)!="09");
  tap(E::StepsBack);
  tap(E::RhythmBack);
  REQUIRE(batch.ghostNotes);
  CHECK(std::string(activityText(E::Ghost,1))=="Euclid >");
  tap(E::Mutation);
  CHECK(evolvePanel.mutationOpen);
  tap(E::MutationBack);
  tap(E::Ghost,1);
  tap(E::FillSource,2);
  CHECK_FALSE(evolvePanel.rhythmOpen);
  tap(E::ScaleBack);
  CHECK(batch.scaling());
  tap(E::Ghost,1);
  tap(E::Progress,1);
  CHECK(fillSteps[10].extra);
  tap(E::StepsBack);
  for (bool frozen:{false,true}) for (bool detail:{false,true}) {
    batch.evolveFrozen=frozen;
    batch.evolveFrozenTick=frozen ? 96:0;
    evolvePanel.rhythmOpen=detail;
    layoutEvolve();
    REQUIRE(evolvePanel.action(evolvePanel.size-1)==E::Transport);
    CHECK(evolvePanel.rowFor(E::Apply)>=0);
    CHECK(evolvePanel.rowFor(E::Progress)>=0);
    CHECK(evolvePanel.rowFor(E::Switches)>=0);
    if (frozen) CHECK(evolvePanel.rowFor(E::Save)>=0);
  }
  tap(E::Apply);
  REQUIRE(ph.evolve.fill.rhythm==1);
  CHECK(commits==1);
  open();details();
  CHECK(originalBatch());
  tap(E::Ghost,1);
  rhythmControl(E::Rotation).set(0);
  CHECK_FALSE(originalBatch());
  tap(E::Transport,2);
  CHECK(ph.evolve.fill.rhythm==1);
}

TEST_CASE_FIXTURE(ExistingEditor,"Euclid touch reaches both edges of the rail, wraps to Cycle and removes cleanly") {
  ph.length=128;
  open();fill();
  for (int w:{320,390,591,1080}) {
    Surface panel{w,2*w,Page::batch};
    int row=evolvePanel.rowFor(E::Ghost);
    REQUIRE(row>=0);
    REQUIRE(evolvePanel.columns(row)==2);
    CHECK(panel.hit(3*w/4,panel.y(row)+1)==100+8*row+1);
    tap(E::Ghost,1);
    tap(E::RhythmMode,1);
    const auto rail=waveArea(w);
    bool dragging=false;
    for (int x:{rail.left+rail.width-1,rail.left}) {
      REQUIRE(adjustEvolve(evolvePanel.rowFor(E::Rotation),x,x,w,2*w,true,dragging));
      CHECK(batch.rotation==(x==rail.left ? -1:127));
    }
    tap(E::RhythmBack);
  }
  tap(E::Ghost,1);
  rhythmControl(E::Rotation).set(127);
  tap(E::Apply);
  CHECK(ph.evolve.fill.rhythm==129);
  ph.cycle=7;
  open();details();tap(E::Ghost,1);
  CHECK(rhythmControl(E::Rotation).value()==1);
  CHECK(batch.repeatPlan.grid.turn==1);
  CHECK(hear().phrase.evolve.fill.rhythm==129);
  tap(E::FillSource,3);
  CHECK_FALSE(batch.euclid);
  CHECK_FALSE(evolvePanel.rhythmOpen);
  tap(E::Apply);
  CHECK_FALSE(ph.evolve.filling());
  CHECK(ph.evolve.fill.rhythm==0);
}
}
}

namespace touch::rhythm_test {
namespace {
TEST_CASE_FIXTURE(ExistingEditor,"Accent opens inline, explains no contrast and keeps classic modes and Cancel") {
  open();tap(E::Add);tap(E::Pick+E::Velocity);
  CHECK(evolvePanel.columns(evolvePanel.rowFor(E::Motion))==4);
  CHECK(std::string(evolveCell(evolvePanel.rowFor(E::Accent),0))=="Accent >");
  tap(E::Accent);
  CHECK(batch.evolveVelocity==50);
  CHECK(hear().phrase.evolve.velocityMode==EvolveSettings::AccentBeat);
  CHECK(std::string(evolveHint(E::Velocity))=="No contrast");
  for (int w:{320,390,591,1080}) {
    Surface panel{w,2*w,Page::batch};
    int row=evolvePanel.rowFor(E::Accent);
    REQUIRE(evolvePanel.columns(row)==3);
    for (int c=0;c<3;c++) {
      auto cell=panel.bounds(row,c);
      CHECK(panel.hit((cell.left+cell.right)/2,cell.top+2)==100+8*row+c);
      tap(E::Accent,c);
      CHECK(hear().phrase.evolve.velocityMode==4+c);
      CHECK(evolvePanel.action(evolvePanel.size-1)==E::Transport);
    }
  }
  CHECK(std::string(evolveHint(E::Velocity))=="01 07 13");
  tap(E::Apply);
  REQUIRE(ph.evolve.velocityMode==EvolveSettings::AccentGroups);
  open();
  REQUIRE(originalBatch());
  CHECK(evolvePanel.rowFor(E::Accent)<0);
  evolvePanel.detail=E::Velocity;
  layoutEvolve();
  for (int c=0;c<4;++c) {
    tap(E::Motion,c);
    CHECK(hear().phrase.evolve.velocityMode==(c+1)%4);
    CHECK_FALSE(evolvePanel.accent);
  }
  tap(E::Transport,2);
  CHECK(ph.evolve.velocityMode==EvolveSettings::AccentGroups);
  CHECK(commits==1);
}

TEST_CASE_FIXTURE(ExistingEditor,"Accent and Euclid share Steps without changing sources, targets or the draft") {
  for (int i:{4,8,12}) ph.rows[i]=ph.rows[1];
  open();fill();
  tap(E::Ghost,1);tap(E::RhythmMode,1);tap(E::RhythmBack);
  rhythmControl(E::Activity).set(4);
  batch.ghostNotes=true;batch.ghostLow=batch.ghostHigh=40;
  tap(E::Add);tap(E::Pick+E::Velocity);tap(E::Accent);tap(E::Accent,1);
  REQUIRE(evolvePanel.contrast);
  details();tap(E::Progress,1);
  CHECK(std::string(fillSteps[0].detail).find("-6.0 dB")!=std::string::npos);
  CHECK(std::string(fillSteps[10].from)=="01");
  CHECK(std::string(fillSteps[10].detail).find("0.0 dB  40%")!=std::string::npos);
  CHECK(std::string(fillSteps[7].detail).find("-6.0 dB  20%")!=std::string::npos);
  tap(E::StepsBack);tap(E::Apply);
  REQUIRE(ph.evolve.velocityMode==EvolveSettings::AccentOffbeat);
  CHECK(ph.evolve.fill.rhythm==FillSettings::Auto);
  CHECK(ph.rows[10].note==EMPTY_VALUE_8);
}
}
}

namespace touch::rhythm_test {
namespace {
TEST_CASE_FIXTURE(ExistingEditor,"Suggest rhythm compares three placements and commits the heard selection only once") {
  ph.rows[8]=ph.rows[12]=ph.rows[1];
  ph.rows[4].timing=-2;
  batch.range(0,15);
  openBatch(int(BatchOp::fill));
  CHECK(std::string(batchText(10,1))=="Suggest rhythm >");
  batchTap(10,1);
  REQUIRE(suggestMenu);
  auto& s=batch.suggestion;
  CHECK(s.amount==3);
  REQUIRE(s.has(0));
  REQUIRE(s.has(1));
  REQUIRE(s.has(2));
  auto even=hear();
  CHECK(s.added()==StepMask((1<<7)|(1<<10)|(1<<13)));
  CHECK(even.phrase.rows[7].note==48);
  CHECK(even.phrase.rows[4].timing==-2);
  CHECK(ph.rows[7].note==EMPTY_VALUE_8);
  batchTap(5,0);
  auto push=hear();
  CHECK(push.phrase.rows[7].note==48);
  CHECK(push.phrase.rows[11].note==48);
  batchTap(6,0);
  auto answer=hear();
  CHECK(s.added()==StepMask((1<<8)|(1<<12)|(1<<14)));
  CHECK(answer.phrase.rows[8].note==48);
  batchTap(7,0);
  CHECK_FALSE(s.added());
  CHECK(hear().phrase.rows[8].note==EMPTY_VALUE_8);
  batchTap(13,0); CHECK(commits==0);
  batchTap(6,0);
  batchTap(13,0);
  CHECK(commits==1); CHECK_FALSE(suggestMenu); CHECK_FALSE(batchOpen);
  CHECK(!std::memcmp(ph.rows,answer.phrase.rows,sizeof(ph.rows)));
}

TEST_CASE_FIXTURE(ExistingEditor,"Suggest rhythm keeps manual controls and rejects stale or cancelled drafts") {
  batch.range(0,15);
  batch.fill=6;batch.interval=9;batch.pulses=3;
  openBatch(int(BatchOp::fill));
  batchTap(10,1);
  REQUIRE(suggestMenu);
  rhythmControl(3).set(5);
  CHECK(batch.suggestion.amount==5);
  (void)hear();
  batchTap(0,0);
  CHECK_FALSE(suggestMenu); CHECK(batchOpen);
  CHECK(batch.fill==6);CHECK(batch.interval==9);CHECK(batch.pulses==3);
  CHECK(batch.op==BatchOp::fill);CHECK(refreshes==1);
  batchTap(10,1);
  (void)hear();
  batchTap(14,2);
  CHECK(refreshes==2);CHECK(commits==0);
  openBatch(int(BatchOp::fill));
  batchTap(10,1);
  ++revision;
  batchTap(13,0);
  CHECK_FALSE(batchOpen);CHECK_FALSE(suggestMenu);CHECK(commits==0);
  CHECK(refreshes==3);
}

TEST_CASE_FIXTURE(ExistingEditor,"Suggest rhythm preserves chop 128, touch geometry, protected rests and long selections") {
  ph.length=128;
  sampleSliceInitEven(&p.instruments[0].chip.sample,sliceModeEqual,128);
  ph.rows[0].fx[1]={fxSLI,128};
  batch.range(0,127);
  openBatch(int(BatchOp::fill));batchTap(10,1);
  REQUIRE(suggestMenu);
  CHECK(std::string(batchText(2,0)).find("Chop 128")!=std::string::npos);
  for (int w:{320,360,540}) {
    Surface panel{w,720,Page::batch};
    for (int r=0;r<15;r++) for (int c=0;c<panel.columnsAt(r);++c) {
      auto b=panel.bounds(r,c);
      CHECK(panel.hit((b.left+b.right)/2,(b.top+b.bottom)/2)==100+8*r+c);
    }
  }
  for (int i=0;i<7;++i) batchTap(8,0);
  CHECK(suggestionRow(12,3)==127);
  rhythmControl(3).set(128);
  CHECK(hear().phrase.rows[127].fx[0].value==128);
  batchTap(12,3);
  CHECK(std::string(batchText(12,3))=="X128");
  auto trial=hear();
  CHECK(evolveFill::blank(trial.phrase.rows[127]));
  CHECK(trial.phrase.rows[126].fx[0].command==fxSLI);
  CHECK(trial.phrase.rows[126].fx[0].value==128);
  CHECK_FALSE(batch.suggestion.has(1));
  batchTap(12,3);
  batchTap(2,0);
  CHECK(batch.suggestion.sound==1);
  CHECK(hear().phrase.rows[126].fx[0].command==FX_ID_EMPTY);
  batchTap(8,0);CHECK(suggestionPage==0);
  batchTap(14,2);CHECK(commits==0);
}
}
}

namespace touch::rhythm_test {
namespace {
struct ReferenceEditor:ExistingEditor {
  ReferenceEditor() {
    p.viewMode=ViewMode::classic;p.tracksCount=3;
    for (auto& row:p.song) for (auto& id:row) id=EMPTY_VALUE_16;
    for (int t=0;t<3;t++) {
      p.song[0][t]=t;chainClear(&p.chains[t]);
      p.chains[t].rows[0].phrase=t;
      phraseClear(&p.phrases[t]);
    }
    auto note=[&](int t,int i){ writeNote(p.phrases[t].rows[i],48,0); };
    for(int i:{2,10}) note(0,i);
    for(int i:{0,6,8,11}) note(1,i);
    note(2,7);
    std::strcpy(p.trackNames[1],"Kick");
    batch.range(0,15);openBatch(int(BatchOp::fill));batchTap(10,1);
    REQUIRE(suggestMenu);
    rhythmControl(3).set(4);
  }
  void geometry() {
    for(int w:{320,360,540}) {
      Surface panel{w,720,Page::batch};
      for(int r=0;r<15;r++) for(int c=0;c<panel.columnsAt(r);c++) {
        const auto box=panel.bounds(r,c);
        CHECK(box.right-box.left>=48);
        CHECK(panel.hit((box.left+box.right)/2,(box.top+box.bottom)/2)==100+8*r+c);
      }
    }
  }
};
TEST_CASE_FIXTURE(ReferenceEditor,"Reference rhythm touch selector handles pauses, original and a single Apply") {
  geometry();
  auto before=ph;
  auto source=p.phrases[1];
  CHECK(std::string(batchText(7,1))=="Use track >");
  batchTap(7,1);
  REQUIRE(referenceCount==2);geometry();
  CHECK(std::string(batchText(3,0))=="T2  Kick");
  CHECK_FALSE(rhythmControl(3).field);
  batchTap(13,0);CHECK(commits==0); // inert while choosing
  batchTap(3,0);geometry();
  auto& s=batch.suggestion;
  REQUIRE(s.linked());
  CHECK(s.style==RhythmSuggestions::Between);
  CHECK(s.added()==StepMask(0x5090));
  CHECK(std::string(batchText(7,1))=="T2 Kick >");
  CHECK(std::string(batchText(9,0))==" 01|");
  batchTap(6,0);
  CHECK(s.added()==StepMask(0x941));
  CHECK(std::string(batchText(9,0))=="+01|");
  batchTap(9,0);
  CHECK(s.amount==4);CHECK(s.addedCount()==3);
  CHECK(std::string(batchText(13,0))=="Apply +3");
  CHECK(std::string(batchText(9,0))=="X01|");
  batchTap(5,0);
  CHECK(s.addedCount()==4);
  batchTap(7,0);auto original=hear();
  CHECK(!std::memcmp(original.phrase.rows,before.rows,sizeof(before.rows)));
  batchTap(13,0);CHECK(commits==0);
  batchTap(6,0);
  auto draft=hear();
  CHECK(!std::memcmp(ph.rows,before.rows,sizeof(before.rows)));
  batchTap(13,0);CHECK(commits==1);
  CHECK(!std::memcmp(ph.rows,draft.phrase.rows,sizeof(ph.rows)));
  CHECK(!std::memcmp(p.phrases[1].rows,source.rows,sizeof(source.rows)));
}
TEST_CASE_FIXTURE(ReferenceEditor,"Reference rhythm changing tracks never substitutes a pattern for a missing hit") {
  auto before=ph;
  batchTap(7,1);batchTap(3,0);batchTap(6,0);
  batchTap(7,1);batchTap(4,0);
  auto& s=batch.suggestion;
  CHECK(s.style==RhythmSuggestions::With);
  CHECK(s.added()==StepMask(128));
  batchTap(10,3);CHECK_FALSE(s.added());
  CHECK(std::string(batchText(13,0))=="No free hits");
  batchTap(13,0);CHECK(commits==0);CHECK(batchOpen);
  batchTap(10,3);CHECK(s.added()==StepMask(128));
  for (int i=0;i<3;i++) if (s.has(i)) {
    batchTap(4,i);CHECK(s.style==i);
  }
  batchTap(6,0);batchTap(7,1);batchTap(0,0);
  CHECK(s.added()==StepMask(128));
  batchTap(7,1);batchTap(12,0);
  CHECK_FALSE(s.linked());CHECK(originalBatch());
  batchTap(14,2);CHECK(commits==0);CHECK_FALSE(batchOpen);
  CHECK(!std::memcmp(ph.rows,before.rows,sizeof(ph.rows)));
}
TEST_CASE_FIXTURE(ReferenceEditor,"Reference rhythm checks a changed source again before Apply") {
  batchTap(7,1);batchTap(3,0);batchTap(6,0);
  auto before=ph;auto draft=hear();
  CHECK(draft.phrase.rows[0].note==48);
  p.phrases[1].rows[0]=p.phrases[1].rows[1];
  batchTap(13,0);
  CHECK(commits==0);CHECK_FALSE(batchOpen);
  CHECK(!std::memcmp(ph.rows,before.rows,sizeof(ph.rows)));
}
}
}

namespace touch::rhythm_test {
namespace {
TEST_CASE_FIXTURE(ExistingEditor,"Pattern opens on Original and auditions all five bar shapes without accumulating") {
  phraseClear(&ph); batch.range(0,15);
  openBatch(int(BatchOp::fill));
  CHECK(std::string(batchText(11,1))=="Pattern >");
  batchTap(11,1);
  REQUIRE(suggestMenu);
  REQUIRE(suggestView==SuggestView::pattern);
  CHECK_FALSE(rhythmControl(3).field);
  CHECK(originalBatch());
  for (int w:{320,360,540}) {
    Surface panel{w,800,Page::batch};
    for (int r=0;r<15;r++) for (int c=0;c<panel.columnsAt(r);++c) {
      auto rect=panel.bounds(r,c);
      CHECK(rect.right-rect.left>=48);
      CHECK(rect.bottom-rect.top>=48);
      CHECK(panel.hit((rect.left+rect.right)/2,(rect.top+rect.bottom)/2)==100+8*r+c);
    }
  }
  auto before=ph;
  auto audition=[&](int row,int col,const char* name,std::initializer_list<int> targets) {
    CHECK(std::string(batchText(row,col))==name);
    batchTap(row,col);
    StepMask expected;
    for (int pos:targets) expected|=StepMask::single(pos-1);
    CHECK(batch.suggestion.added()==expected);
    auto draft=hear();
    for (int i=0;i<16;++i) {
      CHECK((draft.phrase.rows[i].note==48)==expected.has(i));
      if (expected.has(i)) CHECK(draft.phrase.rows[i].volume==100);
    }
    CHECK(!std::memcmp(before.rows,ph.rows,sizeof(ph.rows)));
  };
  audition(4,0,"Offbeat",{3,7,11,15});
  audition(4,1,"Backbeat",{5,13});
  audition(5,0,"Tresillo",{1,7,13});
  audition(5,1,"Cinquillo",{1,5,7,11,13});
  audition(6,0,"Double tresillo",{1,4,7,10,13,15});
  batchTap(7,0); CHECK(originalBatch());
  auto original=hear();
  CHECK(!std::memcmp(original.phrase.rows,before.rows,sizeof(before.rows)));
  batchTap(13,0); CHECK(commits==0);
  batchTap(5,0); auto draft=hear(); batchTap(13,0);
  CHECK(commits==1);CHECK_FALSE(batchOpen);CHECK_FALSE(suggestMenu);
  CHECK(!std::memcmp(draft.phrase.rows,ph.rows,sizeof(ph.rows)));
}

TEST_CASE_FIXTURE(ExistingEditor,"Pattern keeps the downbeat fixed, shows extras and preserves X across choices") {
  phraseClear(&ph);writeNote(ph.rows[8],48,0);
  batch.range(5,15);
  batch.evolveShared=true;
  openBatch(int(BatchOp::fill));batchTap(11,1);batchTap(5,0);
  CHECK(std::string(batchText(9,0)).empty());
  batchTap(9,0); CHECK(lastEditorMessage=="Outside selection");
  CHECK(std::string(batchText(3,0))=="2/2 +1");
  CHECK(std::string(batchText(11,0))=="*09");
  CHECK(std::string(batchText(13,0))=="Apply +2 to shared");
  batchTap(10,2); // 07 is silent, 13 is still available.
  CHECK(std::string(batchText(10,2))=="X07");
  CHECK(std::string(batchText(3,0))=="1/2 +1");
  CHECK(batch.suggestion.added()==StepMask::single(12));
  batchTap(5,1);CHECK(std::string(batchText(10,2))=="X07");
  batchTap(5,0);batchTap(12,0);
  CHECK(std::string(batchText(13,0))=="No new hits");
  CHECK(originalBatch());batchTap(13,0);CHECK(commits==0);
  batchTap(10,2);
  CHECK(batch.suggestion.added()==StepMask::single(6));
  batchTap(11,0);CHECK(lastEditorMessage=="Your hit stays");
  CHECK(batch.suggestion.added()==StepMask::single(6));
  batchTap(14,2);CHECK(commits==0);
  CHECK(evolveFill::blank(ph.rows[6]));
  CHECK(ph.rows[8].note==48);
}

TEST_CASE_FIXTURE(ExistingEditor,"Pattern protects chop identity, manual settings and stale edits") {
  sampleSliceInitEven(&p.instruments[0].chip.sample,sliceModeEqual,128);
  ph.rows[0].fx[1]={fxSLI,128};
  batch.range(0,15);batch.fill=2;batch.interval=9;batch.pulses=4;
  openBatch(int(BatchOp::fill));batchTap(11,1);batchTap(4,0);
  REQUIRE(batch.suggestion.fixed);
  CHECK(std::string(batchText(2,0)).find("Chop 128")!=std::string::npos);
  auto draft=hear();
  CHECK(draft.phrase.rows[2].fx[0].command==fxSLI);
  CHECK(draft.phrase.rows[2].fx[0].value==128);
  batchTap(2,0);CHECK(hear().phrase.rows[2].fx[0].command==FX_ID_EMPTY);
  batchTap(0,0);CHECK_FALSE(suggestMenu);
  CHECK(batch.interval==9);CHECK(batch.pulses==4);CHECK(batch.fill==2);
  batchTap(10,1);CHECK_FALSE(batch.suggestion.fixed);CHECK(rhythmControl(3).field!=nullptr);
  batchTap(0,0);batchTap(11,1);batchTap(4,0);
  ++revision;batchTap(13,0);
  CHECK_FALSE(batchOpen);CHECK(commits==0);
  CHECK(evolveFill::blank(ph.rows[2]));
}
TEST_CASE_FIXTURE(ExistingEditor,"Pattern refuses a different cycle or phrase length without disabling Suggest") {
  for (int n:{8,32,128,16}) {
    ph.length=n;ph.cycle=n==16 ? 5:0;
    batch.range(0,n-1);
    openBatch(int(BatchOp::fill));batchTap(11,1);
    CHECK_FALSE(suggestMenu);CHECK(batch.op==BatchOp::fill);
    batchTap(10,1);CHECK(suggestMenu);CHECK_FALSE(batch.suggestion.fixed);
    batchTap(14,2);CHECK_FALSE(batchOpen);
  }
  CHECK(commits==0);
}
}
}

namespace touch::rhythm_test {
namespace {
TEST_CASE_FIXTURE(ExistingEditor,"Pattern Euclidean compares, locks rests and applies one exact preview") {
  phraseClear(&ph);writeNote(ph.rows[0],48,0);
  batch.range(0,15);openBatch(int(BatchOp::fill));batchTap(11,1);
  CHECK(std::string(batchText(7,1))=="Euclidean >");
  batchTap(7,1);
  REQUIRE(suggestView==SuggestView::euclidean);
  auto& s=batch.suggestion;
  CHECK(suggestionFocus(6,2));
  CHECK(s.added()==StepMask(0x0840));
  batchTap(6,0);CHECK(s.added()==StepMask(0x1100));
  batchTap(6,1);CHECK(s.added()==StepMask(0x1040));
  batchTap(10,2);CHECK(std::string(batchText(10,2))=="X07");
  batchTap(8,0);
  REQUIRE(patternPad==PatternPad::shift);
  CHECK(suggestionFocus(8,0));
  CHECK(std::string(batchText(6,0))=="+1");
  batchTap(13,0);CHECK(commits==0); // never apply while the picker is up
  batchTap(6,0);
  CHECK(s.shift==1);CHECK(s.added()==StepMask(0x2082));
  CHECK(std::string(batchText(3,0))=="3/3 +1");
  CHECK(std::string(batchText(13,0))=="Apply +3");
  auto preview=hear();
  batchTap(7,0);CHECK(originalBatch());
  auto original=hear();CHECK(!std::memcmp(original.phrase.rows,ph.rows,sizeof(ph.rows)));
  batchTap(13,0);CHECK(commits==0);
  batchTap(7,0);
  CHECK(s.shift==1);CHECK(s.grid==8);CHECK(s.excluded.has(6));
  auto resumed=hear();
  CHECK(!std::memcmp(resumed.phrase.rows,preview.phrase.rows,sizeof(ph.rows)));
  batchTap(13,0);CHECK(commits==1);
  CHECK(!std::memcmp(ph.rows,preview.phrase.rows,sizeof(ph.rows)));
}

TEST_CASE_FIXTURE(ExistingEditor,"Pattern touch targets, numeric choices and drags agree at both edges") {
  phraseClear(&ph);batch.range(0,15);openBatch(int(BatchOp::fill));batchTap(11,1);
  auto& s=batch.suggestion;
  batchTap(5,0);
  bool dragging=false;
  CHECK_FALSE(adjustSuggestion(8,120,121,360,true,dragging));
  CHECK(adjustSuggestion(8,120,340,360,false,dragging));
  CHECK(s.shift==8);CHECK(dragging);
  CHECK(adjustSuggestion(8,120,20,360,true,dragging));
  CHECK(s.shift==-8);CHECK_FALSE(dragging);
  batchTap(8,0);batchTap(5,3);CHECK(s.shift==-1);
  CHECK(s.added()==StepMask(0x8820));
  batchTap(7,1);CHECK(s.shift==0);
  for (int w:{320,360,540}) {
    Surface panel{w,800,Page::batch};
    for (int tap:{0,4,8}) {
      if (tap) batchTap(tap,0);
      for (int r=0;r<15;r++) for (int c=0;c<panel.columnsAt(r);++c) {
        auto rect=panel.bounds(r,c);
        CHECK(rect.right-rect.left>=48);
        CHECK(rect.bottom-rect.top>=48);
        CHECK(panel.hit((rect.left+rect.right)/2,(rect.top+rect.bottom)/2)==100+8*r+c);
        CHECK(batchText(r,c)!=nullptr);
        suggestionFocus(r,c);
      }
      if (tap) batchTap(0,0);
      CHECK(patternPad==PatternPad::none);
    }
  }
  batchTap(4,0);batchTap(6,0);CHECK(s.hits==9);
  batchTap(6,1);CHECK(lastEditorMessage=="Lower Hits to 8");
  CHECK(s.grid==16);CHECK(s.hits==9);
  batchTap(4,0);batchTap(4,3);
  batchTap(6,0);CHECK(s.grid==4);CHECK(s.hits==4);
  CHECK(lastEditorMessage=="Same rhythm. Try 3 hits");
  batchTap(4,0);CHECK(std::string(batchText(5,0)).empty());
  batchTap(5,0);CHECK(patternPad==PatternPad::hits);
  batchTap(4,2);CHECK(s.hits==3);
  CHECK(adjustSuggestion(4,80,20,360,false,dragging));CHECK(s.hits==1);
  CHECK(adjustSuggestion(4,80,340,360,true,dragging));CHECK(s.hits==4);
  batchTap(7,1);CHECK(s.style==s.Tresillo);CHECK(s.shift==-1);
  batchTap(8,0);batchTap(8,0);CHECK(s.shift==0);
  batchTap(8,0);batchTap(6,1);batchTap(4,1);
  CHECK(s.style==s.Backbeat);CHECK(s.shift==0);
  batchTap(14,2);CHECK(commits==0);
}

TEST_CASE_FIXTURE(ExistingEditor,"Pattern shows wrap risk only for a repeated bar and keeps Shared visible") {
  phraseClear(&ph);p.tickRate=32;p.instruments[0].chip.sample.sampleRate=10240;
  p.song[0][0]=0;chainClear(&p.chains[0]);p.chains[0].rows[0].phrase=0;
  loop=true;
  auto go=[&]() {
    batch.range(0,15);batch.evolveShared=true;openBatch(int(BatchOp::fill));
    batchTap(11,1);batchTap(7,1);batchTap(6,1);
  };
  go();
  CHECK(std::string(batchText(1,0))=="Shared  Tail risk  13 > 01");
  batchTap(7,0);CHECK_FALSE(batch.suggestion.tailRisk);
  batchTap(14,2);p.chains[0].rows[1].phrase=1;go();
  CHECK_FALSE(batch.suggestion.tailRisk);
}
}
}

namespace touch::rhythm_test {
TEST_CASE_FIXTURE(ExistingEditor,"Pattern Accent compares Flat and Original separately, with one commit") {
  phraseClear(&ph);batch.range(0,15);openBatch(int(BatchOp::fill));batchTap(11,1);
  batchTap(3,1);CHECK(suggestView==SuggestView::pattern);
  batchTap(7,1);rhythmControl(4).set(8);
  REQUIRE(std::string(batchText(3,1))=="Accent >");
  batchTap(3,1);
  REQUIRE(suggestView==SuggestView::accent);
  auto& s=batch.suggestion;
  CHECK(s.accent.mode==PatternAccent::Flat);CHECK(!rhythmControl(6).field);
  batchTap(4,1);
  auto beat=hear();
  CHECK(s.levels().soft==0x4444);CHECK(s.accent.amount==50);
  CHECK(std::string(batchText(3,0))=="4 strong   4 soft");
  CHECK(std::string(batchText(9,2))=="+03 50");
  for(int i=0;i<16;i+=2) CHECK(beat.phrase.rows[i].volume==(i%4 ? 50:100));
  batchTap(7,1);CHECK(s.accent.bypass);CHECK(!originalBatch());
  auto flat=hear();
  for(int i=0;i<16;i+=2) CHECK(flat.phrase.rows[i].volume==100);
  CHECK(std::string(batchText(13,0)).empty());
  batchTap(13,0);CHECK(commits==0);CHECK(batchOpen);
  batchTap(7,0);CHECK(originalBatch());CHECK(!s.accent.bypass);
  auto original=hear();CHECK(!std::memcmp(original.phrase.rows,ph.rows,sizeof(ph.rows)));
  batchTap(13,0);CHECK(commits==0);
  batchTap(7,0);auto repeat=hear();
  CHECK(!std::memcmp(beat.phrase.rows,repeat.phrase.rows,sizeof(ph.rows)));
  batchTap(4,2);CHECK(s.levels().soft==0x1111);
  auto offbeat=hear();
  CHECK(offbeat.phrase.rows[0].volume==50);
  batchTap(0,0);CHECK(suggestView==SuggestView::euclidean);
  CHECK(s.hits==8);CHECK(std::string(batchText(3,1))=="Accent *");
  batchTap(13,0);CHECK(commits==1);CHECK_FALSE(batchOpen);
  CHECK(!std::memcmp(ph.rows,offbeat.phrase.rows,sizeof(ph.rows)));
}

TEST_CASE_FIXTURE(ExistingEditor,"Pattern Accent touch slider, exact input, no contrast and cancellation") {
  phraseClear(&ph);batch.range(0,15);openBatch(int(BatchOp::fill));batchTap(11,1);
  batchTap(5,1);batchTap(3,1);batchTap(5,0);
  auto& s=batch.suggestion;
  CHECK(s.levels().soft==0x410);
  for(int width:{320,360,540}) {
    Surface panel{width,800,Page::batch};
    for(bool pad:{false,true}) {
      if (pad) batchTap(6,0);
      CHECK(panel.columnsAt(4)==3);CHECK(panel.columnsAt(9)==4);
      for(int r=0;r<15;++r) for(int c=0;c<panel.columnsAt(r);++c) {
        auto b=panel.bounds(r,c);
        CHECK(b.right-b.left>=48);CHECK(b.bottom-b.top>=48);
        CHECK(panel.hit((b.left+b.right)/2,(b.top+b.bottom)/2)==100+8*r+c);
        CHECK(batchText(r,c)!=nullptr);suggestionFocus(r,c);
      }
      if (pad) { batchTap(13,0);CHECK(commits==0);batchTap(0,0); }
    }
    bool dragging=false;
    CHECK_FALSE(adjustSuggestion(6,120,121,width,true,dragging));
    CHECK(adjustSuggestion(6,120,width-16,width,false,dragging));
    CHECK(s.accent.amount==100);CHECK(s.levels().low==25);
    CHECK(adjustSuggestion(6,120,16,width,true,dragging));
    CHECK(s.accent.amount==0);CHECK(s.levels().soft==0);
  }
  batchTap(6,0);REQUIRE(patternPad==PatternPad::amount);
  batchTap(6,0);batchTap(5,1);CHECK(std::string(batchText(3,0))=="75 %");
  batchTap(7,0);batchTap(5,1);batchTap(7,2);
  CHECK(patternPad==PatternPad::none);CHECK(s.accent.amount==75);CHECK(s.levels().low==35);
  batchTap(6,0);batchTap(4,0);batchTap(7,1);batchTap(7,1);batchTap(7,2);
  CHECK(s.accent.amount==100);CHECK(s.levels().low==25);
  batchTap(0,0);CHECK(suggestView==SuggestView::pattern);
  batchTap(4,0);batchTap(3,1);batchTap(4,1);
  CHECK(std::string(batchText(3,0))=="No contrast");
  CHECK(hear().phrase.rows[2].volume==100);
  batchTap(14,2);CHECK(commits==0);CHECK(!batchOpen);
  CHECK(evolveFill::blank(ph.rows[2]));
}

TEST_CASE_FIXTURE(ExistingEditor,"Pattern Accent preserves Chop 128, X and original levels when shuffling") {
  phraseClear(&ph);writeNote(ph.rows[0],48,0);ph.rows[0].volume=73;
  sampleSliceInitEven(&p.instruments[0].chip.sample,sliceModeEqual,128);
  ph.rows[0].fx[1]={fxSLI,128};
  batch.range(0,15);openBatch(int(BatchOp::fill));batchTap(11,1);batchTap(7,1);
  rhythmControl(4).set(8);batchTap(3,1);batchTap(5,1);
  auto& s=batch.suggestion;
  CHECK(hear().phrase.rows[2].volume==37);
  batchTap(9,0);CHECK(lastEditorMessage=="Your hit stays");
  batchTap(10,2);CHECK(s.excluded.has(6));CHECK(s.levels().soft==0x4514);
  batchTap(5,2);const auto old=s.levels().soft;
  batchTap(8,0);const auto changed=s.levels().soft;
  CHECK(changed);CHECK(old!=changed);
  const auto draft=hear();
  batchTap(7,1);batchTap(7,1);CHECK(changed==s.levels().soft);
  batchTap(0,0);CHECK(s.excluded.has(6));batchTap(3,1);CHECK(changed==s.levels().soft);
  CHECK(!std::memcmp(&draft.phrase.rows[0],&ph.rows[0],sizeof(PhraseRow)));
  for(int i=2;i<16;i+=2) {
    auto& row=draft.phrase.rows[i];
    if(i==6) { CHECK(evolveFill::blank(row));continue; }
    CHECK(row.fx[0].command==fxSLI);CHECK(row.fx[0].value==128);
    CHECK(row.volume==((changed&(1<<i)) ? 37:73));
  }
  batchTap(13,0);CHECK(commits==1);
  CHECK(!std::memcmp(draft.phrase.rows,ph.rows,sizeof(ph.rows)));
}
}

namespace touch::rhythm_test {
namespace {
struct PatternEditor:ExistingEditor {
  PatternEditor() {
    phraseClear(&ph);p.tickRate=32;p.grooves[0].speed[0]=6;
    p.grooves[0].speed[1]=EMPTY_VALUE_8;
    p.song[0][0]=0;chainClear(&p.chains[0]);p.chains[0].rows[0].phrase=0;
    loop=true;batch.range(0,15);
  }
  void pattern(int hits=8) {
    openBatch(int(BatchOp::fill));batchTap(11,1);
    batchTap(7,1);rhythmControl(4).set(hits);
  }
  void softLate() {
    pattern();
    batchTap(3,1);batchTap(4,1);batchTap(0,0);
    batchTap(3,2);batchTap(4,1);batchTap(5,1);
  }
};

TEST_CASE_FIXTURE(PatternEditor,"Pattern Groove retains pulse, compares without changing accents, applies a single draft") {
  pattern();
  REQUIRE(std::string(batchText(3,2))=="Groove >");
  batchTap(3,2);
  REQUIRE(suggestView==SuggestView::groove);
  auto& s=batch.suggestion;
  REQUIRE(s.groove.status==PatternGroove::Ready);
  CHECK(suggestionFocus(4,0));CHECK_FALSE(rhythmControl(6).field);
  auto start=hear();
  CHECK(start.phrase.rows[2].dynamics.micros==0);
  batchTap(4,1);
  CHECK(std::string(batchText(5,1)).empty());
  auto all=hear();
  for(int i=0;i<16;i+=2) CHECK(all.phrase.rows[i].dynamics.micros==10000);
  batchTap(8,0);REQUIRE(suggestView==SuggestView::accent);
  batchTap(4,1);batchTap(0,0);batchTap(3,2);
  CHECK(std::string(batchText(5,1))=="Soft only");
  batchTap(5,1);
  CHECK(std::string(batchText(3,0))=="4 of 8 late  +10.0 ms");
  CHECK(std::string(batchText(9,2))=="+03 +10");
  auto late=hear();
  batchTap(7,1);auto straight=hear();
  for (int i=0;i<16;i+=2) {
    auto& hit=late.phrase.rows[i];
    CHECK(hit.volume==(i%4 ? 50:100));
    CHECK(hit.dynamics.micros==(i%4 ? 10000:0));
    CHECK(hit.dynamics.wideTiming==bool(i%4));
    CHECK(straight.phrase.rows[i].volume==hit.volume);
    CHECK(straight.phrase.rows[i].dynamics.micros==0);
  }
  CHECK(std::string(batchText(13,0)).empty());
  batchTap(13,0);CHECK(commits==0);CHECK(batchOpen);
  batchTap(7,0);CHECK_FALSE(s.groove.bypass);CHECK(originalBatch());
  auto original=hear();CHECK(!std::memcmp(original.phrase.rows,ph.rows,sizeof(ph.rows)));
  batchTap(7,0);
  batchTap(0,0);CHECK(std::string(batchText(3,2))=="Groove *");
  batchTap(3,1);batchTap(7,1);
  auto noAccent=hear();
  for(int i=0;i<16;i+=2) {
    CHECK(noAccent.phrase.rows[i].volume==100);
    CHECK(noAccent.phrase.rows[i].dynamics.micros==late.phrase.rows[i].dynamics.micros);
  }
  batchTap(0,0);
  auto again=hear();CHECK(!std::memcmp(again.phrase.rows,late.phrase.rows,sizeof(ph.rows)));
  batchTap(13,0);CHECK(commits==1);CHECK_FALSE(batchOpen);
  CHECK(!std::memcmp(ph.rows,late.phrase.rows,sizeof(ph.rows)));
}

TEST_CASE_FIXTURE(PatternEditor,"Pattern Groove uses the full rail, typed amounts, exits and real touch cells") {
  softLate();batchTap(4,2);
  for(int w:{320,360,540}) {
    Surface panel{w,800,Page::batch};
    REQUIRE(panel.columnsAt(4)==3);REQUIRE(panel.columnsAt(5)==2);
    for(bool keyboard:{false,true}) {
      if (keyboard) batchTap(6,0);
      for(int r=0;r<15;r++) for(int c=0;c<panel.columnsAt(r);++c) {
        const auto b=panel.bounds(r,c);
        CHECK(b.right-b.left>=48);CHECK(b.bottom-b.top>=48);
        CHECK(panel.hit((b.left+b.right)/2,(b.top+b.bottom)/2)==100+8*r+c);
        CHECK(batchText(r,c)!=nullptr);suggestionFocus(r,c);
      }
      if (keyboard) {batchTap(13,0);CHECK(commits==0);batchTap(0,0);}
    }
    bool drag=false;
    CHECK_FALSE(adjustSuggestion(6,w/2,w/2+1,w,true,drag));
    CHECK(adjustSuggestion(6,w/2,w-18,w,false,drag));
    CHECK(hear().phrase.rows[2].dynamics.micros==-20000);
    CHECK(adjustSuggestion(6,w/2,18,w,true,drag));
    CHECK(hear().phrase.rows[2].dynamics.micros==0);
  }
  batchTap(6,0);batchTap(4,1);batchTap(4,2);batchTap(7,2); // 23%
  auto draft=hear();
  CHECK(draft.phrase.rows[2].dynamics.micros==-4600);
  CHECK(std::string(batchText(9,2))=="+03 -4.6");
  CHECK(batch.suggestion.accent.amount==50);
  batchTap(4,0);CHECK(hear().phrase.rows[2].dynamics.micros==0);
  batchTap(14,2);CHECK(commits==0);CHECK(evolveFill::blank(ph.rows[2]));
}

TEST_CASE_FIXTURE(PatternEditor,"Pattern Groove keeps X, Chop 128, written timing and the original selection") {
  sampleSliceInitEven(&p.instruments[0].chip.sample,sliceModeEqual,128);
  REQUIRE(writeChop(ph.rows[0],127,0,p.pitchTable.length));
  ph.rows[0].dynamics.micros=-7500;ph.rows[0].dynamics.wideTiming=1;
  ph.rows[0].volume=73;ph.rows[4].timing=-2;ph.rows[8].swing=62;
  batch.range(0,13);auto original=ph;
  pattern();batchTap(9,2);batchTap(3,2);batchTap(4,2);
  auto draft=hear();
  for (int i:{0,2,4,8,14}) CHECK(!std::memcmp(&draft.phrase.rows[i],&original.rows[i],sizeof(PhraseRow)));
  CHECK(draft.phrase.rows[6].dynamics.micros==-10000);
  CHECK(draft.phrase.rows[6].fx[0].value==128);CHECK(draft.phrase.rows[6].fx[0].command==fxSLI);
  batchTap(13,0);CHECK(commits==1);CHECK(!std::memcmp(ph.rows,draft.phrase.rows,sizeof(ph.rows)));
}

TEST_CASE_FIXTURE(PatternEditor,"Pattern Groove never widens a lost soft selection or accepts an unsafe clock") {
  softLate();batchTap(0,0);batchTap(3,1);batchTap(4,0);
  auto& s=batch.suggestion;
  CHECK(s.blocked());CHECK_FALSE(s.timed());
  auto dry=hear();
  CHECK(dry.phrase.rows[2].volume==100);
  CHECK(dry.phrase.rows[2].dynamics.micros==0);
  CHECK(evolveFill::blank(ph.rows[2]));
  batchTap(13,0);CHECK(commits==0);CHECK(suggestView==SuggestView::groove);
  CHECK(std::string(batchText(3,0))=="No soft hits");
  batchTap(5,0);CHECK_FALSE(s.blocked());CHECK(s.timed()==s.added());
  p.grooves[0].speed[0]=5;CHECK(refreshPatternClock());CHECK(s.blocked());
  batchTap(13,0);CHECK(commits==0);
  p.grooves[0].speed[0]=6;CHECK(refreshPatternClock());CHECK_FALSE(s.blocked());
  p.instruments[0].chip.sample.loopMode=1;batchTap(13,0);
  CHECK(commits==0);CHECK(batchOpen);CHECK(s.blocked());
  batchTap(4,0);CHECK_FALSE(s.blocked());batchTap(13,0);CHECK(commits==1);
}

TEST_CASE_FIXTURE(PatternEditor,"Pattern Groove uses both offsets, inherited swing and the next Chain slot for tail risk") {
  auto& a=p.instruments[0].chip.sample;
  a.sampleRate=23000; // about 356 ms, fits straight eighths
  p.grooveSettings.global=158;
  pattern();auto& s=batch.suggestion;
  CHECK(s.tailRisk);CHECK(s.tailFrom==3);CHECK(s.tailTo==5);
  batchTap(14,2);
  p.grooveSettings.global=0;
  a.sampleRate=22200; // about 369 ms
  softLate();CHECK(s.tailRisk);CHECK(s.tailFrom==3);CHECK(s.tailTo==5);
  batchTap(5,0);CHECK_FALSE(s.tailRisk);
  batchTap(14,2);
  p.chains[0].rows[1].phrase=1;phraseClear(&p.phrases[1]);
  writeNote(p.phrases[1].rows[0],48,0);
  pattern();CHECK_FALSE(s.tailRisk);
  batchTap(3,2);batchTap(4,1);
  CHECK(s.tailRisk);CHECK(s.tailFrom==15);CHECK(s.tailTo==1);
}

TEST_CASE_FIXTURE(PatternEditor,"Pattern Groove blocks crossing a manually advanced hit until the amount is reduced") {
  writeNote(ph.rows[1],48,0);
  ph.rows[1].dynamics.micros=-180000;ph.rows[1].dynamics.wideTiming=1;
  pattern();batchTap(3,2);batchTap(4,1);
  CHECK(batch.suggestion.groove.collision);
  batchTap(13,0);CHECK(commits==0);CHECK(batchOpen);
  rhythmControl(6).set(25);
  CHECK_FALSE(batch.suggestion.groove.collision);
  batchTap(13,0);CHECK(commits==1);CHECK(ph.rows[0].dynamics.micros==5000);
}

TEST_CASE_FIXTURE(PatternEditor,"Pattern Swing suggests a playable division without changing the user's choice") {
  pattern();batchTap(3,2);
  auto& s=batch.suggestion;
  REQUIRE(std::string(batchText(3,0))=="Try Swing 1/8");
  CHECK(suggestionFocus(4,0));
  CHECK(std::string(batchText(8,1))=="Swing 1/8");
  CHECK(std::string(batchText(8,2))=="Swing 1/16");
  batchTap(8,2);
  CHECK(s.blocked());CHECK(suggestionFocus(8,2));CHECK_FALSE(s.timed());
  CHECK(std::string(batchText(3,0))=="No move. Try 1/8");
  batchTap(13,0);CHECK(commits==0);CHECK(batchOpen);
  batchTap(8,1);CHECK(s.timed()==StepMask(0x4444));
  CHECK(std::string(batchText(3,0))=="4 of 8 late  +62.5 ms");
  CHECK(std::string(batchText(9,2))=="+03 +62.5");
  auto swung=hear();
  batchTap(7,1);CHECK(suggestionFocus(4,0));CHECK_FALSE(suggestionFocus(8,1));
  auto dry=hear();
  for (int i=0;i<16;i+=2) {
    auto& hit=swung.phrase.rows[i];
    CHECK(hit.swing==(i%4 ? 159:0));CHECK(hit.timing==0);
    CHECK(hit.dynamics.micros==0);CHECK_FALSE(hit.dynamics.wideTiming);
    CHECK(dry.phrase.rows[i].swing==0);CHECK(dry.phrase.rows[i].note==hit.note);
  }
  batchTap(7,1);batchTap(7,0);CHECK(originalBatch());
  batchTap(7,0);batchTap(0,0);rhythmControl(8).set(1);batchTap(3,2);
  CHECK(suggestionFocus(8,1));CHECK(s.suggestedDivision()==16);
  CHECK(s.timed()==StepMask(0x8888));
  batchTap(8,2);CHECK(s.timed()==StepMask(0xaaaa));
  batchTap(14,2);CHECK(commits==0);CHECK(evolveFill::blank(ph.rows[1]));
}

TEST_CASE_FIXTURE(PatternEditor,"Pattern Swing uses discrete controls, separates the two clocks and updates ms") {
  pattern(16);batchTap(3,2);
  auto& s=batch.suggestion;
  CHECK(std::string(batchText(3,0))=="Try Swing 1/16");
  batchTap(4,1);rhythmControl(6).set(32);
  for(int c:{1,2}) {
    batchTap(8,c);
    int last=-1,distinct=0;
    for(int v=0;v<=100;++v) {
      rhythmControl(6).set(v);
      const int n=s.groove.ticks();
      if(last!=n) {++distinct;CHECK(n==last+1);last=n;}
      CHECK(s.groove.intensity()==(c==1 ? n*25:n*50));
      CHECK(s.groove.micros()==31250*n);
      CHECK(bool(s.timed())==(n>0));
    }
    CHECK(distinct==(c==1 ? 5:3));
  }
  batchTap(8,1);
  batchTap(6,0);batchTap(4,1);batchTap(4,2); // 23%
  CHECK(std::string(batchText(3,0))=="23 %  >  25 %");batchTap(7,2);
  CHECK(std::string(batchText(6,0))=="Amount 25%  1 tick");
  CHECK(hear().phrase.rows[2].swing==154);
  batchTap(8,2);CHECK(s.groove.intensity()==100);CHECK(hear().phrase.rows[1].swing==67);
  batchTap(4,2);CHECK(hear().phrase.rows[2].dynamics.micros==-6400);
  batchTap(8,1);CHECK(s.groove.intensity()==25);
  for(int w:{320,360,540}) {
    bool drag=false;
    CHECK(adjustSuggestion(6,w/2,w-18,w,false,drag));
    CHECK(s.groove.ticks()==4);
    CHECK(adjustSuggestion(6,w/2,18,w,true,drag));
    CHECK_FALSE(s.timed());CHECK(hear().phrase.rows[2].swing==0);
  }
  rhythmControl(6).set(50);
  p.tickRate=64;REQUIRE(refreshPatternClock());
  CHECK(std::string(batchText(3,0))=="8 of 16 late  +31.25 ms");
  CHECK(hear().phrase.rows[2].swing==159);
  CHECK_FALSE(refreshPatternClock());
}

TEST_CASE_FIXTURE(PatternEditor,"Pattern Swing protects existing steps, X, Accent and a partial selection") {
  writeNote(ph.rows[2],48,0);ph.rows[2].timing=-1;ph.rows[2].volume=100;
  ph.rows[6].swing=161;
  const auto original=ph;
  batch.range(1,13);pattern(16);
  batchTap(3,1);batchTap(4,1);batchTap(0,0);
  batchTap(3,2);batchTap(8,1);batchTap(5,1);
  batchTap(11,2); // X11
  auto& s=batch.suggestion;
  CHECK(s.timed()==StepMask(0x888));
  auto draft=hear();
  for(int i:{0,2,6,10,14,15})
    CHECK(!std::memcmp(&draft.phrase.rows[i],&original.rows[i],sizeof(PhraseRow)));
  batchTap(8,0);batchTap(7,1);
  const auto flat=hear();
  CHECK(flat.phrase.rows[3].volume==100);
  CHECK(flat.phrase.rows[3].swing==159);
  batchTap(7,1);batchTap(0,0);batchTap(3,2);
  batchTap(13,0);CHECK(commits==1);CHECK_FALSE(batchOpen);
  CHECK(!std::memcmp(ph.rows,draft.phrase.rows,sizeof(ph.rows)));
}

TEST_CASE_FIXTURE(PatternEditor,"Pattern Swing catches inherited swing at open and again before commit") {
  p.grooveSettings.global=158;pattern();batchTap(3,2);batchTap(8,1);
  auto& s=batch.suggestion;
  CHECK(s.blocked());CHECK(std::string(batchText(3,0))=="Song swing active");
  CHECK(hear().phrase.rows[2].swing==0);
  batchTap(13,0);CHECK(commits==0);
  p.grooveSettings.track[0]=50;REQUIRE(refreshPatternClock());
  CHECK_FALSE(s.blocked());CHECK(hear().phrase.rows[2].swing==159);
  p.grooveSettings.track[0]=62;batchTap(13,0);
  CHECK(commits==0);CHECK(s.blocked());
  CHECK(std::string(batchText(3,0))=="Track swing active");
  batchTap(4,0);batchTap(13,0);
  CHECK(commits==1);CHECK(ph.rows[2].swing==0);
  CHECK(p.grooveSettings.track[0]==62);CHECK(p.grooveSettings.global==158);
}

TEST_CASE_FIXTURE(PatternEditor,"Pattern Swing handles unswingable downbeats and a collision over the bar") {
  pattern(4);batchTap(3,2);batchTap(8,1);
  CHECK(std::string(batchText(3,0))=="No steps move");
  CHECK(batch.suggestion.suggestedDivision()==0);
  batchTap(14,2);
  writeNote(ph.rows[0],48,0);ph.rows[0].dynamics.micros=-140000;ph.rows[0].dynamics.wideTiming=1;
  pattern(16);batchTap(3,2);batchTap(8,1);
  CHECK(batch.suggestion.groove.collision);
  CHECK(batch.suggestion.tailFrom==16);CHECK(batch.suggestion.tailTo==1);
  batchTap(13,0);CHECK(commits==0);
  rhythmControl(6).set(25);
  CHECK_FALSE(batch.suggestion.groove.collision);
  batchTap(13,0);CHECK(commits==1);CHECK(ph.rows[15].swing==154);
}

TEST_CASE_FIXTURE(PatternEditor,"Pattern Swing guide keeps the player's first hat and isolates the offbeat accents") {
  writeNote(ph.rows[0],48,0);ph.rows[0].volume=100;
  const auto own=ph.rows[0];
  pattern();batchTap(3,2);batchTap(8,1);
  auto& s=batch.suggestion;
  CHECK(std::string(batchText(3,0))=="4 of 7 late  +62.5 ms");
  batchTap(0,0);rhythmControl(4).set(16);batchTap(3,2);
  CHECK(suggestionFocus(8,1));CHECK(s.timed()==StepMask(0xcccc));
  batchTap(4,0);CHECK(std::string(batchText(3,0))=="Try Swing 1/16");
  batchTap(8,2);CHECK(std::string(batchText(3,0))=="8 of 15 late  +31.25 ms");
  batchTap(8,0);batchTap(4,2);batchTap(0,0);
  batchTap(3,2);batchTap(8,1);batchTap(5,1);
  CHECK(s.timed()==StepMask(0x8888));
  const auto h=hear();
  CHECK(!std::memcmp(&h.phrase.rows[0],&own,sizeof(PhraseRow)));
  for(int i=1;i<16;++i) {
    CHECK(h.phrase.rows[i].swing==(i%4==3 ? 159:0));
    CHECK(h.phrase.rows[i].volume==(i%4==2 ? 100:50));
  }
}
}
}

namespace touch::rhythm_test {
namespace {
TEST_CASE_FIXTURE(PatternEditor,"Pattern Human adds the study take only to soft new hits and commits the audition") {
  writeNote(ph.rows[0],48,0);ph.rows[0].volume=100;
  const auto original=ph;
  pattern();batchTap(3,1);batchTap(4,1);batchTap(0,0);
  batchTap(3,2);batchTap(8,1);
  REQUIRE(std::string(batchText(7,2))=="Human >");
  auto base=hear();
  batchTap(7,2);
  auto& s=batch.suggestion;
  REQUIRE(suggestView==SuggestView::human);CHECK(suggestionFocus(4,1));
  CHECK(s.humanHits()==StepMask(0x4444));
  CHECK(std::string(batchText(5,0))=="+/-6 ms  +/-8%");
  CHECK(std::string(batchText(9,2))=="+03 -1.1");
  CHECK(s.groove.softOnly==false);
  auto first=hear();
  int micros[]={0,-1062,0,4275,0,-4281,0,-1833};
  int level[]={100,48,100,48,100,47,100,49};
  for(int i=0;i<16;++i) {
    const auto& row=first.phrase.rows[i];
    if(i%2){CHECK(evolveFill::blank(row));continue;}
    CHECK(row.volume==level[i/2]);CHECK(row.dynamics.micros==micros[i/2]);
    CHECK(row.swing==(i%4 ? 159:0));CHECK(row.timing==0);
  }
  CHECK(!memcmp(&first.phrase.rows[0],&original.rows[0],sizeof(PhraseRow)));
  batchTap(7,1);CHECK(suggestionFocus(7,1));
  CHECK(!memcmp(base.phrase.rows,hear().phrase.rows,sizeof(ph.rows)));
  batchTap(13,0);CHECK(commits==0);
  batchTap(7,0);CHECK(suggestionFocus(7,0));
  CHECK(!memcmp(original.rows,hear().phrase.rows,sizeof(ph.rows)));
  batchTap(7,0);batchTap(8,1);
  CHECK(memcmp(first.phrase.rows,hear().phrase.rows,sizeof(ph.rows))!=0);
  batchTap(8,0);
  CHECK(!memcmp(first.phrase.rows,hear().phrase.rows,sizeof(ph.rows)));
  batchTap(0,0);CHECK(suggestView==SuggestView::groove);
  CHECK(std::string(batchText(9,2))=="+03 +61.4");
  batchTap(7,1);
  auto straight=hear();
  CHECK(straight.phrase.rows[2].volume==50);CHECK(straight.phrase.rows[2].swing==0);
  CHECK(straight.phrase.rows[2].dynamics.micros==0);
  batchTap(7,1);batchTap(8,0);CHECK(std::string(batchText(9,2))=="+03 48");
  CHECK(!memcmp(first.phrase.rows,hear().phrase.rows,sizeof(ph.rows)));
  CHECK(!memcmp(original.rows,ph.rows,sizeof(ph.rows)));
  batchTap(13,0);CHECK(commits==1);CHECK_FALSE(batchOpen);
  CHECK(!memcmp(first.phrase.rows,ph.rows,sizeof(ph.rows)));
}

TEST_CASE_FIXTURE(PatternEditor,"Pattern Human touch, amount input and drag preserve the take and cancel cleanly") {
  openBatch(int(BatchOp::fill));batchTap(11,1);batchTap(4,0);batchTap(3,2);
  auto& s=batch.suggestion;
  CHECK(s.human.amount==0);
  for (int w:{320,360,540}) {
    Surface panel{w,800,Page::batch};
    CHECK(panel.columnsAt(7)==3);
    const auto cell=panel.bounds(7,2);
    CHECK(panel.hit((cell.left+cell.right)/2,(cell.top+cell.bottom)/2)==100+8*7+2);
  }
  batchTap(7,2);
  CHECK(suggestionFocus(4,0));CHECK(s.humanHits()==s.added());
  auto first=hear();
  for(int w:{320,360,540}) {
    Surface panel{w,800,Page::batch};
    for(bool keyboard:{false,true}) {
      if (keyboard) batchTap(6,0);
      for(int r=0;r<15;r++) for(int c=0;c<panel.columnsAt(r);++c) {
        const auto b=panel.bounds(r,c);
        CHECK(b.right-b.left>=48);CHECK(b.bottom-b.top>=48);
        CHECK(panel.hit((b.left+b.right)/2,(b.top+b.bottom)/2)==100+8*r+c);
        CHECK(batchText(r,c)!=nullptr);suggestionFocus(r,c);
      }
      if (keyboard) {batchTap(13,0);CHECK(commits==0);batchTap(0,0);}
    }
    bool drag=false;
    CHECK_FALSE(adjustSuggestion(6,w/2,w/2+1,w,true,drag));
    CHECK(adjustSuggestion(6,w/2,w-18,w,false,drag));
    CHECK(s.human.amount==100);CHECK(hear().phrase.rows[2].dynamics.micros==-2124);
    CHECK(adjustSuggestion(6,w/2,18,w,true,drag));
    CHECK(s.human.amount==0);CHECK(hear().phrase.rows[2].dynamics.micros==0);
  }
  batchTap(0,0);batchTap(7,2);CHECK(s.human.amount==0);
  batchTap(6,0);batchTap(5,1);batchTap(7,1);batchTap(7,2); // 50
  CHECK(!memcmp(first.phrase.rows,hear().phrase.rows,sizeof(ph.rows)));
  batchTap(14,2);CHECK(commits==0);CHECK(evolveFill::blank(ph.rows[2]));
}

TEST_CASE_FIXTURE(PatternEditor,"Pattern Human keeps independent scopes, rests and lost soft targets") {
  softLate();batchTap(7,2);auto& s=batch.suggestion;
  CHECK(hear().phrase.rows[2].dynamics.micros==8938);
  batchTap(4,0);CHECK(s.groove.softOnly);CHECK_FALSE(s.human.softOnly);
  auto all=hear();
  CHECK(all.phrase.rows[4].dynamics.micros==s.human.micros(4));
  batchTap(10,2);auto rest=hear();CHECK(evolveFill::blank(rest.phrase.rows[6]));
  for(int i=0;i<16;++i) if(i!=6)
    CHECK(!memcmp(&rest.phrase.rows[i],&all.phrase.rows[i],sizeof(PhraseRow)));
  batchTap(4,1);batchTap(0,0);batchTap(4,0);batchTap(8,0);batchTap(4,0);
  CHECK(s.humanMissing());CHECK(s.blocked());
  CHECK(hear().phrase.rows[2].dynamics.micros==0);
  CHECK(std::string(batchText(13,0))=="Check Human >");
  batchTap(13,0);CHECK(commits==0);CHECK(suggestView==SuggestView::human);
  CHECK(std::string(batchText(3,0))=="No soft hits");
  batchTap(4,0);CHECK_FALSE(s.blocked());
  batchTap(13,0);CHECK(commits==1);
  CHECK(ph.rows[2].dynamics.micros==-1062);CHECK(evolveFill::blank(ph.rows[6]));
}

TEST_CASE_FIXTURE(PatternEditor,"Pattern Human guards Flat inheritance even after X moves the last addition") {
  p.chains[0].rows[1].phrase=1;phraseClear(&p.phrases[1]);
  auto& next=p.phrases[1].rows[0];writeNote(next,48,0);next.volume=EMPTY_VALUE_16;
  pattern();batchTap(3,2);batchTap(7,2);
  auto& s=batch.suggestion;
  CHECK(s.changes().keep==StepMask(0x4000));
  CHECK(hear().phrase.rows[14].volume==100);
  batchTap(12,2);CHECK(s.changes().keep==StepMask(0x1000));
  for(int n=0;n<32;++n) {
    batchTap(8,1);
    auto h=hear();
    CHECK(h.phrase.rows[12].volume==100);
    CHECK(h.phrase.rows[12].dynamics.micros==s.human.micros(12));
  }
  next.volume=80;batchTap(13,0);CHECK(commits==0);CHECK_FALSE(batchOpen);
}

TEST_CASE_FIXTURE(PatternEditor,"Pattern Human refuses crossed hits over a loop or into the next phrase") {
  int dest=0;
  SUBCASE("loop") {}
  SUBCASE("next chain slot") { dest=1;p.chains[0].rows[1].phrase=1;phraseClear(&p.phrases[1]); }
  auto& down=p.phrases[dest].rows[0];writeNote(down,48,0);down.volume=100;
  down.dynamics.micros=-182000;down.dynamics.wideTiming=1;
  pattern(16);batchTap(3,2);batchTap(7,2);
  auto& s=batch.suggestion;
  rhythmControl(6).set(100);
  for(int i=0;i<256 && !s.blocked();++i) batchTap(8,1);
  REQUIRE(s.groove.collision);CHECK(s.tailFrom==16);CHECK(s.tailTo==1);
  CHECK(hear().phrase.rows[15].dynamics.micros==0);
  batchTap(13,0);CHECK(commits==0);CHECK(batchOpen);
  rhythmControl(6).set(25);CHECK_FALSE(s.blocked());
  batchTap(13,0);CHECK(commits==1);
  CHECK(ph.rows[15].dynamics.micros>0);CHECK(ph.rows[15].dynamics.micros<=3000);
}

TEST_CASE_FIXTURE(PatternEditor,"Pattern Human alone monitors clock changes and leaves track swing inherited") {
  p.grooveSettings.track[0]=158;pattern();batchTap(3,2);batchTap(7,2);
  auto& s=batch.suggestion;
  CHECK(s.needsClock());CHECK_FALSE(s.groove.active());
  auto first=hear();CHECK(first.phrase.rows[2].swing==0);
  p.grooves[0].speed[0]=5;CHECK(refreshPatternClock());CHECK(s.blocked());
  auto dry=hear();CHECK(dry.phrase.rows[2].dynamics.micros==0);CHECK(dry.phrase.rows[2].volume==100);
  batchTap(13,0);CHECK(commits==0);
  p.grooves[0].speed[0]=6;CHECK(refreshPatternClock());CHECK_FALSE(s.blocked());
  CHECK(!memcmp(first.phrase.rows,hear().phrase.rows,sizeof(ph.rows)));
  batchTap(13,0);CHECK(commits==1);CHECK(p.grooveSettings.track[0]==158);
}
}
}

namespace touch::rhythm_test {
namespace {
TEST_CASE_FIXTURE(PatternEditor,"Pattern Human on chop 128 respects a partial range and a missing swing target") {
  sampleSliceInitEven(&p.instruments[0].chip.sample,sliceModeEqual,128);
  REQUIRE(writeChop(ph.rows[0],127,0,p.pitchTable.length));
  ph.rows[0].volume=73;ph.rows[0].timing=1;
  batch.range(0,13);auto original=ph;
  pattern();batchTap(9,2);batchTap(3,2);batchTap(8,2);batchTap(7,2);
  CHECK(batch.suggestion.blocked());CHECK(std::string(batchText(3,0))=="Check Groove");
  auto base=hear();
  CHECK(base.phrase.rows[6].volume==73);CHECK(base.phrase.rows[6].dynamics.micros==0);
  batchTap(13,0);CHECK(commits==0);CHECK(suggestView==SuggestView::groove);
  batchTap(8,1);auto draft=hear();
  for(int i:{0,2,14,15}) CHECK(!memcmp(&original.rows[i],&draft.phrase.rows[i],sizeof(PhraseRow)));
  auto& r=draft.phrase.rows[6];
  CHECK(r.fx[0].command==fxSLI);CHECK(r.fx[0].value==128);
  CHECK(r.swing==159);CHECK(r.dynamics.micros==4275);
  batchTap(13,0);CHECK(commits==1);CHECK(!memcmp(draft.phrase.rows,ph.rows,sizeof(ph.rows)));
}
}
}

namespace touch::rhythm_test {
TEST_CASE_FIXTURE(Editor,"Step Editor Beat keypad follows the old note and one Done commits all rows") {
  auto& p=chipnomadState->project;
  p.tickRate=32;
  getInstrumentFunctions(InstrumentType::Sample).init(&p.instruments[0]);
  auto& sample=p.instruments[0].chip.sample;
  sample.frameCount=720; sample.channels=1; sample.sampleRate=8000;
  sample.data=static_cast<int16_t*>(calloc(720,sizeof(int16_t)));
  auto& rows=p.phrases[0].rows;
  rows[0].instrument=rows[1].instrument=0;
  rows[2].note=EMPTY_VALUE_8; rows[2].volume=EMPTY_VALUE_16;
  stepTop=stepPreviews=0;
  REQUIRE(beginSteps(1,false));
  CHECK(std::string(stepCell(7,2))=="0 Beat");
  stepTap(7,2);
  REQUIRE(tools==Dock::stepPad);
  CHECK(std::string(stepCell(8,0))=="1/8");
  stepTap(8,0); stepTap(12,0);
  stepTap(4,1);
  REQUIRE(tools==Dock::stepEdit);
  CHECK(step==1); CHECK(noteShift(0)==-93750); CHECK(stepPreviews==1);
  stepTap(11,2); stepTap(10,2); stepTap(12,1);
  stepTap(3,0);
  CHECK(step==0);
  CHECK(std::string(stepCell(7,2))=="-1/8 Beat");
  CHECK(std::string(stepCell(1,0)).find("Earlier")!=std::string::npos);
  CHECK(std::string(stepCell(12,2))=="Track");
  stepTap(5,0);
  CHECK(visibleStep(2).note==EMPTY_VALUE_8);
  stepTap(5,1);
  CHECK(step==2); CHECK(visibleStep(2).note==48); CHECK(visibleStep(2).volume==100);
  CHECK(stepPreviews==2);
  stepTap(12,2); stepTap(9,0); stepTap(12,1); stepTap(9,0);
  stepTap(3,1);
  CHECK(tools==Dock::stepPad); CHECK(step==2);
  stepTap(12,3); stepTap(3,1);
  CHECK(step==0);
  CHECK(commits==0);
  CHECK(rows[0].dynamics.micros==0);
  CHECK(rows[2].note==EMPTY_VALUE_8);
  stepTap(13,2);
  CHECK(commits==1); CHECK(rows[2].note==48);
  CHECK(rows[1].fx[0].command==fxRSN);
  CHECK(rows[1].fx[0].value*100/255==60);
  CHECK(rows[2].fx[0].command==fxDSN);
  CHECK(rows[2].fx[0].value*100/255==10);
  CHECK(rows[0].dynamics.timingUs(64)==-46875);
  REQUIRE(beginSteps(1,false));
  auto label=[](int time) {
    const auto b=Surface{360,800,Page::phrase,Dock::stepEdit}.bounds(7,0);
    for (auto ev:{Contact::down,Contact::up}) REQUIRE(stepContact(ev,1,12,b.top+4,360,800,time));
  };
  label(1500);
  CHECK(std::string(stepCell(7,2))=="-93.75 ms");
  label(2000);
  CHECK(std::string(stepCell(7,2))=="-3 ticks");
  label(2500);
  CHECK_FALSE(steps.changed(p));
  label(3000); label(3050);
  CHECK(std::string(stepCell(7,2))=="0 Beat");
  stepTap(4,1);
  steps.set(p,StepEditor::Delay,100);
  stepTap(13,0);
  CHECK(commits==1);
  CHECK(rows[0].dynamics.timingUs(32)==-93750);
  CHECK(StepEditor::slot(rows[1],StepEditor::Delay)==-1);
}
}

namespace touch::rhythm_test {
TEST_CASE_FIXTURE(EvolveEditor,"Evolve Apply to Phrase stays open through edits and Cancel returns to the last Apply") {
  using E=EvolvePanel;
  auto& ph=chipnomadState->project.phrases[0];
  auto tap=[](int id,int column=0) {
    REQUIRE(evolvePanel.rowFor(id)>=0);
    evolveTap(evolvePanel.rowFor(id),column);
  };
  evolvePanel.detail=E::Velocity;
  layoutEvolve();
  const auto row=ph.rows[0];
  rhythmControl(E::Velocity).set(58);
  tap(E::Apply);
  REQUIRE(batchOpen); REQUIRE(evolveMenu);
  CHECK(evolvePanel.detail==E::Velocity);
  CHECK(ph.evolve.velocity==58);
  CHECK(commits==1); CHECK(appliedEvolve==0);
  CHECK_FALSE(rhythmDirty);
  CHECK(std::string(evolveCell(evolvePanel.rowFor(E::Apply),0))=="Applied to Phrase 0");
  CHECK(std::string(evolveCell(evolvePanel.rowFor(E::Transport),2))=="Done");
  tap(E::Apply);
  CHECK(commits==1);
  rhythmControl(E::Velocity).set(72);
  CHECK(std::string(evolveCell(evolvePanel.rowFor(E::Transport),2))=="Cancel");
  CHECK(hear().phrase.evolve.velocity==72);
  CHECK(ph.evolve.velocity==58);
  tap(E::Apply);
  REQUIRE(evolveMenu); CHECK(ph.evolve.velocity==72); CHECK(commits==2);
  SUBCASE("Done") {
    CHECK(std::string(evolveCell(evolvePanel.rowFor(E::Transport),2))=="Done");
  }
  SUBCASE("Cancel a later draft") {
    rhythmControl(E::Velocity).set(92);
    CHECK(hear().phrase.evolve.velocity==92);
  }
  tap(E::Transport,2);
  CHECK_FALSE(batchOpen); CHECK_FALSE(evolveMenu);
  CHECK(ph.evolve.velocity==72);
  CHECK(commits==2);
  CHECK(appliedEvolve==0);
  CHECK(!std::memcmp(&ph.rows[0],&row,sizeof(row)));
}
}
