// Exercise the Android instrument view with a small catalog and no audio device.
#include "../../chipnomad_lib/project_constants.h"
#include "touch_panel.h"
#include "touch_slot_map.h"
#include <cassert>
#include <cstdio>
#include <cstring>

enum class InstrumentType { none, Synth, Sample };
struct SelectionItem { const char* label; int value,childCount; };
struct Instrument { InstrumentType type; char name[16]; int volume;
  struct { struct { int pitch,frameCount; } sample; } chip;
};
static struct { struct { Instrument instruments[128]; struct { struct { int instrument; } rows[16]; } phrases[1]; } project; } state,*chipnomadState=&state;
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
static bool extraControls,audition;
static const char* caption(const char* x) { return x; }
static const char* number(const char*,int) { return "0"; }
static void silence() { audition=false; }
static void listen() { audition=true; }
static void switchLevel(Page,int) {}
static void transport(int) {}
void scroll(int) {}
void press(int) { assert(false && "No legacy command required for type selection"); }
bool selected(int) { return false; }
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
static int touchPhraseIndex() { return 0; }
static void touchSelectStep(int row,int field) { assert(field==1); selectedStep=row; }
static void touchEditStep(int action,int id) {
  assert(action==4);
  state.project.phrases[0].rows[selectedStep].instrument=id;
}
static SlotMap slots;
static void navigate(int) {}
static int previews;
static void previewStep() { ++previews; }
#include "touch_step_instruments.inc"
#include "touch_quick_wav.inc"
}
int main() {
  using namespace touch;
  instrumentTop=121;
  assert(strstr(instrumentRow(9,0),"-----"));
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
  instrumentTap(2,1);
  assert(deleting && strstr(typeRow(4),"Used"));
  typeTap(8);
  assert(!deleting && touchCurrentType()==2);
  instrumentTap(2,1);
  typeTap(10);
  assert(!deleting && touchCurrentType()==0 && pickerSlot<0);
  currentScreen=&screenPhrase;
  auto& steps=state.project.phrases[0].rows;
  steps[15].instrument=10;
  state.project.instruments[12].type=InstrumentType::Synth;
  stepTop=8;
  openStepInstruments(10);
  assert(slotRow==15 && slotTop==10 && strstr(slotText(5,0),"Synth"));
  slotTap(14,0);
  assert(slotRow==-1 && steps[15].instrument==10 && cInstrument==127);
  openStepInstruments(10);
  slotTap(5,0);
  assert(steps[15].instrument==12 && slotRow==-1 && cInstrument==12);
  assert(trackSound[0]==12);
  openStepInstruments(10);
  slotTap(6,0);
  slotTypeTap(14);
  assert(cInstrument==12 && steps[15].instrument==12 && slotRow==15);
  slotTap(6,0);
  slotTypeTap(3);
  slotTypeTap(3);
  assert(steps[15].instrument==13 && steps[14].instrument==0 && slotRow==-1);
  assert(currentScreen==&screenPhrase && state.project.instruments[13].type==InstrumentType::Synth);
  openStepInstruments(10);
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
  activePage=Page::phrase;
  currentScreen=&screenPhrase;
  state.project.instruments[127].type=InstrumentType::Synth;
  openQuickInstruments(10);
  assert(slots.quick && slots.at(0)==12 && slots.at(4)==127);
  assert(!*slotText(8,0));
  slotTap(7,0);
  assert(steps[15].instrument==127 && steps[14].instrument==0);
  assert(slotRow==-1 && trackSound[0]==127 && previews==1 && stepTop==8);
  openQuickInstruments(10);
  slotTap(14,0);
  assert(cInstrument==127 && steps[15].instrument==127 && previews==1);
  openStepInstruments(10);
  assert(!slots.quick && slots.at(0)==0);
  slotTap(14,0);
  for (auto& sound:state.project.instruments) sound.type=InstrumentType::none;
  openQuickInstruments(10);
  assert(!slots.quick);
  puts("Direct instrument selection passed (mock catalog)");
}
