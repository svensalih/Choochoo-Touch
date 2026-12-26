// Exercise the Android instrument view with a small catalog and no audio device.
#include "../../chipnomad_lib/project_constants.h"
#include "touch_panel.h"
#include "touch_session.h"
#include "touch_instrument_return.h"
#include <cassert>
#include <cstdio>
#include <cstring>

enum class InstrumentType { none, Synth, Sample };
struct SelectionItem { const char* label; int value,childCount; };
struct Instrument { InstrumentType type; char name[16]; int volume;
  struct { struct { int pitch,frameCount,rootMidi; } sample; } chip;
};
static struct { struct { int tracksCount; char trackNames[8][16]; Instrument instruments[128]; struct { struct { int instrument; } rows[16]; } phrases[1]; } project; } state,*chipnomadState=&state;
static struct { const char* uiName; } definition{"Synth"};
static auto getInstrumentDefinition(InstrumentType) { return &definition; }
static struct { bool filterEnabled; int filterCharacter,filterCutoffHz; } filter;
static auto touchFilter() { return &filter; }
static int cInstrument,changes;
static void touchRefreshTypes() {}
static const SelectionItem* touchTypeItem(int group,int index) {
  static const SelectionItem root{"Sounds",-1,2};
  static const SelectionItem sounds[]={{nullptr,1,0},{"Sample",2,0}};
  if (group<0) return index==0 ? &root:nullptr;
  return group==0 && index>=0 && index<2 ? &sounds[index]:nullptr;
}
static bool touchSoundReferenced(int id) { return id==127; }
static int touchCurrentType() { return int(state.project.instruments[cInstrument].type); }
static void touchSelectType(int value) {
  ++changes;
  state.project.instruments[cInstrument].type=InstrumentType(value);
}
static struct Screen { void fullRedraw(){} } screenInstrument,screenSampleSettings,screenPhrase,
  *currentScreen=&screenInstrument,*detailed;
