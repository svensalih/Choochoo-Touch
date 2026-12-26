#include "doctest.h"
#include "touch_panel.h"
#include "touch_tempo.h"
#include "touch_wave_edit.h"
#include "touch_harmony.h"
#include "screen_project.h"
#include <vector>
#include <thread>

// Run the Android gesture and editor code with synthetic SDL contacts.
// Only platform I/O, preview dispatch, and bitmap rendering are mocked.
namespace touch {
namespace testSurface {
static Page view;
static Page page() { return view; }
static Dock tools=Dock::closed;
static int cInstrument=0,projectModified=0,heard=0;
static bool audition=false;
static int screenSampleSettings=1;
static int* currentScreen=nullptr;
static bool recording() { return false; }
static struct { ClockSource clockSource; } appSettings;
struct TestProject { Instrument instruments[1]; float tickRate; int pitchTable; };
static struct { TestProject project; } state;
static auto* chipnomadState=&state;
static void touchInvalidate() {}
static void appPublishProjectEdit() {}
static void screenMessage(int,const char*) {}
static const char* number(const char*,int) { return ""; }
static void silence() { audition=false; }
static void listen() { heard=-1; }
static int sampleRoot(int) { return 36; }
static bool repeating=false;
static uint32_t firstFrame,lastFrame;
static int playingStart=-1,playingEnd=-1,starts=0;
static void updateEditorRegion(const InstrumentSample* s,bool loop) {
  firstFrame=sampleFirst(*s); lastFrame=sampleLast(*s);
  playingStart=s->start; playingEnd=s->end; repeating=loop;
}
static bool playEditorRegion(const InstrumentSample* s,bool loop) {
  ++starts;
  updateEditorRegion(s,loop);
  return true;
}
static int previewSampleFrame() { return 2000; }
static int editorPreviewFrame(const void*) { return -1; }
static struct { int preparePreviewInstrument(TestProject*,int,Instrument*) { return 0; } } audioManager;
static void previewEffectRow(PhraseRow* row,FXCell,bool) { heard=row->fx[1].value; }
static WaveWindow window;
static WaveWindow touchWindow() { return window; }
static void touchSetWindow(WaveWindow v) { window=v; }
static bool simulateEdit=false;
static bool touchProcessWave(int op,InstrumentSample& previous) {
  if (!simulateEdit) return false;
  auto& s=state.project.instruments[0].chip.sample;
  if (op>=0) {
    previous=s;
    previous.data=(int16_t*)calloc(s.frameCount,sizeof(int16_t));
    previous.data[0]=s.data[0]+1;
  }
  std::swap(s,previous);
  return true;
}
static void touchChopRedraw(int) {}
static void touchDraftMarkers(const InstrumentSample&,int) {}
static uint64_t testRevision=0;
static uint64_t editHistoryRevision() { return testRevision; }
static int requestedBeat=-1;
static void openSampleMusic(int mode) { requestedBeat=mode; }
#include "touch_chop.inc"
#include "touch_direct.inc"

struct Fixture {
  InstrumentSample& s=state.project.instruments[0].chip.sample;
  std::vector<int16_t> pcm;
  Fixture():pcm(48000) {
    directCancel();
    testSurface::resetSampleTools();
    waveMetrics.store((40u<<16)|48);
    appSettings.clockSource=ClockSource::internal;
    view=Page::sampler;
    s={}; s.frameCount=48000; s.end=255; s.data=pcm.data(); s.sampleRate=48000; s.channels=1;
    window={0,48000};
    sampleSliceInitEven(&s,sliceModeEqual,4);
    chop.open(s);
    state.project.tickRate=50;
    heard=starts=0; audition=repeating=chop.repeat=false;
  }
  ~Fixture() { waveMetrics.store(0); directCancel(); s.data=nullptr; chop.mode=ChopEditor::closed; }
  void send(Contact event,int x,unsigned time,int finger=1,int y=350) {
    // Existing gesture fixtures use a 0..400 logical waveform. Android
    // reports these contacts inside the inset 40..360 pixel area.
    if (y>=Surface{400,800,view}.y(4) && y<Surface{400,800,view}.y(14) &&
        tempoPage==Page::detail && view==Page::sampler) x=40+x*4/5;
    REQUIRE(testSurface::directContact(event,finger,x,y,400,800,time));
  }
  void tap(int x,unsigned time,int y=350) {
    send(Contact::down,x,time,1,y);
    send(Contact::up,x,time+30,1,y);
  }
  void tapDone() {
    // Use the physical position at the right of the action row. Verify both
    // the label and the action, so a change in column count can't trigger Undo.
    const Surface panel{400,800,view};
    const bool saved=chopOpen;
    chopOpen=chop.active();
    const int id=panel.hit(360,row(13));
    chopOpen=saved;
    REQUIRE(id>=100);
    const int r=(id-100)/8,c=(id-100)%8;
    REQUIRE(r==13);
    REQUIRE(std::strcmp(chop.text(s,r,c),"Done")==0);
    chop.tap(s,r,c);
    REQUIRE(chop.mode==ChopEditor::closed);
  }
  int row(int r) {
    Surface panel{400,800,view};
    return (panel.y(r)+panel.y(r+1))/2;
  }
};

TEST_CASE_FIXTURE(Fixture,"Inward grips stage relative trim changes without touching the screen edge") {
  chop.mode=ChopEditor::closed;
  auto area=waveArea(400);
  CHECK(area.left==40);
  CHECK(area.width==320);
  CHECK(area.grip==48);
  auto finger=[&](Contact event,int x,int t) {
    REQUIRE(testSurface::directContact(event,1,x,row(13),400,800,t));
  };
  finger(Contact::down,80,10);
  REQUIRE(direct.marker==waveStart);
  finger(Contact::motion,112,40);
  auto handles=testSurface::waveHandles(area.width);
  CHECK(handles.active==handles.start);
  CHECK(std::abs(handles.start-32)<=1);
  finger(Contact::up,112,60);
  CHECK(chop.mode==ChopEditor::trim);
  finger(Contact::down,320,80);
  finger(Contact::up,288,120);
  CHECK(std::abs(int(boundary(chop.pending,waveEnd))-43200)<200);
  CHECK(s.start==0);
  chop.tap(s,14,0);
  CHECK(chop.mode==ChopEditor::closed);
  CHECK(s.start>0);
  CHECK(s.end<255);
  chop.open(s);
  tapDone();
  CHECK(chop.history.depth==1);
  testSurface::resetSampleTools();
  chop.bind(s);
  CHECK(chop.history.depth==0);
}

TEST_CASE_FIXTURE(Fixture,"Loop handle moves independently from trim and can be undone") {
  s.loopMode=1;
  s.loopStart=0;
  chop.mode=ChopEditor::closed;
  send(Contact::down,30,10,1,row(4));
  REQUIRE(direct.marker==waveLoop);
  send(Contact::up,130,80,1,row(4));
  CHECK(s.loopStart>0);
  CHECK(s.start==0);
  CHECK(s.end==255);
  CHECK(chop.history.depth==1);
  chop.tap(s,13,0);
  CHECK(s.loopStart==0);
}

TEST_CASE_FIXTURE(Fixture,"Sample tools separate cut methods from audio processing and keep history") {
  pcm[12000]=30000; pcm[24000]=16000;
  for (int i=0;i<4;i++) {
    chop.open(s);
    chop.tap(s,11+i/2,i%2);
    CHECK(chop.mode==ChopEditor::equal+i);
  }
  chop.open(s,ChopEditor::equal);
  chop.tap(s,12,1);
  CHECK(chop.mode==ChopEditor::closed);
  CHECK(sampleSliceBoundCount(&s)==128);
  chop.open(s,ChopEditor::process);
  CHECK(std::strcmp(chop.text(s,14,0),"Save / WAV")==0);
  tapDone();
  chop.tap(s,13,0);
  CHECK(sampleSliceBoundCount(&s)==4);
}

TEST_CASE_FIXTURE(Fixture,"Trim stages both handles, cancels cleanly and resets only after apply") {
  chop.beginTrim(s);
  REQUIRE(chop.mode==ChopEditor::trim);
  for(int r:{12,13,14}) for(int c=0;c<(r==13?4:2);++c) {
    CHECK_FALSE(std::strstr(chop.text(s,r,c),"Reset"));
    CHECK_FALSE(std::strstr(chop.text(s,r,c),"Undo"));
  }
  send(Contact::down,0,20);
  send(Contact::up,40,120);
  CHECK(chop.pending.start>0);
  CHECK(s.start==0);
  chop.tap(s,14,1);
  CHECK(s.start==0);
  CHECK(chop.history.depth==0);
  chop.beginTrim(s);
  send(Contact::down,0,320);
  send(Contact::up,40,420);
  send(Contact::down,399,520);
  send(Contact::up,359,620);
  CHECK(chop.pending.start>0);
  CHECK(chop.pending.end<255);
  CHECK(s.start==0);
  CHECK(s.end==255);
  chop.tap(s,14,0);
  CHECK(chop.history.depth==1);
  CHECK(s.start>0);
  CHECK(s.end<255);
  CHECK(window.first==boundary(s,waveStart));
  CHECK(window.last==boundary(s,waveEnd));
  CHECK(window.span()<48000);
  CHECK(std::strcmp(chop.text(s,13,2),"Reset trim")==0);
  auto limited=window;
  showWave(s,{0,48000});
  CHECK(window.span()==limited.span());
  chop.tap(s,13,2);
  CHECK(window.span()==48000);
  CHECK(s.start==0);
  CHECK(s.end==255);
  CHECK(s.sliceBounds[1]==12000);
  CHECK(s.data==pcm.data());
  chop.tap(s,13,0);
  CHECK(window.span()==limited.span());
  chop.tap(s,13,1);
  CHECK(window.span()==48000);
}
TEST_CASE_FIXTURE(Fixture,"Wave audition keeps the instrument settings for an unsliced sample") {
  s.slice=0;
  chop.mode=ChopEditor::closed;
  tap(100,50,row(12));
  CHECK(heard==-1);
}
TEST_CASE_FIXTURE(Fixture,"BPM fractional display survives opening and closing the tempo pad") {
  REQUIRE(tempo::update(state.project.tickRate,864));
  const auto saved=state.project.tickRate;
  CHECK(std::strcmp(bpmText(),"86.4 BPM")==0);
  openTempo(false);
  closeTempo();
  CHECK(state.project.tickRate==saved);
  openTempo(true);
  CHECK(std::strcmp(padText(12,0),"86.4 BPM")==0);
  closeTempo();
  CHECK(state.project.tickRate==saved);
  setBpm(80);
  CHECK(std::strcmp(bpmText(),"80 BPM")==0);
}
TEST_CASE_FIXTURE(Fixture,"BPM pad has no erase action and an entered value replaces the current tempo") {
  tap(360,100,row(1));
  CHECK(Surface{400,800,view}.columnsAt(13)==2);
  CHECK(std::strcmp(padText(13,1),"Close")==0);
  tap(220,200,row(12));
  tap(360,300,row(12));
  tap(350,400,row(13));
  CHECK(currentBpm()==80);
}
TEST_CASE_FIXTURE(Fixture,"Wave taps audition, hold adds once, double on the same cut merges, undo and redo") {
  tap(150,100);
  CHECK(heard==2);
  send(Contact::down,150,500);
  testSurface::directTick(951);
  send(Contact::up,150,1020);
  REQUIRE(sampleSliceBoundCount(&s)==5);
  CHECK(s.sliceBounds[2]==18000);
  tap(149,1300);
  tap(151,1480);
  CHECK(sampleSliceBoundCount(&s)==4);
  CHECK(s.sliceBounds[2]==24000);
  chop.tap(s,13,0);
  CHECK(s.sliceBounds[2]==18000);
  chop.tap(s,13,1);
  CHECK(s.sliceBounds[2]==24000);
  CHECK(s.data==pcm.data());
}
TEST_CASE_FIXTURE(Fixture,"A pinch beginning on a moving cut abandons its draft and consumes both releases") {
  send(Contact::down,100,10);
  send(Contact::motion,120,40);
  testSurface::directTick(45);
  REQUIRE(gestureReadout()!=nullptr);
  send(Contact::down,280,50,2);
  send(Contact::motion,40,60);
  send(Contact::motion,360,70,2);
  send(Contact::up,360,80,2);
  send(Contact::motion,120,90);
  send(Contact::up,120,100);
  CHECK(window.first==12000);
  CHECK(window.last==36000);
  CHECK(s.sliceBounds[1]==12000);
  CHECK(chop.history.depth==0);
  CHECK(heard==0);
  send(Contact::down,60,200);
  send(Contact::motion,160,240);
  send(Contact::up,160,250);
  CHECK(window.first==6000);
  CHECK(window.last==30000);
  tap(180,500);
  tap(180,650);
  CHECK(window.span()==48000);
}
TEST_CASE_FIXTURE(Fixture,"Wave cut drag respects zoom, clamps before next slice and creates one undo per gesture") {
  window={6000,30000};
  send(Contact::down,100,10);
  send(Contact::motion,120,40);
  send(Contact::motion,145,60);
  send(Contact::up,150,80);
  CHECK(chop.history.depth==1);
  CHECK(s.sliceBounds[1]==15000);
  send(Contact::down,150,100);
  send(Contact::up,390,180);
  CHECK(s.sliceBounds[1]==23999);
  chop.tap(s,13,0);
  CHECK(s.sliceBounds[1]==15000);
  CHECK(window.first==6000);
  CHECK(window.last==30000);
  send(Contact::down,150,200);
  send(Contact::up,160,280);
  CHECK_FALSE(chop.history.step(s,true));
}
TEST_CASE_FIXTURE(Fixture,"Dense cuts require zoom, motion cancellation and tapping near edges leave the source intact") {
  sampleSliceInitEven(&s,sliceModeEqual,128);
  tap(200,40);
  tap(200,190);
  CHECK(sampleSliceBoundCount(&s)==128);
  window={23250,24750};
  send(Contact::down,200,600);
  send(Contact::motion,244,710);
  testSurface::directTick(740);
  testSurface::directCancel();
  CHECK(s.sliceBounds[64]==24000);
  CHECK(chop.history.depth==0);
  tap(200,1200);
  tap(200,1320);
  CHECK(sampleSliceBoundCount(&s)==127);
  chop.tap(s,13,0);
  CHECK(sampleSliceBoundCount(&s)==128);
}
TEST_CASE_FIXTURE(Fixture,"Two-digit tempo waits for input, close commits and invalid tempo leaves the project unchanged") {
  view=Page::phrase;
  tap(360,100,row(14));
  tap(120,200,row(12));
  tap(360,300,row(12));
  CHECK(currentBpm()==125);
  testSurface::directTick(1150);
  CHECK(currentBpm()==70);
  tap(280,1300,row(12));
  tap(280,1400,row(12));
  tap(280,1500,row(12));
  testSurface::directTick(2400);
  CHECK(currentBpm()==70);
  tap(200,2600,row(12));
  tap(360,2700,row(12));
  tap(350,2800,row(13));
  CHECK(currentBpm()==80);
  CHECK(tempoPage==Page::detail);
}

TEST_CASE_FIXTURE(Fixture,"Tempo digits, drag and tap share the project clock and respect external sync") {
  tap(360,100,row(1));
  REQUIRE(tempoPage==view);
  CHECK(bpmText()!=nullptr);
  CHECK(std::strcmp(padText(13,0),"Tap tempo")==0);
  tap(40,200,row(11));
  tap(120,320,row(11));
  CHECK(currentBpm()==125);
  tap(360,440,row(12));
  CHECK(currentBpm()==120);
  tap(350,550,row(13));
  REQUIRE(tempoPage==Page::detail);
  send(Contact::down,355,600,1,row(1));
  send(Contact::motion,355,630,1,row(1)-40);
  CHECK(currentBpm()==130);
  send(Contact::up,355,640,1,row(1)-40);
  send(Contact::down,355,700,1,row(1));
  send(Contact::up,355,1200,1,row(1));
  REQUIRE(tappingTempo);
  tap(200,1500,row(11));
  tap(200,2100,row(11));
  CHECK(currentBpm()==100);
  closeTempo();
  appSettings.clockSource=ClockSource::midiClock;
  tap(355,2400,row(1));
  CHECK(tempoPage==Page::detail);
  send(Contact::down,355,2500,1,row(1));
  send(Contact::up,355,2600,1,row(1)-40);
  CHECK(currentBpm()==100);
}
}
}

