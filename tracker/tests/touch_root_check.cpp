// Run the actual Android handlers against a single in-memory instrument.
#include "touch_panel.h"
#include "touch_root.h"
#include <cassert>
#include <cstring>
#include <thread>
#include "key_fixture.h"
#include "tempo_fixture.h"

namespace touch {
static int cInstrument,screenInstrument,*currentScreen=&screenInstrument,soundSlot=-1;
static bool detailed,audition,projectModified;
static int edits,previews,frame=-1;
enum class ClockSource { internal, external };
static struct { ClockSource clockSource=ClockSource::internal; } appSettings;
static struct { Project project; } state,*chipnomadState=&state;
static root::Editor rootEditor;
static int captures;
static uint64_t revision;
static uint64_t editHistoryRevision() { return revision; }
enum class EditObject { groove };
struct EditHistoryScope { explicit EditHistoryScope(const char*) {} };
static bool editHistoryCapture(EditObject) { ++captures; return true; }
static void silence() { audition=false; frame=-1; }
static void openSound() { soundSlot=cInstrument; }
static bool appHasProject() { return true; }
static void touchInvalidate() {}
static void transport(int) {}
bool selected(int) { return false; }
static const char* number(const char* fmt,int n) {
  static char text[64];
  snprintf(text,sizeof(text),fmt,n);
  return text;
}
static constexpr int MESSAGE_TIME_ERROR=1,MESSAGE_TIME=2;
static int errors;
static void screenMessage(int type,const char*) { if (type==MESSAGE_TIME_ERROR) ++errors; }
static void appPublishProjectEdit() { edits++; }
static bool playEditorRegion(const InstrumentSample* s,bool loop) {
  assert(!loop && sampleFirst(*s)==240 && sampleLast(*s)==11000);
  frame=240; previews++; return true;
}
static int editorPreviewFrame(const void*) { return frame; }
#include "touch_root.inc"
}

