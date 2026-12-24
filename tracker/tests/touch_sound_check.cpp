#include "project_instruments.h"
#include "touch_panel.h"
using touch::SoundGroup;
using touch::soundGroup;
using touch::ageTypeAt;
using touch::AgeDrag;
#include <algorithm>
#include <cassert>
#include <cstdio>
#include <cstring>

static struct { struct { Instrument instruments[2]; } project; } state,*chipnomadState=&state;
static int cInstrument=1,command,imported=-1;
static bool previewDirty,audition,projectModified,extraControls;
const InstrumentDefinition* getInstrumentDefinition(InstrumentType) {assert(false); return nullptr;}
static InstrumentVoicePostSettings* touchFilter() {return &state.project.instruments[1].chip.sample;}
static constexpr int FILTER_CUTOFF_MIN_HZ=20,FILTER_CUTOFF_MAX_HZ=20000;
static const char* caption(const char* x) {return x;}
static const char* number(const char* format,int value) {
  static char buf[64]; snprintf(buf,sizeof(buf),format,value); return buf;
}
static void appPublishProjectEdit() {}
static void touchInvalidate() {}
struct EditHistoryScope { explicit EditHistoryScope(const char*) {} };
static bool editHistoryCaptureAge(int slot) {return slot==1;}
static bool editHistoryCaptureModel(int slot) {return slot==1;}
static void silence() {audition=false;}
static void listen() {audition=true;}
static void importSlot(int slot) {imported=slot;}
static void chooseType() {assert(false);}
static void press(int id) {command=id;}
static struct Screen {void fullRedraw(){}} screen,*currentScreen=&screen,*detailed;
static bool playing;
static bool selected(int id) {return id==30 && playing;}
static void transport(int id) {playing=id==0;}
static int ageTrack=-1,ageChop,action=-1,choice=-1;
static struct { bool valid() const { return false; } } printing;
static void ageAction(int c) { action=c; }
static void ageSelect(int row) { choice=row; }
#include "touch_sound.inc"