TEST_CASE("Moving trim handles keeps interior cut frames and prevents collapsed slices") {
  InstrumentSample s{};
  s.frameCount=48000;
  s.end=255;
  for (auto mode:{sliceModeEqual,sliceModeLazy,sliceModeAuto}) {
    s.start=0; s.end=255; s.trimFirst=s.trimLast=0;
    sampleSliceInitEven(&s,mode,4);
    REQUIRE(touch::moveMarker(s,touch::waveStart,30000,false));
    REQUIRE(touch::moveMarker(s,touch::waveEnd,20000,false));
    CHECK(s.sliceBounds[0]==sampleFirst(s));
    CHECK(s.sliceBounds[0]<12000);
    CHECK(s.sliceBounds[1]==12000);
    CHECK(s.sliceBounds[3]==36000);
    CHECK(sampleMarkerToEndFrame(s.frameCount,s.end)>36000);
    CHECK(sampleDecodeSliceMode(s.slice)==mode);
    CHECK(touch::moveMarker(s,2,900,false));
    CHECK(s.sliceBounds[2]==12001);
  }
  s.start=0; s.end=255; s.trimFirst=s.trimLast=0;
  s.slice=sampleEncodeSlice(sliceModeEqual,128);
  memset(s.sliceBounds,0,sizeof(s.sliceBounds));
  REQUIRE(touch::moveMarker(s,127,47000,false));
  CHECK(s.sliceBounds[126]==47250);
  CHECK(s.sliceBounds[127]==47251);
  CHECK(sampleSliceDelete(&s,127)==126);
  CHECK(sampleSliceBoundCount(&s)==127);
}
TEST_CASE("Zero snap is optional and bounded to the neighboring cuts") {
  InstrumentSample s{};
  s.frameCount=1000; s.end=255; s.channels=2; s.sampleRate=48000;
  std::vector<int16_t> pcm(2000,3000);
  pcm[1021]=-3000;
  s.data=pcm.data();
  sampleSliceInitEven(&s,sliceModeEqual,4);
  REQUIRE(touch::moveMarker(s,2,509,false));
  CHECK(s.sliceBounds[2]==509);
  REQUIRE(touch::moveMarker(s,2,509,true));
  CHECK(s.sliceBounds[2]==510);
  CHECK(touch::snapCut(s,509,501,509)==509);
}