static void screenSetup(Screen* screen,int) { currentScreen=screen; }
static void screenApplyPending() {}
static void touchInvalidate() {}
static bool projectModified;
static void appPublishProjectEdit() {}
namespace touch {
static int pickerSlot=-1,category=-1,pendingType=-1,typeTop,instrumentTop;
static bool extraControls,audition,previewDirty;
static const char* caption(const char* x) { return x; }
static const char* number(const char*,int) { return "0"; }
static void silence() { audition=false; }
static void listen() { audition=true; }
static void switchLevel(Page,int) {}
static void transport(int) {}
void scroll(int) {}
void press(int) { assert(false && "No legacy command required for type selection"); }
bool selected(int) { return false; }
static InstrumentReturn instrumentReturn, sampleReturn, slotDestination;
static void openSound() {}
namespace root { static const char* name(int) { return "F"; } }
static bool musicOpened;
static void openSampleMusic() { musicOpened=true; }
static const char* sampleMusicLabel(bool) { return "96 BPM"; }
static bool rootOpened;
static void openRoot() { rootOpened=true; }
#include "touch_instruments.inc"
static int trackSound[8],track=0,*pSongTrack=&track;
static int stepTop,stepField,slotRow=-1,slotTop,slotPrevious,slotPhrase,selectedStep;
static Dock tools=Dock::closed;
static Page activePage=Page::phrase;
Page page() { return activePage; }
static void touchImportWav(const char* path,bool editor) {
  assert(!editor);
  state.project.instruments[cInstrument].chip.sample.frameCount=strcmp(path,"bad") ? 100:0;
}
static int pos,*pSongRow=&pos,*pChainRow=&pos;
static int phraseId=0,noteWrites=0;
static int touchPhraseIndex() { return phraseId; }
static void touchSelectStep(int row,int field) { assert(field==1 || field==0); selectedStep=row; }
static void touchEditStep(int action,int id) {
  assert(action==4 || action==5);
  noteWrites+=action==5;
  phraseId=0;
  state.project.phrases[0].rows[selectedStep].instrument=id;
}
static constexpr int AUDIO_DEVICE_NAME_LENGTH=127,AUDIO_INPUT_MAX_ARMED=8,MESSAGE_TIME_ERROR=1;
static struct {
  int audioInputArmed[8],audioInputDeviceCount,quickStop=0,quickThreshold=-30,autoNormalize=1;
  char audioInputDeviceNames[2][128];
} appSettings;
static struct {
  void enumerate() {}
  int deviceCount() {return 2;}
  void disarmAll() {}
  int deviceName(int i,char* out,int n) {
    if (i<0 || i>=2) return 1;
    snprintf(out,n,"%s",i ? "USB | recorder":"Mic | phone");
    return 0;
  }
} audioInputManager;
static int sourceTop,songTop,bank;
static Screen* sourceOwner;
static int settingsSave(){return 0;}
static constexpr int MESSAGE_TIME=2;
static void screenMessage(int,const char*){assert(false);}
#include "touch_step_instruments.inc"
static void rememberTrackCursor() {}
static void navigate(int tab) { assert(tab==3); currentScreen=&screenInstrument; instrumentTop=10; }
#include "touch_instrument_return.inc"
#include "touch_quick_wav.inc"
#include "touch_sources.inc"
static RecordState rec=RecordState::idle;
static int last=-1;
static char path[64];
static bool recording(){return rec==RecordState::recording;}
static int touchInputTrack(){return -1;}
static bool touchArmCable(){return true;}
static void touchCreateSampler(){
  auto& sound=state.project.instruments[cInstrument];
  sound={}; sound.type=InstrumentType::Sample;
  resetCompletedTake(rec,last,cInstrument,sound.chip.sample.frameCount!=0,path);
  last=cInstrument;
  screenSetup(&screenSampleSettings,cInstrument);
  activePage=Page::sampler;
}
static bool failStart=false;
static bool touchStartCable(bool){
  if (failStart) return false;
  if (rec!=RecordState::idle || *path) return false;
  rec=RecordState::recording;
  strcpy(path,"recording.wav");
  return true;
}
static bool cancelBeforeSignal=false;
static void touchFinishExternal(){
  assert(recording());
  if (cancelBeforeSignal) { rec=RecordState::idle; *path=0; return; }
  rec=RecordState::complete;
  state.project.instruments[cInstrument].chip.sample.frameCount=400;
}
static void fileImportDocument(const char*,const char*){}
static void trackerTap(Page,int,int){}
static int heldRow;
static void openSongRows(int r) { heldRow=r; }
static struct { int track,revision; } trackNameEdit;
static int revision=7;
static int editHistoryRevision() { return revision; }
static int nameRequest;
static void androidStorage(int action,const char* value) {
  assert(action==13 && value==state.project.trackNames[trackNameEdit.track]);
  ++nameRequest;
}
#include "touch_capture.inc"
}
int main() {
  using namespace touch;
  state.project.tracksCount=8;
  for (int t=0;t<8;++t) {
    bank=t/4*4;
    markSong(100+2*8+1+t%4);
    assert(trackNameEdit.track==t && trackNameEdit.revision==7 && nameRequest==t+1);
  }
  markSong(100+13*8);
  assert(heldRow==13 && nameRequest==8);
  bank=state.project.tracksCount=0;
  instrumentTop=121;
  assert(strstr(instrumentRow(9,0),"Load sound"));
  instrumentTap(9,0);
  assert(cInstrument==127 && pickerSlot==127 && !changes);
  typeTap(14);
  assert(pickerSlot<0 && !changes);
  instrumentTap(9,0);
  typeTap(3);
  assert(!strcmp(typeRow(3),"Synth"));
  typeTap(3);
  assert(changes==1 && pickerSlot<0 && touchCurrentType()==1);
  instrumentTap(9,0);
  assert(audition && pickerSlot<0);
  instrumentTap(2,0);
  typeTap(3);
  typeTap(4);
  assert(!audition && pendingType==1 && changes==1);
  typeTap(8);
  assert(pickerSlot<0 && touchCurrentType()==1);
  instrumentTap(2,0);
  typeTap(3);
  typeTap(4);
  typeTap(7);
  assert(changes==2 && currentScreen==&screenSampleSettings && touchCurrentType()==2);
  assert(state.project.instruments[126].type==InstrumentType::none);
  currentScreen=&screenInstrument;
  assert(!strcmp(instrumentRow(2,1),"Root Note"));
  instrumentTap(2,1);
  assert(rootOpened && !deleting);
  musicRow=true;
  assert(!strcmp(instrumentRow(2,2),"96 BPM"));
  instrumentTap(2,2);
  assert(musicOpened && !deleting);
  musicRow=false;
  state.project.instruments[127].chip.sample.rootMidi=65;
  assert(!strcmp(instrumentRow(2,1),"Root F4"));
  instrumentTap(2,2);
  assert(deleting && strstr(typeRow(4),"Used"));
  typeTap(8);
  assert(!deleting && touchCurrentType()==2);
  instrumentTap(2,2);
  typeTap(10);
  assert(!deleting && touchCurrentType()==0 && pickerSlot<0);
  currentScreen=&screenPhrase;
  auto& steps=state.project.phrases[0].rows;
  steps[15].instrument=10;
  state.project.instruments[12].type=InstrumentType::Synth;
  stepTop=7;
  openStepInstruments(12);
  assert(slotRow==-1);
  // Instrument cell in the ninth visible row must target step 16.
  openStepInstruments(11);
  assert(slotRow==15 && slotTop==10 && strstr(slotText(5,0),"Synth"));
  assert(strstr(slotText(1,1),"2x to use"));
  assert(!strcmp(slotText(2,0),"Load sound") && !strcmp(slotText(2,1),"Record"));
  Surface panel{360,800,Page::slots};
  assert(panel.hit(50,panel.y(2)+10)==116 && panel.hit(275,panel.y(2)+10)==117);
  assert(strstr(slotText(6,0),"Load sound"));
  slotTap(14,0);
  assert(slotRow==-1 && steps[15].instrument==10 && cInstrument==127);
  openStepInstruments(11);
  slotTap(5,0);
  assert(steps[15].instrument==12 && slotRow==-1 && cInstrument==12);
  assert(trackSound[0]==12);
  openStepInstruments(11);
  slotTap(6,0);
  slotTypeTap(14);
  assert(cInstrument==12 && steps[15].instrument==12 && slotRow==15);
  slotTap(6,0);
  slotTypeTap(3);
  slotTypeTap(3);
  assert(steps[15].instrument==13 && steps[14].instrument==0 && slotRow==-1);
  assert(currentScreen==&screenPhrase && state.project.instruments[13].type==InstrumentType::Synth);
  openStepInstruments(11);
  activePage=Page::slots;
  assert(!quickWav(Page::slots,12,"kick"));
  assert(!quickWav(Page::slots,14,"bad"));
  assert(steps[15].instrument==13 && cInstrument==13 && slotRow==15);
  assert(state.project.instruments[14].type==InstrumentType::none);
  assert(quickWav(Page::slots,14,"kick"));
  assert(currentScreen==&screenPhrase && steps[15].instrument==14 && steps[14].instrument==0);
  assert(trackSound[0]==14 && slotRow==-1);
  activePage=Page::instruments;
  assert(!quickWav(Page::slots,15,"stale"));
  assert(quickWav(Page::instruments,15,"snare"));
  assert(currentScreen==&screenInstrument && cInstrument==15 && steps[15].instrument==14);
  currentScreen=&screenPhrase;
  openInstrumentFromStep(15);
  assert(currentScreen==&screenInstrument && instrumentReturn.row==15);
  instrumentFromStepTap(5,12,1);
  assert(audition && cInstrument==12 && steps[15].instrument==14);
  instrumentFromStepTap(6,13,2);
  assert(currentScreen==&screenPhrase && !audition && instrumentReturn.row==-1);
  assert(steps[15].instrument==13 && steps[14].instrument==0 && stepTop==7 && trackSound[0]==13);
  returnToStep({12,0,0,0,0,7},15);
  assert(steps[12].instrument==15 && steps[15].instrument==13 && stepTop==7);
  returnToStep({12,1,0,0,0,8},14);
  assert(steps[12].instrument==15);
  openInstrumentFromStep(15);
  track=1;
  instrumentFromStepTap(5,12,2);
  assert(steps[15].instrument==13 && instrumentReturn.row==-1);
  assert(releaseMotion(0,124,125,false)==1);
  assert(releaseMotion(0,124,124,false)==0);
  assert(releaseMotion(0,124,124,true)==1);
  track=0;
  assert(!strcmp(sourceLabel(),"Line In"));
  openSources(); sourceTap(2);
  assert(!strcmp(sourceLabel(),"Mic"));
  assert(!strcmp(inputLink(),"Input  Mic >"));
  openSources(); sourceTap(13);
  assert(!*savedSource() && !strcmp(sourceLabel(),"Line In"));
  assert(strstr(sourceRow(11),"Manual"));
  sourceTap(11); assert(strstr(sourceRow(11),"Silence"));
  sourceTap(11); assert(strstr(sourceRow(11),"Release"));
  sourceTap(11); assert(appSettings.quickStop==0);
  for (int take=0;take<3;++take) {
    currentScreen=&screenPhrase;
    activePage=Page::phrase;
    openStepInstruments(11);
    activePage=Page::slots;
    openSources();
    assert(strstr(sourceRow(2),"Mic") && strstr(sourceRow(3),"USB"));
    sourceTap(take==1 ? 3:2);
    assert(!sourceOwner && slotRow==15 && strstr(sourceLabel(),take==1 ? "Line In":"Mic"));
    openSources();
    sourceTap(14);
    assert(slotRow==15 && !sourceOwner);
    startCable(16);
    assert(recording() && heldSlot==16);
    Surface before{360,800,Page::slots},after{360,800,Page::sampler};
    const int x=280,y=before.y(9)+8;
    int start=before.hit(x,y);
    int end=take==0 ? after.hit(x,y):take==1 ? -1:start;
    if (!take) assert(start!=end);
    if (releaseMotion(4,start,end,false)==4) releaseQuickTake();
    assert(recording());
    finishCable();
    assert(currentScreen==&screenPhrase && selectedStep==15 && steps[15].instrument==16);
    assert(steps[14].instrument==0 && heldSlot==-1);
    resetCompletedTake(rec,16,16,true,path);
    assert(rec==RecordState::complete && *path);
    currentScreen=&screenInstrument;
    instrumentTap(2,2);
    typeTap(10);
    assert(touchCurrentType()==0);
  }
  activePage=Page::instruments;
  startCable(16);
  finishCable();
  assert(currentScreen==&screenInstrument && cInstrument==16);
  currentScreen=&screenPhrase;
  activePage=Page::phrase;
  openStepInstruments(11);
  activePage=Page::slots;
  cancelBeforeSignal=true;
  startCable(17);
  releaseQuickTake();
  assert(recording());
  finishCable();
  assert(currentScreen==&screenPhrase && steps[15].instrument==16);
  assert(state.project.instruments[17].type==InstrumentType::none);
  cancelBeforeSignal=false;
  appSettings.quickStop=2;
  activePage=Page::phrase;
  openStepInstruments(11);
  activePage=Page::slots;
  startCable(17);
  releaseQuickTake();
  assert(!recording() && heldSlot==-1 && steps[15].instrument==17);
  assert(!noteWrites);
  activePage=Page::phrase;
  currentScreen=&screenPhrase;
  phraseId=-1;
  openStepInstruments(11,true);
  activePage=Page::slots;
  assert(quickWav(Page::slots,18,"good"));
  assert(noteWrites==1 && stepField==0 && steps[15].instrument==18);
  activePage=Page::phrase;
  phraseId=-1;
  openStepInstruments(11,true);
  activePage=Page::slots;
  assert(!quickWav(Page::slots,19,"bad"));
  assert(phraseId==-1 && noteWrites==1);
  slotTap(14,0);
  activePage=Page::phrase;
  openStepInstruments(11,true);
  activePage=Page::slots;
  startCable(19);
  finishCable();
  assert(noteWrites==2 && steps[15].instrument==19);
  activePage=Page::phrase;
  openStepInstruments(11,true);
  ++track;
  assignSlot();
  assert(noteWrites==2);
  track=0;
  activePage=Page::phrase;
  currentScreen=&screenPhrase;
  stepTop=7;
  openInstrumentFromStep(15);
  activePage=Page::instruments;
  importSlot(20);
  assert(importStillCurrent());
  track=1;
  assert(!importStillCurrent());
  track=0;
  ++revision;
  assert(!importStillCurrent());
  importSlot(20);
  assert(quickWav(Page::instruments,20,"extracted.wav"));
  assert(currentScreen==&screenPhrase && selectedStep==15 && stepTop==7);
  assert(steps[15].instrument==20 && instrumentReturn.row<0 && noteWrites==2);
  // A full visible page still offers import and recording on an unused slot.
  for (int i=21;i<30;++i) state.project.instruments[i].type=InstrumentType::Synth;
  activePage=Page::phrase;
  openStepInstruments(11);
  activePage=Page::slots;
  assert(slotTop==20 && freeStepSlot()==30);
  slotTap(2,0);
  assert(importTarget==30 && importStillCurrent());
  slotDestination.row=14;
  assert(!importStillCurrent());
  slotDestination.row=15;
  appSettings.quickStop=0;
  failStart=true;
  slotTap(2,1);
  assert(heldSlot<0 && currentScreen==&screenPhrase && cInstrument==20);
  assert(steps[15].instrument==20 && state.project.instruments[30].type==InstrumentType::none);
  failStart=false;
  activePage=Page::phrase;
  openStepInstruments(11);
  activePage=Page::slots;
  slotTap(2,1);
  assert(recording() && heldSlot==30);
  finishCable();
  assert(steps[15].instrument==30 && currentScreen==&screenPhrase && noteWrites==2);
  for (auto& sound:state.project.instruments) sound.type=InstrumentType::Synth;
  state.project.instruments[127].type=InstrumentType::none; // referenced
  assert(freeStepSlot()==-1);
  state.project.instruments[0].type=InstrumentType::none;
  assert(freeStepSlot()==0);
  puts("Repeat recording and direct input selection passed (mock devices)");
}