int main() {
  auto& inst=state.project.instruments[1];
  inst.type=InstrumentType::Sample;
  auto& s=inst.chip.sample;
  s.end=255;
  s.frameCount=44100;
  inst.pan=128;
  openSound();
  for (int i=0;i<=127;i++) assert(volumeShown(volumeRaw(i))==i);
  inst.volume=255;
  assert(soundValue(3).value==127 && !*soundText(13,0));
  changeSound(3,100);
  assert(soundValue(3).value==100 && inst.volume==201);
  assert(strstr(soundText(4,0),"Center") && strstr(soundText(8,0),"100.00%"));
  soundTap(6,0);
  soundTap(13,0);
  assert(s.fineTune==-1 && s.pitch==0);
  changeSound(5,70);
  assert(s.pitch==48);
  changeSound(7,70);
  changeSound(8,12);
  assert(s.start==70 && s.end==71 && s.loopStart==70);
  for (int i=0;i<5;i++) { assert(s.loopMode==i); soundTap(9,0); }
  assert(s.loopMode==0);
  s.speedPercent=100;
  soundTap(10,1);
  assert(soundGroup==SoundGroup::stretch && soundRow==3);
  changeSound(3,150);
  soundTap(6,0);
  assert(s.speedPercent==150 && s.speedAlgorithm==1);
  soundTap(4,0);
  assert(soundRow==5 && s.stretchMode==3 && !soundValue(3).label);
  for (int code:{4,5,7,6,1,2,3}) {
    soundTap(5,0);
    assert(s.stretchMode==code);
  }
  soundTap(6,0);
  soundTap(4,0);
  assert(!s.stretchMode && s.speedAlgorithm==1 && s.speedPercent==150);
  soundTap(8,0);
  assert(s.speedPercent==100);
  s.slice=8;
  soundTap(4,0);
  assert(!s.stretchMode && s.slice==8);
  s.slice=0;
  soundTap(10,0);
  changeSound(3,255);
  assert(s.attack==255 && strstr(soundText(3,0),"5000.00 ms"));
  soundTap(11,0);
  soundTap(3,0);
  changeSound(7,3200);
  assert(s.filterEnabled && s.filterCutoffHz==3200 && s.start==70);
  s.filterCharacter=2;
  soundTap(8,0);
  assert(strstr(soundText(9,0),"Emphasis near 3200 Hz"));
  changeSound(8,167);
  assert(s.filterCutoffHz==3200 && s.filterResonance==167);
  soundTap(9,0);
  assert(!s.ambrResonance);
  soundTap(7,0);
  assert(strstr(soundText(9,0),"Legacy"));
  soundTap(9,0);
  assert(s.ambrResonance && strstr(soundText(9,0),"AMBR"));
  assert(s.filterCutoffHz==3200 && s.filterResonance==167);
  s.filterCharacter=3;
  assert(!*soundText(9,0));
  soundTap(9,0);
  assert(s.ambrResonance);
  s.filterCharacter=2;
  soundTap(9,0);
  assert(!s.ambrResonance);
  soundTap(11,0);
  soundTap(2,0);
  soundTap(6,0);
  assert(imported==-1);
  soundTap(2,0);
  soundTap(5,0);
  assert(imported==1);
  soundTap(14,1);
  assert(audition);
  soundTap(11,0);
  changeSound(7,800);
  assert(previewDirty && audition);
  soundTap(12,0);
  assert(command==18 && !audition && soundSlot==-1);
  openSound();
  assert(strstr(soundText(11,1),"Age"));
  soundTap(11,1);
  assert(soundGroup==SoundGroup::age && strstr(soundText(5,0),"Off"));
  s.ageMix=SampleAgeMix::original();
  assert(strstr(soundText(3,0),"Soft 100%"));
  assert(strstr(soundText(4,1),"Unstable Off"));
  changeSound(5,78);
  changeSound(6,2);
  assert(s.age.amount==78 && !s.age.bypass && s.age.recovery==2);
  assert(!strcmp(soundText(6,0),"Recovery 4 Bars to half"));
  changeSound(6,0); assert(!strcmp(soundText(6,0),"Recovery 1 Bar to half"));
  changeSound(6,8); assert(strstr(soundText(6,0),"256 Bars"));
  changeSound(6,9); assert(strstr(soundText(6,0),"Off"));
  touch::Surface modes{320,640,touch::Page::sound};
  assert(modes.columnsAt(2)==3);
  assert(!strcmp(soundText(2,1),"Hits") && !strcmp(soundText(2,2),"Time"));
  soundTap(2,2);
  assert(s.age.timed && !strcmp(soundValue(6).label,"Duration"));
  assert(strstr(soundText(7,0),"Off") && strstr(soundText(12,0),"Bypass"));
  changeSound(6,6); assert(strstr(soundText(6,0),"64 Bars"));
  changeSound(7,1); assert(!strcmp(soundText(7,0),"Recovery 1 Bar to 0%"));
  changeSound(7,9); assert(!strcmp(soundText(7,0),"Recovery 256 Bars to 0%"));
  soundTap(12,0); assert(s.age.bypass); soundTap(12,0);
  soundTap(2,1);
  assert(!s.age.timed && s.age.recovery==9 && !s.age.bypass);
  soundTap(2,2);
  assert(s.age.duration==6 && s.age.back==9);
  soundTap(2,1);
  for (int i=0;i<4;i++) {
    int r=3+i/2,c=i%2;
    touch::Surface grid{320,640,touch::Page::sound};
    assert(grid.columnsAt(r)==2);
    assert(grid.columnsAt(13)==3);
    for (int j=0;j<3;j++) {
      auto box=grid.bounds(13,j);
      assert(box.right-box.left>=106 && grid.hit((box.left+box.right)/2,box.top)==100+8*13+j);
      soundTap(13,j);
      assert(action==j);
    }
    assert(grid.bounds(14,3).right==320);
    auto b=grid.bounds(r,c);
    const int w=b.right-b.left,x=b.left+w/2;
    assert(grid.hit(x,(b.top+b.bottom)/2)==100+8*r+c);
    assert(ageDrag.level(x,x+2,b.left,w,true)==-1);
    changeAgeType(i,ageDrag.level(b.left,x,b.left,w,false));
    assert(s.ageMix.level[i]==50);
    assert(ageDrag.level(b.left,b.left,b.left,w,true)==0 && !ageDrag.active);
    soundTap(r,c);
    assert(s.ageMix.level[i]==-50 && strstr(soundText(r,c),"Off"));
    soundTap(r,c);
    assert(s.ageMix.level[i]==50 && strstr(soundText(r,c),"50%"));
    changeAgeType(i,ageDrag.level(x,b.right+20,b.left,w,true));
    assert(s.ageMix.level[i]==100);
  }
  for (int8_t level:s.ageMix.level) assert(level==100);
  soundTap(7,0);
  assert(s.age.bypass && s.age.amount==78);
  changeAgeType(1,63);
  assert(s.age.bypass && s.ageMix.level[1]==63);
  assert(!strcmp(soundText(13,0),"Freeze") && !strcmp(soundText(13,1),"Reset") && !strcmp(soundText(13,2),"Print"));
  inst.ageFreeze.layout=SampleAgeFreeze::identify(s);
  assert(!strcmp(soundText(13,0),"Unfreeze"));
  soundTap(8,0); assert(choice==0);
  soundTap(9,0); assert(choice==1);
  assert(s.age.amount==78);
  soundTap(14,1);
  assert(playing && strstr(soundText(14,1),"Stop"));
  soundTap(14,1);
  assert(!playing);
  changeSound(5,0);
  assert(!s.age.amount && !s.age.bypass);
  soundTap(11,1);
  assert(soundGroup==SoundGroup::basic);
  puts("Instrument sound controls and Age passed");
}