TEST_CASE("Cropping rebases interior cuts including manual corrections") {
  InstrumentSample s{};
  s.frameCount=48000;
  s.start=20;
  s.end=221;
  sampleSliceInitEven(&s,sliceModeAuto,4);
  s.sliceBounds[2]=22345;
  uint32_t first=touch::boundary(s,touch::waveStart);
  uint32_t last=touch::boundary(s,touch::waveEnd);
  CHECK_FALSE(touch::rebaseCuts(s,first,s.sliceBounds[3]));
  REQUIRE(touch::rebaseCuts(s,first,last));
  CHECK(s.sliceBounds[0]==0);
  CHECK(s.sliceBounds[2]==22345-first);
  CHECK(sampleSliceBoundCount(&s)==4);
}

namespace touch::testSurface {
TEST_CASE_FIXTURE(Fixture,"Live region follows finger, Cancel, Apply, Undo, Redo and Reset without retriggering") {
  chop.mode=ChopEditor::closed;
  s.slice=0;
  chop.play(s);
  CHECK(playingStart==0);
  CHECK(playingEnd==255);
  chop.toggleLoop(s);
  CHECK(repeating);
  CHECK(s.loopMode==0);
  send(Contact::down,10,10,1,row(9));
  send(Contact::motion,85,40,1,row(9));
  CHECK(playingStart>0);
  CHECK(s.start==0);
  send(Contact::up,85,60,1,row(9));
  REQUIRE(chop.mode==ChopEditor::trim);
  CHECK(playingStart==chop.pending.start);
  chop.tap(s,14,1);
  CHECK(playingStart==0);
  send(Contact::down,390,90,1,row(9));
  send(Contact::motion,310,110,1,row(9));
  CHECK(playingEnd<255);
  CHECK(s.end==255);
  send(Contact::up,310,140,1,row(9));
  int end=playingEnd;
  chop.toggleLoop(s);
  CHECK_FALSE(repeating);
  CHECK(playingEnd==end);
  chop.tap(s,14,0);
  CHECK(s.end==end);
  chop.tap(s,13,0);
  CHECK(playingEnd==255);
  chop.tap(s,13,1);
  CHECK(playingEnd==end);
  chop.resetTrim(s);
  CHECK(playingEnd==255);
  CHECK(starts==1);
}

TEST_CASE_FIXTURE(Fixture,"Cancelled drags and zoom leave the audition region intact") {
  chop.mode=ChopEditor::closed;
  chop.play(s);
  send(Contact::down,0,10,1,row(9));
  send(Contact::motion,50,40,1,row(9));
  REQUIRE(playingStart>0);
  testSurface::directCancel();
  CHECK(playingStart==0);
  window={11000,35000};
  chop.toggleLoop(s);
  CHECK(playingStart==0);
  CHECK(playingEnd==255);
  CHECK(starts==1);
}

TEST_CASE_FIXTURE(Fixture,"Lazy inserts a cut at the playing cursor without interrupting the loop") {
  chop.open(s,ChopEditor::lazy);
  chop.toggleLoop(s);
  chop.tap(s,12,0);
  REQUIRE(starts==1);
  REQUIRE(repeating);
  chop.tap(s,12,1);
  CHECK(boundary(s,chop.selected)==2000);
  CHECK(starts==1);
  CHECK(audition);
}
}

