// Run the actual Android handlers against a single in-memory instrument.
#include "touch_panel.h"
#include "touch_root.h"
#include <cassert>
#include <cstring>
#include <thread>

namespace touch {
static int cInstrument,screenInstrument,*currentScreen=&screenInstrument,soundSlot=-1;
static bool detailed,audition,projectModified;
static int edits,previews,frame=-1;
static struct { struct { Instrument instruments[2]; } project; } state,*chipnomadState=&state;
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
static constexpr int MESSAGE_TIME_ERROR=1;
static void screenMessage(int,const char*) { assert(false); }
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
  puts("Root Note touch handlers passed (mock preview)");
}