int main() {
  using namespace touch;
  auto& inst=state.project.instruments[0];
  inst.type=InstrumentType::Sample;
  auto& s=inst.chip.sample;
  std::vector<int16_t> pcm(12000);
  for (int i=0;i<12000;++i) pcm[i]=int16_t(20000*std::sin(6.28318530718*440*i/48000));
  s.end=255; s.channels=1; s.data=pcm.data(); s.frameCount=12000; s.sampleRate=48000;
  s.trimFirst=240; s.trimLast=11000;
  openRoot();
  assert(!strcmp(rootText(3,0),"Auto Detect"));
  rootTap(3,0);
  assert(!*rootText(14,1));
  for (int i=0;i<3000 && rootEditor.status==root::Editor::working;++i) {
    std::this_thread::sleep_for(std::chrono::milliseconds(1));
    pollRoot();
  }
  assert(strstr(rootText(6,0),"A4") && strstr(rootText(5,0),"Hz"));
  assert(s.rootMidi==0 && !projectModified);
  rootTap(12,0);
  assert(audition && previews==1);
  frame=-1; pollRoot();
  assert(!audition);
  rootTap(7,5); rootTap(10,4);
  assert(strstr(rootText(6,0),"F4"));
  rootTap(14,1);
  assert(edits==1 && projectModified && s.rootMidi==65 && soundSlot==-1);
  openRoot();
  assert(strstr(rootText(2,0),"F4"));
  rootTap(12,1);
  rootTap(14,0);
  assert(edits==1 && s.rootMidi==65);
  openRoot(); rootTap(8,5); rootTap(11,3);
  assert(strstr(rootText(6,0),"B8"));
  rootTap(1,0);
  assert(edits==1 && s.rootMidi==65);
  openRoot(); rootTap(12,1); rootTap(14,1);
  assert(edits==2 && !s.rootMidi);
  openRoot(); rootTap(3,0);
  cInstrument=1;
  pollRoot();
  assert(soundSlot==-1 && !s.rootMidi && edits==2);
  cInstrument=0;
  auto& p=state.project;
  key_fixture::PCM sample;
  sample.fill(5);
  s=sample.s;
  s.rootMidi=65;
  projectModified=false;
  auto analyze=[] {
    openRoot();
    rootTap(3,0);
    for (int i=0;i<5000 && rootEditor.status==root::Editor::working;++i) {
      std::this_thread::sleep_for(std::chrono::milliseconds(1));
      pollRoot();
    }
    assert(rootKeyView && rootEditor.pick==-1 && !*rootText(14,1));
    assert(!strcmp(rootText(5,0),"F Major") && !strcmp(rootText(6,0),"D Minor"));
  };
  analyze();
  for (int width:{320,412,591,1080}) {
    Surface grid{width,width*19/10,Page::sound};
    assert(grid.columnsAt(7)==1 && grid.columnsAt(10)==1 && grid.columnsAt(11)==1);
    assert(grid.columnsAt(12)==2 && grid.columnsAt(14)==4);
    for (int r=1;r<15;++r) for (int c=0;c<grid.columnsAt(r);++c) {
      const auto box=grid.bounds(r,c);
      assert(grid.hit((box.left+box.right)/2,(box.top+box.bottom)/2)==100+8*r+c);
    }
  }
  rootTap(14,1);
  assert(soundSlot==0 && !projectModified);
  // A key and tempo share one analysis. Switching pages is non-destructive.
  assert(strstr(rootText(2,0),"BPM"));
  rootTap(2,0);
  assert(rootTempoView && !rootKeyView && strstr(rootText(11,0),"Sample Key"));
  rootTap(11,0);
  assert(rootKeyView && !rootTempoView && !projectModified);
  rootTap(12,1);
  assert(!rootKeyView && strstr(rootText(13,0),"Sample Key"));
  rootTap(13,0); rootTap(6,0);
  assert(rootKeyView && !strcmp(rootText(14,1),"Copy"));
  assert(!strcmp(rootText(8,0),"D E F G A A# C"));
  rootTap(11,0); rootTap(14,0);
  assert(!music::copiedKey.available(p) && !projectModified && !captures);
  analyze();
  rootTap(6,0); rootTap(14,1);
  assert(music::copiedKey.available(p) && music::copiedKey.key.root==2);
  assert(music::copiedKey.key.scale==EvolveKey::Minor && s.rootMidi==65);
  assert(edits==2 && !projectModified && p.grooveSettings.pitchKey==EvolveKey{});
  s.trimFirst=1; s.trimLast=s.frameCount;
  assert(!music::copiedKey.available(p));
  s=sample.s; s.rootMidi=65;
  for (int i=0;i<3;++i) {
    auto& e=p.phrases[i].evolve;
    e.select(0,true);
    e.pitchMode=i==1 ? 0:EvolveSettings::Turn;
    e.pitchCents=500;
    e.ownKey=i==2;
  }
  analyze();
  rootTap(5,0); rootTap(11,0);
  assert(!strcmp(rootText(9,0),"Linked phrases: 1") && !strcmp(rootText(14,1),"Apply"));
  assert(!projectModified && !captures);
  rootTap(14,1);
  assert(edits==3 && projectModified && s.rootMidi==65 && captures==1);
  assert(p.grooveSettings.pitchKey.scale==EvolveKey::Major && p.grooveSettings.pitchKey.root==5);
  analyze();
  rootTap(6,0); rootTap(11,0);
  s.data[123]^=1;
  rootTap(14,1);
  assert(edits==3 && captures==1 && errors==1 && soundSlot==-1);
  openRoot(); rootTap(3,0);
  ++revision;
  pollRoot();
  assert(soundSlot==-1 && !rootKeyView);
  s.frameCount=40;
  openRoot(); rootTap(3,0);
  assert(rootEditor.status==root::Editor::tooShort);
  rootTap(7,2); rootTap(14,1);
  assert(edits==4 && s.rootMidi==62);
  tempo_fixture::Signal beat(22050,12,2);
  beat.pulses(86.4,.08);
  s=beat.s; s.rootMidi=62;
  p.tickRate=32;
  projectModified=false;
  const auto originalKey=p.grooveSettings.pitchKey;
  auto findTempo=[] {
    openRoot(); rootTap(3,0);
    for (int i=0;i<5000 && rootEditor.status==root::Editor::working;++i) {
      std::this_thread::sleep_for(std::chrono::milliseconds(1));
      pollRoot();
    }
    if (rootKeyView) rootTap(2,0);
    else if (!rootTempoView) rootTap(13,0);
    assert(rootTempoView && !rootKeyView && !*rootText(14,1));
  };
  findTempo();
  assert(!strcmp(rootText(5,0),"86.4 BPM"));
  assert(!strcmp(rootText(9,0),"Project  80 BPM"));
  assert(rootEditor.selected(6,1));
  for (int width:{320,412,591,1080}) {
    Surface grid{width,width*19/10,Page::sound};
    assert(grid.columnsAt(6)==3 && grid.columnsAt(8)==5);
    assert(grid.columnsAt(12)==2 && grid.columnsAt(14)==4);
    for (int r=1;r<15;++r) for (int c=0;c<grid.columnsAt(r);++c) {
      const auto box=grid.bounds(r,c);
      assert(grid.hit((box.left+box.right)/2,(box.top+box.bottom)/2)==100+8*r+c);
    }
  }
  rootTap(6,0); rootTap(6,0);
  assert(rootEditor.selected(6,0) && !strcmp(rootText(5,0),"43.2 BPM"));
  rootTap(6,2);
  assert(rootEditor.selected(6,2) && !strcmp(rootText(5,0),"172.8 BPM"));
  rootTap(8,2);
  assert(rootEditor.selected(8,2) && !strcmp(rootText(5,0),"80 BPM"));
  assert(!strcmp(rootText(10,0),"Already at this BPM"));
  rootTap(6,1); rootTap(10,0);
  assert(!strcmp(rootText(14,1),"Apply") && strstr(rootText(13,0),"86.4 BPM"));
  rootTap(6,0);
  assert(!*rootText(14,1));
  rootTap(10,0); rootTap(14,0);
  assert(!rootTempoView && !projectModified && edits==4 && p.tickRate==32);
  findTempo();
  rootTap(10,0);
  appSettings.clockSource=ClockSource::external;
  assert(!strcmp(rootText(10,0),"External clock"));
  rootTap(14,1);
  assert(p.tickRate==32 && !projectModified);
  appSettings.clockSource=ClockSource::internal;
  rootTap(10,0); rootTap(14,1);
  assert(tempo::projectValue(p.tickRate)==864 && edits==5 && projectModified);
  assert(s.rootMidi==62 && p.grooveSettings.pitchKey==originalKey && s.speedPercent==100);
  assert(!rootTempoView && soundSlot==-1);
  findTempo();
  rootTap(8,2); rootTap(10,0);
  const int oldErrors=errors;
  s.data[1234]^=1;
  rootTap(14,1);
  assert(errors==oldErrors+1 && edits==5 && tempo::projectValue(p.tickRate)==864);
  // No automatic guess in silence. An exact trim can still be counted manually.
  std::fill(beat.pcm.begin(),beat.pcm.end(),0);
  s.trimFirst=44100; s.trimLast=176400;
  findTempo();
  assert(!strcmp(rootText(4,0),"No clear pulse") && !*rootText(10,0));
  rootTap(8,1);
  assert(!strcmp(rootText(5,0),"80 BPM"));
  rootTap(10,0); rootTap(14,1);
  assert(edits==6 && p.tickRate==32 && s.rootMidi==62);
  puts("Root Note, Musical Key and Sample BPM touch handlers passed (mock preview)");
}