namespace touch::testSurface {
struct HarmonyFixture: Fixture {
  HarmonyFixture(){
    currentScreen=&screenSampleSettings;
    source::library.reset();
    projectModified=0;
    s.sampleRate=24000;
    chop.snap=false;
  }
  ~HarmonyFixture() {
    chop.analysis.cancel();
    currentScreen=nullptr;
  }
  void tones(int change,bool extra=false) {
    for (int i=0;i<int(s.frameCount);++i) {
      double z=0;
      for(double f:{220.,277.18,329.63})
        z+=std::sin(f*music::detail::tau*i/s.sampleRate*(i<change?1:std::exp2(5./12)));
      if (extra) z+=std::sin((i<change?390.:415.)*music::detail::tau*i/s.sampleRate);
      s.data[i*s.channels]=int16_t(z*5200);
      if (s.channels==2) s.data[2*i+1]=-s.data[2*i];
    }
  }
  void start() {
    chop.tap(s,10,2);
    REQUIRE(chop.mode==ChopEditor::harmonic);
    CHECK(chop.analysis.busy());
    CHECK_FALSE(*chop.text(s,14,0));
    CHECK(std::strcmp(chop.text(s,14,1),"Cancel")==0);
  }
  void wait() {
    for (int tries=0;tries<5000 && chop.analysis.busy();++tries) {
      chop.pollHarmony();
      std::this_thread::sleep_for(std::chrono::milliseconds(1));
    }
    REQUIRE_FALSE(chop.analysis.busy());
  }
};

TEST_CASE_FIXTURE(HarmonyFixture,"Harmony auditions drafts, preserves independent marker edits and commits once") {
  tones(24000);
  s.stretchMode=1;
  s.music={source::identity(s),0,120000,5};
  const auto saved=pcm;
  CHECK(std::strcmp(chop.text(s,10,2),"Harmony")==0);
  start();
  wait();
  REQUIRE(chop.harmonyReady());
  REQUIRE(sampleSliceBoundCount(&chop.pending)==2);
  CHECK(chop.pending.sliceBounds[1]==24000);
  CHECK(chop.canAlign());
  CHECK(chop.analysis.music.milliBpm==120000);
  chop.toggleLoop(s);
  tap(300,100);
  CHECK(repeating);
  CHECK(firstFrame==24000);
  CHECK(lastFrame==48000);
  send(Contact::down,200,200);
  send(Contact::motion,225,230);
  send(Contact::up,225,265);
  CHECK(chop.pending.sliceBounds[1]==27000);
  CHECK(firstFrame==27000);
  CHECK(sampleSliceBoundCount(&s)==4);
  CHECK(chop.history.depth==0);
  CHECK_FALSE(projectModified);
  chop.tap(s,13,1);
  CHECK(chop.more);
  CHECK(chop.pending.sliceBounds[1]==24000);
  chop.tap(s,13,0);
  CHECK(chop.pending.sliceBounds[1]==27000);
  chop.tap(s,12,0);
  CHECK(chop.aligned);
  CHECK(chop.pending.sliceBounds[1]==24000);
  chop.tap(s,12,0);
  CHECK(chop.pending.sliceBounds[1]==27000);
  chop.tap(s,14,0);
  REQUIRE(chop.mode==ChopEditor::closed);
  CHECK(projectModified);
  CHECK(chop.history.depth==1);
  CHECK(s.sliceBounds[1]==27000);
  CHECK(s.stretchMode==0);
  CHECK(s.music.key==5);
  CHECK(pcm==saved);
  chop.tap(s,13,0);
  CHECK(sampleSliceBoundCount(&s)==4);
  CHECK(s.stretchMode==1);
  chop.tap(s,13,1);
  CHECK(s.sliceBounds[1]==27000);
  CHECK(sampleSliceBoundCount(&s)==2);
}

TEST_CASE_FIXTURE(HarmonyFixture,"Harmony detects stereo in opposite polarity and respects absolute trim and a pickup") {
  pcm.resize(2*s.frameCount);
  s.data=pcm.data(); s.channels=2;
  s.trimFirst=1200; s.trimLast=46500;
  tones(25200+960);
  s.music={source::identity(s),1200,120000,2};
  chop.open(s);
  start(); wait();
  REQUIRE(sampleSliceBoundCount(&chop.pending)==2);
  CHECK(chop.pending.sliceBounds[0]==1200);
  CHECK(chop.pending.sliceBounds[1]==26160);
  chop.tap(s,12,0);
  CHECK(chop.pending.sliceBounds[1]==25200);
  chop.tap(s,14,1);
  CHECK(chop.mode==ChopEditor::home);
  CHECK(chop.history.depth==0);
  CHECK(s.trimFirst==1200);
  CHECK(s.trimLast==46500);
  CHECK(s.music.first==1200);
  CHECK(sampleSliceBoundCount(&s)==4);
  CHECK_FALSE(projectModified);
}

TEST_CASE_FIXTURE(HarmonyFixture,"Harmony can decline in Strict and still find a broader change without BPM") {
  tones(24000,true);
  start(); wait();
  REQUIRE(chop.harmonyReady());
  CHECK_FALSE(chop.canAlign());
  CHECK_FALSE(*chop.text(s,12,0));
  CHECK_FALSE(*chop.text(s,14,0));
  chop.tap(s,14,0);
  CHECK(chop.mode==ChopEditor::harmonic);
  chop.tap(s,13,1);
  REQUIRE(sampleSliceBoundCount(&chop.pending)==2);
  CHECK(std::abs(int(chop.pending.sliceBounds[1])-24000)<=1200);
  chop.tap(s,14,0);
  CHECK(sampleSliceBoundCount(&s)==2);
  CHECK(!s.music.milliBpm);
}

TEST_CASE_FIXTURE(HarmonyFixture,"Harmony leaves existing slices on silence or short material") {
  start(); wait();
  for (int c:{0,1}) {
    chop.tap(s,13,c);
    CHECK_FALSE(chop.proposed().valid());
    CHECK(chop.pending.slice==0);
    chop.tap(s,14,0);
    CHECK(chop.mode==ChopEditor::harmonic);
  }
  chop.tap(s,14,1);
  s.trimLast=23999;
  chop.tap(s,10,2);
  CHECK(chop.mode==ChopEditor::home);
  CHECK(sampleSliceBoundCount(&s)==4);
  CHECK_FALSE(projectModified);
  CHECK(chop.history.depth==0);
}

TEST_CASE_FIXTURE(HarmonyFixture,"Harmony cancels stale scans and rejects edits after verification") {
  tones(24000);
  start(); chop.pollHarmony();
  REQUIRE(chop.analysis.state==harmony::Analysis::working);
  chop.tap(s,14,1);
  CHECK_FALSE(chop.analysis.busy());
  start(); chop.pollHarmony();
  // Between identity probes. All copied PCM must be checked before publishing.
  pcm[170]++;
  wait();
  CHECK(chop.mode==ChopEditor::home);
  start(); chop.pollHarmony();
  s.trimFirst=300; s.trimLast=48000;
  wait();
  CHECK(chop.mode==ChopEditor::home);
  start(); wait();
  REQUIRE(chop.harmonyReady());
  ++testRevision;
  chop.tap(s,14,0);
  CHECK(chop.mode==ChopEditor::home);
  start();
  currentScreen=nullptr;
  chop.pollHarmony();
  CHECK(chop.mode==ChopEditor::closed);
  CHECK_FALSE(chop.analysis.busy());
  CHECK_FALSE(projectModified);
  CHECK(sampleSliceBoundCount(&s)==4);
}

TEST_CASE_FIXTURE(HarmonyFixture,"Harmony checks input size, stages large clips and validates the last block") {
  using A=harmony::Analysis;
  pcm.resize(500000);
  s.data=pcm.data();
  s.frameCount=pcm.size();
  s.sampleRate=8000;
  chop.open(s);
  CHECK(chop.analysis.begin(0,s,testRevision)==A::tooLong);
  CHECK(chop.analysis.seconds==60);
  s.sampleRate=48000;
  start();
  chop.pollHarmony();
  CHECK(chop.analysis.state==A::copying);
  chop.tap(s,14,1);
  REQUIRE(chop.analysis.state==A::idle);
  start();
  for (int i=0;i<4;i++) chop.pollHarmony();
  REQUIRE(chop.analysis.state==A::working);
  pcm[pcm.size()-2]=1;
  wait();
  CHECK(chop.mode==ChopEditor::home);
  CHECK(sampleSliceBoundCount(&s)==4);
}

TEST_CASE_FIXTURE(HarmonyFixture,"Harmony guards count overflow and never snaps to a trim edge") {
  std::vector<harmony::Candidate> c;
  harmony::Cuts cuts;
  for (unsigned i=1;i<128;++i) c.push_back({i*9000u,.5});
  cuts.collect(c,24000,0);
  CHECK(cuts.valid());
  CHECK(cuts.count==128);
  c.push_back({128*9000,.5});
  cuts.collect(c,24000,0);
  CHECK_FALSE(cuts.valid());
  CHECK(cuts.count>128);
  cuts.collect({{11800,.5},{23900,.6},{47500,.6}},24000,0);
  cuts.render(s,{1,0,120000,0},true);
  CHECK(s.sliceBounds[1]==12000);
  CHECK(s.sliceBounds[2]==24000);
  CHECK(s.sliceBounds[3]==47500);
}

TEST_CASE_FIXTURE(Fixture,"Beat Chop suggests a bar for eight bars and reaches the last of 128 slices") {
  s.sampleRate=44100;
  s.frameCount=std::lround(44100.*32*60/85);
  pcm.resize(s.frameCount);
  s.data=pcm.data();
  chop.open(s);
  s.music={source::identity(s),0,85000,9};
  chop.tap(s,10,0);
  REQUIRE(chop.mode==ChopEditor::beatChop);
  CHECK(chop.beats.suggestion==1);
  CHECK(chop.beatFocus(10,1));
  CHECK(chop.beatFocus(13,0));
  for (int i=0;i<6;++i) {
    chop.tap(s,10+i/2,i%2);
    int parts=4<<i;
    REQUIRE(sampleSliceBoundCount(&chop.pending)==parts);
    for (int j=0;j<parts;++j) {
      auto expected=std::lround(j*44100.*60/85*(8./(1<<i)));
      CHECK(chop.pending.sliceBounds[j]==expected);
    }
  }
  chop.tap(s,14,0);
  REQUIRE(sampleSliceBoundCount(&s)==128);
  CHECK(sampleSliceStartFrame(&s,127,s.start,s.end)==std::lround(127*44100.*15/85));
  CHECK(s.music.key==9);
  chop.tap(s,13,0);
  CHECK(sampleSliceBoundCount(&s)==4);
  chop.tap(s,13,1);
  CHECK(sampleSliceBoundCount(&s)==128);
}

TEST_CASE_FIXTURE(Fixture,"Beat Chop guards missing BPM, an overfull grid and a changed source") {
  source::library.reset();
  s.music={source::identity(s),0,0,9};
  requestedBeat=-1;
  chop.tap(s,10,1);
  CHECK(requestedBeat==1);
  CHECK(chop.mode==ChopEditor::home);
  s.music.milliBpm=120000;
  chop.tap(s,10,0);
  chop.tap(s,10,1);
  CHECK_FALSE(chop.beats.valid());
  CHECK(chop.pending.slice==0);
  chop.tap(s,14,0);
  CHECK(chop.mode==ChopEditor::beatChop);
  chop.tap(s,14,1);
  s.sampleRate=8000;
  s.music={source::identity(s),0,500000,0};
  chop.tap(s,10,1);
  chop.tap(s,12,1);
  CHECK(chop.beats.count>128);
  CHECK(chop.pending.slice==0);
  chop.tap(s,14,0);
  CHECK(sampleSliceBoundCount(&s)==4);
  chop.tap(s,11,1);
  CHECK(chop.beats.valid());
  s.trimFirst=200; s.trimLast=s.frameCount;
  REQUIRE(sampleFirst(s)==200);
  chop.tap(s,14,0);
  CHECK(sampleSliceBoundCount(&s)==4);
  CHECK(chop.history.depth==0);
}

TEST_CASE_FIXTURE(Fixture,"Beat Chop audition, drag, loop and Cancel are independent of saved cuts") {
  s.music={source::identity(s),0,120000,0};
  s.stretchMode=1;
  projectModified=0;
  chop.tap(s,10,0);
  REQUIRE(chop.beats.count==8);
  chop.toggleLoop(s);
  tap(75,100);
  CHECK(firstFrame==6000);
  CHECK(lastFrame==12000);
  CHECK(repeating);
  send(Contact::down,100,200);
  send(Contact::motion,120,240);
  send(Contact::up,120,260);
  CHECK(chop.pending.sliceBounds[2]==14400);
  CHECK(lastFrame==14400);
  CHECK(chop.beats.edited);
  CHECK(s.sliceBounds[2]==24000);
  CHECK_FALSE(projectModified);
  chop.tap(s,14,1);
  CHECK(chop.mode==ChopEditor::home);
  CHECK_FALSE(audition);
  CHECK(chop.history.depth==0);
  CHECK(sampleSliceBoundCount(&s)==4);
  CHECK(s.stretchMode==1);
  chop.tap(s,10,0);
  send(Contact::down,100,400);
  send(Contact::up,120,450);
  chop.tap(s,14,0);
  REQUIRE(s.sliceBounds[2]==14400);
  CHECK(s.stretchMode==0);
  CHECK(chop.history.depth==1);
  CHECK(projectModified);
  chop.tap(s,13,0);
  CHECK(s.stretchMode==1);
  CHECK(s.sliceBounds[2]==24000);
}

TEST_CASE_FIXTURE(Fixture,"Smart Beat keeps trim and pickup, chooses nearby stereo attacks and ignores distant ones") {
  s.channels=2;
  s.trimFirst=1000;
  s.trimLast=47000;
  pcm.resize(2*s.frameCount);
  s.data=pcm.data();
  for (int f:{4900,10800,11400,17200,25800,35100}) {
    pcm[f*2]=30000;
    pcm[f*2+1]=-30000;
  }
  s.music={source::identity(s),5000,120000,2};
  chop.open(s);
  chop.tap(s,10,1);
  chop.tap(s,12,1);
  REQUIRE(chop.beats.pickup);
  REQUIRE(chop.beats.count==8);
  auto points=chop.pending.sliceBounds;
  CHECK(points[0]==1000);
  CHECK(points[1]==5000);
  CHECK(points[2]==10800);
  CHECK(points[3]==17200);
  CHECK(points[4]==23000);
  CHECK(points[5]==29000);
  CHECK(points[6]==35100);
  CHECK(points[7]==41000);
  CHECK(chop.beats.aligned==3);
  chop.tap(s,13,0);
  CHECK(points[2]==11000);
  chop.tap(s,13,1);
  CHECK(points[2]==10800);
  chop.tap(s,14,0);
  CHECK(s.sliceBounds[2]==10800);
  CHECK(s.trimFirst==1000);
  CHECK(s.trimLast==47000);
  CHECK(s.music.first==5000);
  CHECK(s.data==pcm.data());
  CHECK(pcm[21600]==30000);
}

TEST_CASE_FIXTURE(Fixture,"Smart Beat keeps steady material and absorbs sub-5ms tails") {
  for (auto& v:pcm) v=3200;
  s.music={source::identity(s),0,120100,0};
  chop.tap(s,10,1);
  REQUIRE(chop.beats.count==8);
  CHECK(chop.beats.aligned==0);
  CHECK(chop.pending.sliceBounds[7]==41965);
  chop.tap(s,14,1);
  s.music.milliBpm=122000;
  chop.tap(s,10,1);
  chop.tap(s,12,1);
  CHECK(chop.beats.count==9);
  CHECK(chop.pending.sliceBounds[8]==47213);
}

TEST_CASE_FIXTURE(Fixture,"Threshold adjusts draft points without changing the saved cuts") {
  for (int i=0;i<4;i++) pcm[6000+i*10000]=int16_t(30000/(i+1));
  chop.tap(s,11,1);
  REQUIRE(chop.mode==ChopEditor::threshold);
  chop.detect(s,0);
  int many=sampleSliceBoundCount(&chop.pending);
  CHECK(many>=4);
  chop.detect(s,90);
  CHECK(sampleSliceBoundCount(&chop.pending)<many);
  CHECK(sampleSliceBoundCount(&s)==4);
  chop.tap(s,12,1);
  CHECK(sampleDecodeSliceMode(s.slice)==sliceModeEqual);
  chop.tap(s,11,1);
  chop.detect(s,0);
  chop.tap(s,12,0);
  CHECK(sampleSliceBoundCount(&s)==many);
  CHECK(sampleDecodeSliceMode(s.slice)==sliceModeAuto);
  chop.tap(s,13,0);
  CHECK(sampleDecodeSliceMode(s.slice)==sliceModeEqual);
}

TEST_CASE_FIXTURE(Fixture,"Lazy waits for the first Cut and a tapped chop loops in isolation") {
  chop.tap(s,12,0);
  REQUIRE(chop.mode==ChopEditor::lazy);
  CHECK(starts==0);
  chop.tap(s,12,1);
  CHECK(starts==1);
  CHECK(sampleSliceBoundCount(&s)==4);
  chop.tap(s,12,1);
  CHECK(sampleSliceBoundCount(&s)==5);
  chop.toggleLoop(s);
  chop.hear(s,14000);
  CHECK(repeating);
  CHECK(firstFrame==12000);
  CHECK(lastFrame==24000);
  chop.play(s);
  CHECK(firstFrame==0);
  CHECK(lastFrame==48000);
}

TEST_CASE_FIXTURE(Fixture,"Trim preserves sub-marker precision, through history and playback") {
  s.slice=0;
  chop.beginTrim(s);
  REQUIRE(moveMarker(chop.pending,waveStart,1,false));
  REQUIRE(moveMarker(chop.pending,waveEnd,47999,false));
  chop.tap(s,14,0);
  chop.play(s);
  CHECK(firstFrame==1);
  CHECK(lastFrame==47999);
  chop.tap(s,13,0);
  CHECK(firstFrame==0);
  CHECK(lastFrame==48000);
  chop.tap(s,13,1);
  CHECK(firstFrame==1);
  CHECK(lastFrame==47999);
}

TEST_CASE_FIXTURE(Fixture,"Audio edits and marker moves share chronological Undo and Redo") {
  simulateEdit=true;
  s.data=(int16_t*)calloc(s.frameCount,sizeof(int16_t));
  chop.open(s,ChopEditor::process);
  chop.tap(s,11,0);
  chop.tap(s,10,1);
  chop.remember(s);
  s.loopStart=55;
  CHECK(s.data[0]==2);
  chop.tap(s,13,0);
  CHECK(s.loopStart==0);
  chop.tap(s,13,0);
  CHECK(s.data[0]==1);
  chop.tap(s,13,0);
  CHECK(s.data[0]==0);
  for (int i=0;i<3;i++) chop.tap(s,13,1);
  CHECK(s.data[0]==2);
  CHECK(s.loopStart==55);
  free(s.data);
  s.data=nullptr;
  chop.history.clear();
  simulateEdit=false;
}
}

namespace touch::testSurface {
#include "touch_volume_scale.h"
static int volumeDigits=-1,draft,editRow=2,editTrack=0,editRef=0,track=0,*pSongTrack=&track;
static bool previewDirty,editing;
static int touchPhraseRow(){ return 2; }
static int chainId(){ return 0; }
static int stepVolume=-1;
static void touchEditStep(int op,int value) { if (op==3) stepVolume=value; }
static void editHistoryGesture(bool open) { editing=open; }
static bool editHistoryCaptureModel(int) { return true; }
struct EditHistoryScope { explicit EditHistoryScope(const char*) {} };
enum class SoundGroup { basic };
static SoundGroup soundGroup;
static int soundRow;
static int stepTop;
static void changeSound(int,int) {}
#include "touch_volume.inc"
TEST_CASE_FIXTURE(Fixture,"Volume drag and digit entry share the scale and leave Phrase scrolling alone") {
  auto& inst=state.project.instruments[0];
  inst.type=InstrumentType::Sample;
  inst.volume=volumeRaw(100);
  view=Page::instruments;
  auto sendLevel=[&](Contact event,int r,int c,int offset=0) {
    auto bounds=Surface{400,800,view,tools}.bounds(r,c);
    return testSurface::volumeContact(event,1,(bounds.left+bounds.right)/2,(bounds.top+bounds.bottom)/2+offset,400,800);
  };
  REQUIRE(sendLevel(Contact::down,10,0));
  REQUIRE(sendLevel(Contact::motion,10,0,-120));
  REQUIRE(sendLevel(Contact::up,10,0,-120));
  CHECK(inst.volume==255);
  CHECK_FALSE(editing);
  auto pressKey=[&](int r,int c) {
    REQUIRE(sendLevel(Contact::down,r,c));
    REQUIRE(sendLevel(Contact::up,r,c));
  };
  pressKey(10,0);
  pressKey(11,0); pressKey(12,4); pressKey(12,4);
  pressKey(13,2);
  CHECK(volumeShown(inst.volume)==100);
  view=Page::phrase;
  CHECK_FALSE(sendLevel(Contact::down,5,3));
  tools=Dock::numeric;
  volumePad=view;
  draft=100;
  pressKey(12,0); pressKey(12,4); pressKey(13,2);
  CHECK(stepVolume==60);
  CHECK(tools==Dock::closed);
  CHECK(volumePad==Page::detail);
  inst.type=InstrumentType::none;
}
}
