#include "touch_note.h"
#include <future>
#include "touch_stems.h"
#include "touch_chop.h"
#include "touch_batch.h"
bool writeBatch(touch::Batch&,int);
#include "touch_chain.h"
#include "screens/help.h"
const char* touchFXName(uint8_t,FXId);
void touchFXLimits(uint8_t,FXId,int&,int&);
int touchFXList(uint8_t,int,int*,int);
uint8_t touchFXInstrument(int);
bool touchWriteFX(int,int,int,FXCell);
#include "synth/sample_voice.h"
#include "touch_instrument_return.h"
#include <chrono>
// The same page and row definitions drive rendering and hit testing.
#include "touch_song.h"
int touchPhraseIndex();
int touchPhraseRow();
void touchSelectStep(int,int);
void touchSelectSong(int,int);
void touchMixEdit(int,int,CellEditAction);
const char* touchInputName();
bool touchTrackArmed();
int touchInputTrack();
void touchSetInputTrack(int);
const char* touchInputMeter();

#include "meter_display.h"
#include "synth/multimode_filter.h"
void touchEditStep(int,int);
void touchImportWav(const char*,bool);
void touchInvalidate();
void touchRegionChanged();
void touchChopRedraw(int);
uint32_t touchWaveFrame(int,int);
void touchWaveZoom(int);
bool touchProcessWave(int);
bool takeImportedWav(char*,int);
InstrumentVoicePostSettings* touchFilter();

#include "screens/screen_groovebox.h"
bool touchAssignSong(int,int,int);
bool touchArmCable();
bool touchStartCable(bool quick=false);
void touchFinishExternal();
#include "screens/selection_popup.h"
void touchRefreshTypes();
const SelectionItem* touchTypeItem(int,int);
int touchCurrentType();
void touchSelectType(int);
bool touchSoundReferenced(int);
namespace touch {
static const AppScreen* sourceOwner;
static int sourceTop;
static InstrumentReturn instrumentReturn, sampleReturn;
static int slotRow=-1,slotTop,slotPrevious,slotPhrase;
static const char* slotText(int,int);
static int pickerSlot=-1,category=-1,pendingType=-1,typeTop;
static const char* typeRow(int);
static const char* instrumentRow(int,int);

static int savedPhrase=-1,savedStep,savedTop,savedField;
static int trackSound[PROJECT_MAX_TRACKS];
static ChainCopy chainCopy;
static PhraseCopy phraseCopy;
void resetSounds() { sourceOwner=nullptr; chainCopy.ready=phraseCopy.ready=false; sampleReturn.row=instrumentReturn.row=-1; savedPhrase=-1; std::fill_n(trackSound,PROJECT_MAX_TRACKS,-1); }
static const char* trackLabel(int t);
static int songTop, bank, stepTop, instrumentTop, inputTop, mixBank, stepField;
static Dock tools=Dock::closed;
Dock dock() { return tools; }
static bool chainView;
static int chainTop;
static int chainField;
static int draft;
static Page editorPage;
static int editRow,editTrack,editRef;
static const char* trackerCell(Page,int,int);
static bool trackerFocus(Page,int,int);
static void trackerTap(Page,int,int);
void resetTracker() {
  instrumentReturn.row=-1;
  slotRow=-1;
  pickerSlot=-1;
  chainView=false;
  tools=Dock::closed;
  chainTop=chainField=0;
}


static bool loop = true;
static bool tempo;
static bool audition;
static bool previewDirty;
static std::chrono::steady_clock::time_point previewEnd;
static bool timedPreview;
static void silence() {
  if (audition) audioManager.stopSamplePreview();
  timedPreview=false;
  audition=false;
  previewDirty=false;
}
static void listen() {
  silence();
  auto& p=chipnomadState->project;
  if (audioManager.preparePreviewInstrument(&p,cInstrument,nullptr)) {
    screenMessage(MESSAGE_TIME,"Select a sound first");
    return;
  }
  audition=true;
  auto& inst=p.instruments[cInstrument];
  int note=inst.type==InstrumentType::Sample && !sampleActsAsSliced(&inst.chip.sample)
    ? sampleRoot(p.pitchTable):36;
  audioManager.previewMidiNote(note,100);
}

static void enterNote(int action,int value) {
  if (action==9) {
    if (touchPhraseIndex()<0) return;
    auto& p=chipnomadState->project;
    auto test=p.phrases[touchPhraseIndex()].rows[touchPhraseRow()];
    if (!writeChop(test,value,cInstrument,p.pitchTable.length)) {
      screenMessage(MESSAGE_TIME_ERROR,"Slice needs one free FX column");
      return;
    }
  }
  touchEditStep(action,value);
  appPublishProjectEdit();
  int phrase=touchPhraseIndex();
  if (phrase<0) return;
  auto& p=chipnomadState->project;
  auto& step=p.phrases[phrase].rows[touchPhraseRow()];
  if (step.instrument>=PROJECT_MAX_INSTRUMENTS || step.note>=p.pitchTable.length) return;
  trackSound[*pSongTrack]=cInstrument=step.instrument;
  if (selected(30) && action!=9) return;
  silence();
  if (!step.volume || audioManager.preparePreviewInstrument(&p,cInstrument,nullptr)) return;
  audition=timedPreview=true;
  previewEffectRow(&step,{FX_ID_EMPTY,0},true);
  previewEnd=std::chrono::steady_clock::now()+std::chrono::milliseconds(500);
}

#include "touch_sources.inc"
static const char* number(const char*,int);
static const char* caption(const char*);
void chooseType();
#include "touch_sound.inc"
static void transport(int);
static void hearFX(int phrase,int row,uint8_t instrument,FXCell value,bool start,bool finish) {
  if (selected(30)) {
    if (audition) silence();
    chipnomadQueueLiveFX(chipnomadState,*pSongTrack,*pSongRow,*pChainRow,row,value);
    return;
  }
  auto& project=chipnomadState->project;
  auto& step=project.phrases[phrase].rows[row];
  if (step.note>=project.pitchTable.length || instrument>=PROJECT_MAX_INSTRUMENTS || !step.volume) return;
  if (!timedPreview) {
    silence();
    if (audioManager.preparePreviewInstrument(&project,instrument,nullptr)) return;
    audition=timedPreview=true;
    start=true;
  }
  previewEffectRow(&step,value,start || (finish && !chipnomadLiveFX(value.command)));
  previewEnd=std::chrono::steady_clock::now()+std::chrono::seconds(3);
}
#include "touch_fx.inc"
static bool recording();
#include "touch_stems.inc"
#include "touch_chop.inc"
#include "touch_batch.inc"

Page page() {
  if (batchOpen) {
    if (currentScreen==&screenPhrase && batchPhrase==touchPhraseIndex()) return Page::batch;
    batchOpen=false;
    appPublishProjectEdit();
  }
  if (currentScreen!=&screenSampleSettings || !chop.active()) chop.mode=ChopEditor::closed;
  chopHome=chop.mode==ChopEditor::home;
  if (fxEditor.phrase>=0) {
    if (currentScreen==&screenPhrase && touchPhraseIndex()==fxEditor.phrase)
      return fxEditor.help ? Page::fxPick : fxEditor.numeric ? Page::fxValue :
        fxEditor.group>=0 ? Page::fxList : Page::fxPick;
    fxEditor.close();
  }
  if (soundSlot<0 || currentScreen!=&screenInstrument || soundSlot!=cInstrument ||
      chipnomadState->project.instruments[cInstrument].type==InstrumentType::none) soundSlot=-1;
  if (sourceOwner && currentScreen==sourceOwner) return Page::sources;
  sourceOwner=nullptr;
  if (currentScreen!=&screenInstrument || detailed==currentScreen) instrumentReturn.row=-1;
  if (!appHasProject() || !currentScreen || charEditIsOpen()) return Page::detail;
  if (detailed && detailed != currentScreen) detailed = nullptr;
  if (detailed) return Page::detail;
  if (slotRow>=0) {
    if (currentScreen==&screenPhrase && touchPhraseIndex()==slotPhrase)
      return pickerSlot>=0 ? Page::types:Page::slots;
    slotRow=pickerSlot=-1;
  }
  if (currentScreen == &screenSong) {
    if (bank>=chipnomadState->project.tracksCount) bank=0;
    if (chainView && chipnomadState->project.song[*pSongRow][*pSongTrack]<PROJECT_MAX_CHAINS)
      return Page::chain;
    chainView=false;
    return Page::song;
  }
  if (currentScreen == &screenPhrase && touchPhraseIndex() >= 0) return Page::phrase;
  if (soundSlot>=0) return Page::sound;
  if (currentScreen == &screenInstrument)
    return pickerSlot==cInstrument ? Page::types:Page::instruments;
  pickerSlot=-1;
  if (currentScreen == &screenSampleSettings) return Page::sampler;
  if (currentScreen == &screenMixer && screenMixerGetPage()==0) return Page::mixer;
  if (currentScreen == &screenAudioInput) return Page::inputs;
  return Page::detail;
}

static const char* number(const char* fmt,int n) {
  static char buf[40];
  snprintf(buf,sizeof(buf),fmt,n);
  return buf;
}

static const char* caption(const char* value) {
  static char buf[40];
  snprintf(buf,sizeof(buf),"%.38s",value ? value : "");
  for (auto& ch : buf) if (ch && (ch < 32 || ch > 126)) ch='?';
  return buf;
}

static void openSong(int row,int track) {
  auto& p = chipnomadState->project;
  if (track >= p.tracksCount || row >= PROJECT_MAX_LENGTH) return;
  int ref=p.song[row][track];
  if (ref<PROJECT_MAX_CHAINS) {
    int bar=*pChainRow;
    if (barValue(p,ref,bar)>=PROJECT_MAX_PHRASES ||
        (canonicalSimplifiedActive && p.viewMode==ViewMode::classic && bar>=grooveboxTrackLength(&p,row,track))) {
      chainView=true;
      chainTop=bar>=8 ? 8:0;
      screenSetup(&screenSong,0);
      screenMessage(MESSAGE_TIME,"Select a phrase in Chain");
      return;
    }
    stepField=stepTop=0;
    screenSetup(&screenPhrase,-1);
    screenApplyPending();
    if (currentScreen==&screenPhrase) touchSelectStep(0,0);
    return;
  }
  auto result = openCell(&p,row,track);
  touchSelectSong(row,track);
  if (result.bar < 0) {
    screenMessage(MESSAGE_TIME_ERROR,"No free slot or empty chain");
    return;
  }
  if (result.created) {
    projectModified=1;
    appPublishProjectEdit();
  }
  *pChainRow=result.bar;
  stepField=stepTop=0;
  screenSetup(&screenPhrase,-1);
  screenApplyPending();
  if (currentScreen == &screenPhrase) touchSelectStep(0,0);
}

static void rememberSampleStep() {
  savedPhrase=touchPhraseIndex();
  savedStep=touchPhraseRow();
  savedTop=stepTop;
  savedField=stepField;
  sampleReturn={savedStep,savedPhrase,*pSongTrack,*pSongRow,*pChainRow,stepTop};
  // A tapped note can belong to a different sample than the last edited one.
  auto& p=chipnomadState->project;
  int sound=p.phrases[savedPhrase].rows[savedStep].instrument;
  if (sound<PROJECT_MAX_INSTRUMENTS && p.instruments[sound].type==InstrumentType::Sample)
    cInstrument=sound;
}
static bool recording() { return currentScreen==&screenSampleSettings && touchTakeActive(); }
static void leaveSample() {
  if (currentScreen==&screenSampleSettings) {
    command(keyOpt);
    screenApplyPending();
  }
}

void scroll(int delta) {
  if (tracker(page()) && tools!=Dock::closed) return;
  switch (page()) {
    case Page::fxList: case Page::fxPick: if (fxEditor.help) break; fxEditor.top=std::clamp(fxEditor.top+delta,0,std::max(0,fxEditor.count-10)); break;
    case Page::sources: sourceTop=std::clamp(sourceTop+delta,0,std::max(0,audioInputManager.deviceCount()-8)); break;
    case Page::chain: chainTop=std::clamp(chainTop+delta,0,8); break;
    case Page::song: songTop=std::clamp(songTop+delta,0,PROJECT_MAX_LENGTH-8); break;
    case Page::phrase: stepTop=std::clamp(stepTop+delta,0,8); break;
    case Page::slots: slotTop=std::clamp(slotTop+delta,0,PROJECT_MAX_INSTRUMENTS-10); break;
    case Page::types:
      if (pendingType<0 && (delta<0 || touchTypeItem(category,typeTop+10)))
        typeTop=std::max(0,typeTop+delta);
      break;
    case Page::instruments: instrumentTop=std::clamp(instrumentTop+delta,0,PROJECT_MAX_INSTRUMENTS-7); break;
    case Page::inputs: inputTop=std::clamp(inputTop+delta,0,std::max(0,audioInputManager.deviceCount()-8)); break;
    default: break;
  }
}

static const char* inputListRow(int row) {
  if (sourceOwner!=&screenSampleSettings) return sourceRow(row);
  if (!row) return resampleSources ? "< Mic / Line In":"Resample from track >";
  if (!resampleSources) return row==1 ? "Advanced inputs":sourceRow(row);
  if (row==14) return "Cancel";
  if (row==1) return "Choose track to record";
  if (row>=2 && row<10) return trackLabel(row-2);
  return "";
}

static void inputListTap(int row) {
  if (sourceOwner!=&screenSampleSettings) { sourceTap(row); return; }
  if (!row) { resampleSources=!resampleSources; return; }
  if (resampleSources) {
    if (row==14) sourceOwner=nullptr;
    else if (row>=2 && row<10 && row-2<chipnomadState->project.tracksCount) {
      touchSetInputTrack(row-2);
      sourceOwner=nullptr;
    }
    return;
  }
  if (row==1) {
    sourceOwner=nullptr;
    leaveSample();
    inputTop=0;
    screenSetup(&screenAudioInput,0);
    return;
  }
  sourceTap(row);
  if (row>=2 && row<=9 && !sourceOwner) touchSetInputTrack(-1);
}

static const char* captureStatus() {
  using Clock=std::chrono::steady_clock;
  static Clock::time_point start{};
  if (!recording() || inputWaitingForSignal() || touchTrackArmed()) {
    start={};
    if (!recording()) return nullptr;
    if (touchTrackArmed()) return "Ready   Press Play to record";
    return number("Waiting for sound   %d dBFS",appSettings.quickThreshold);
  }
  const auto now=Clock::now();
  if (start==Clock::time_point{}) start=now;
  int seconds=std::chrono::duration_cast<std::chrono::seconds>(now-start).count();
  static char text[48];
  snprintf(text,sizeof(text),"REC   %02d:%02d   %.18s",seconds/60,seconds%60,touchInputName());
  return text;
}

const char* cell(int r,int c) {
  auto& p=chipnomadState->project;
  const Page v=page();
  if (v==Page::batch) return batchText(r,c);
  if (v==Page::fxList || v==Page::fxPick || v==Page::fxValue) return fxEditor.text(r,c);
  if (!r && hasTabs(v)) return tabNames[c];
  if (v==Page::sound) return soundText(r,c);
  if (v==Page::sources) return inputListRow(r);
  if (v==Page::slots && r==13) return sourceLabel();
  if (v==Page::instruments && r==1 && c==1)
    return instrumentReturn.row>=0 ? number("Input  2x step %02d",instrumentReturn.row+1):sourceLabel();
  if (v==Page::slots) return slotText(r,c);
  if (v==Page::types) return typeRow(r);
  if (v==Page::instruments) return instrumentRow(r,c);
  if (tracker(v)) return trackerCell(v,r,c);
  const int i=r-3;
  if (r==1) {
    static const char* transport[]={"Play","Stop","Rec","Loop","BPM"};
    c=transportKey(v,c);
    if (c==1 && recording()) return "Stop all";
    if (c==4) return number("%d BPM",(int)(p.tickRate*2.5f+.5f));
    return transport[c];
  }
  if (v==Page::sampler && chop.active() && r==14) {
    static const char* zoom[]={"<","Zoom -","Zoom +",">"};
    return zoom[c];
  }
  if (r==14 && tempo) {
    static const char* bpm[]={"-5 BPM","-1 BPM","+1 BPM","+5 BPM"};
    return bpm[c];
  }
  if (r==14) {
    if (v==Page::sampler && recording()) return "";
    if (v==Page::sampler && c==1) return p.instruments[cInstrument].chip.sample.frameCount ? "WAV":"";
    static const char* footer[]={"< Song","Inputs","Settings","More"};
    return footer[c];
  }
  if (v==Page::mixer) {
    if (r==13) return c==0 ? "Tr 1-4":c==1 && p.tracksCount>4 ? "Tr 5-8":"";
    int t=mixBank+c;
    if (t>=p.tracksCount) return "";
    if (r==2) return trackLabel(t);
    if (r==3) return number("%d%%",p.trackVolume[t]);
    if (r<10) return "";
    if (r==10) return p.trackPan[t]==128 ? "Pan C":number("Pan %+d",p.trackPan[t]-128);
    if (r==11) return audioManager.trackStates[t]==TRACK_MUTED ? "[Mute]":"Mute";
    return audioManager.trackStates[t]==TRACK_SOLO ? "[Solo]":"Solo";
  }
  if (v==Page::inputs) {
    if (r==2) return "Choose an input";
    if (r<=10) {
      int index=inputTop+i;
      if (index>=audioInputManager.deviceCount()) return "";
      if (c) return audioInputManager.armedDeviceIndex(0)==index ? "[On]" : "Select";
      char name[128]={};
      audioInputManager.deviceName(index,name,sizeof(name));
      return caption(name);
    }
    if (r==11) return c==0 ? "Refresh" : c==1 ? "Sample" : "";
    return "";
  }
  if (r==2) {
    if (const char* status=captureStatus()) return status;
    auto& inst=p.instruments[cInstrument];
    if (v==Page::sampler && chop.active() && inst.chip.sample.slice) {
      static char info[40];
      snprintf(info,sizeof(info),"Chop %d / %d   Instr %d",chop.selected+1,
               sampleDecodeSliceCount(inst.chip.sample.slice),cInstrument);
      return info;
    }
    return inst.chip.sample.frameCount && inst.name[0] ? caption(inst.name):number("Sample  /  Instr %d",cInstrument);
  }
  if (v==Page::sampler && chop.active() && r>=3)
    return chop.text(p.instruments[cInstrument].chip.sample,r,c);
  if (r==3) {
    if (recording()) return touchInputMeter();
    if (touchInputTrack()>=0) return number("Input   Resample T%d",touchInputTrack()+1);
    return !strcmp(touchInputName(),"-") ? sourceLabel():caption(touchInputName());
  }
  if (recording()) return r==10 && !c ? (inputWaitingForSignal() || touchTrackArmed() ? "Cancel":"Stop rec"):"";
  bool loaded=p.instruments[cInstrument].chip.sample.frameCount!=0;
  if (r==10) return c ? (loaded?"Hear region":"") : loaded ? "New recording":"Record";
  if (r==11) {
    if (!c) return "Import audio/video";
    if (!loaded) return "";
    if (sampleReturn.row<0) return "Go to Phrase";
    static char label[32];
    snprintf(label,sizeof(label),"Use T%d step %02d",sampleReturn.track+1,sampleReturn.row+1);
    return label;
  }
  if (r==12) return c ? (p.instruments[cInstrument].chip.sample.frameCount ? "Trim / Chop":"Load WAV"):"New slot";
  return "";
}

bool focus(int r,int c) {
  auto v=page();
  if (v==Page::fxList || v==Page::fxPick || v==Page::fxValue) return r==14 && !c && selected(30);
  if (!r && hasTabs(v)) return tabPages[c]==v || (v==Page::sound && c==4);
  if (v==Page::sound) return r==soundRow && soundValue(r).label;
  if (v==Page::slots) return r>=3 && r<13 && slotTop+r-3==
    chipnomadState->project.phrases[slotPhrase].rows[slotRow].instrument;
  if (v==Page::types) {
    auto item=category>=0 && pendingType<0 && r>=3 && r<=12 ? touchTypeItem(category,typeTop+r-3):nullptr;
    return item && item->value==touchCurrentType();
  }
  if (v==Page::instruments) return r>=3 && r<=9 && instrumentTop+r-3==cInstrument;
  if (tracker(v)) return trackerFocus(v,r,c);

  if (r==1) {
    c=transportKey(v,c);
    return (c==0 && selected(30)) || (c==3 && loop) || (c==4 && tempo);
  }
  int i=r-3;
  if (v==Page::mixer) return r==13 && c==mixBank/4;
  if (i<0 || i>=8) return false;
  if (v==Page::inputs) return inputTop+i==audioInputManager.armedDeviceIndex(0);

  return v==Page::sampler && r==10 && !c && recording();
}

static void sampler(bool fresh) {
  auto& p=chipnomadState->project;
  int empty=-1;
  for (int j=0;j<PROJECT_MAX_INSTRUMENTS;j++) {
    int index=(cInstrument+j)%PROJECT_MAX_INSTRUMENTS;
    auto type=p.instruments[index].type;
    if (!fresh && type==InstrumentType::Sample) {
      screenSetup(&screenSampleSettings,index);
      return;
    }
    if (type==InstrumentType::none && empty<0) empty=index;
  }
  if (empty<0) { screenMessage(MESSAGE_TIME_ERROR,"No empty instrument"); return; }
  cInstrument=empty;
  touchCreateSampler();
}

#include "touch_capture.inc"
#include "touch_quick_wav.inc"

static int storageSlot=-1;
void pollImport() {
  if (stems.valid() && stems.wait_for(std::chrono::seconds(0))==std::future_status::ready)
    screenMessage(MESSAGE_TIME,stems.get()?"Saved in samples/Stems":"Stem export failed");
  // Coalesce slider motion and retry if the audio snapshot queue was busy.
  if (previewDirty && audition && refreshInstrumentPreview(&chipnomadState->project.instruments[cInstrument]))
    previewDirty=false;
  int action;
  std::string value;
  if (takeStorageChoice(action,value) && !recording()) {
    if (action<5 || (page()==Page::sampler && storageSlot==cInstrument)) {
      if (!storageAction(action,value)) screenMessage(MESSAGE_TIME_ERROR,"File operation failed");
      touchInvalidate();
    }
    storageSlot=-1;
  }
  if (heldSlot>=0 && inputSilenceReached()) finishCable();
  if (timedPreview && std::chrono::steady_clock::now()>=previewEnd) silence();
  char name[128],root[PATH_LENGTH],path[PATH_LENGTH];
  if (!takeImportedWav(name,sizeof(name))) return;
  int requested=importTarget;
  importTarget=-1;
  if (recording() || (requested<0 && page()!=Page::sampler) || fileGetDefaultDirectory(root,sizeof(root)) ||
      snprintf(path,sizeof(path),"%s/samples/%s",root,name)>=int(sizeof(path))) {
    screenMessage(MESSAGE_TIME,"Imported to samples");
    return;
  }
  if (requested>=0 && importOrigin==Page::sound) {
    if (page()!=Page::sound || requested!=cInstrument ||
        chipnomadState->project.instruments[cInstrument].type!=InstrumentType::Sample) return;
    EditHistoryScope edit("Replace WAV");
    if (!editHistoryCaptureInstrument(cInstrument)) return;
    silence();
    touchImportWav(path,false);
    screenApplyPending();
    touchInvalidate();
    return;
  }
  if (requested>=0) {
    if (!quickWav(importOrigin,requested,path))
      screenMessage(MESSAGE_TIME_ERROR,"Could not assign WAV");
    touchInvalidate();
    return;
  }
  silence();
  auto& inst=chipnomadState->project.instruments[cInstrument];
  if (inst.type!=InstrumentType::Sample) return;
  if (inst.chip.sample.frameCount) {
    int previous=cInstrument;
    leaveSample();
    sampler(true);
    screenApplyPending();
    if (cInstrument==previous || page()!=Page::sampler) return;
  }
  touchImportWav(path,true);
  touchInvalidate();
}

static void navigate(int tab) {
  if (recording()) return;
  if (tab==2 && page()==Page::phrase) rememberSampleStep();
  else if (tab!=2 || currentScreen!=&screenSampleSettings) sampleReturn.row=-1;
  silence();
  mixBank=0;
  resetTracker();
  if (page()==tabPages[tab ? tab+1:0]) return;
  leaveSample();
  switch (tab) {
    case 0: screenSetup(&screenSong,0); break;
    case 1: openSong(*pSongRow,*pSongTrack); break;
    case 2: sampler(false); break;
    case 3: instrumentTop=std::min(int(cInstrument)/7*7,PROJECT_MAX_INSTRUMENTS-7); screenSetup(&screenInstrument,cInstrument); break;
    case 4: screenSetup(&screenMixer,0); break;
  }
}

static void transport(int c) {
  if (heldSlot>=0) {
    if (c==1 || c==2) finishCable();
    if (c==1) chipnomadQueuePlaybackStop(chipnomadState);
    return;
  }
  if (c==1) { silence(); press(31); return; }
  if (c==2) {
    silence();
    if (recording()) { press(16); return; }
    if (page()!=Page::sampler) { navigate(2); return; }
    if (!chipnomadState->project.instruments[cInstrument].chip.sample.frameCount && !strcmp(touchTakeLabel(),"Rec")) {
      if (touchInputTrack()<0 && !strcmp(touchInputName(),"-")) {
        if (touchArmCable()) touchStartCable();
      } else press(16);
    }
    else screenMessage(MESSAGE_TIME,"Use New slot for another take");
    return;
  }
  if (c==0) {
    silence();
    if (selected(30)) return;
    if (!queueLinkAlignedStart(*pSongRow,0,loop))
      chipnomadQueuePlaybackStartSong(chipnomadState,*pSongRow,0,loop);
    return;
  }
  if (recording()) return;
  if (c==3) loop=!loop;
  if (c==4) tempo=!tempo;
}

static void phraseHistory(bool redo) {
  if (!(redo ? editHistoryRedo() : editHistoryUndo())) return;
  appPublishProjectEdit();
  auto& p=chipnomadState->project;
  if (p.song[*pSongRow][*pSongTrack]==EMPTY_VALUE_16)
    screenSetup(&screenSong,0);
  else
    screenSetup(&screenPhrase,-2);
}

#include "touch_tracker.inc"
#include "touch_instruments.inc"
#include "touch_step_instruments.inc"
#include "touch_instrument_return.inc"

void activate(int r,int c) {
  auto v=page();
  if (v==Page::detail || r<0 || r>=Surface::count || c<0 ||
      c>=Surface{1,1,v,tools}.columnsAt(r)) return;
  if (!*cell(r,c)) {
    if (v==Page::fxValue) fxEditor.close();
    return;
  }
  auto& p=chipnomadState->project;
  if (v==Page::batch) { batchTap(r,c); touchInvalidate(); return; }
  if (v==Page::fxList || v==Page::fxPick || v==Page::fxValue) { fxEditor.tap(r,c); return; }
  if (v==Page::sampler && chop.active() && r==14) {
    touchWaveZoom(c); touchInvalidate(); return;
  }
  if (v==Page::sampler && chop.active() && r>=3 && r<=13) {
    if (r==3 && chop.mode==ChopEditor::home) {
      if (c) splitStems(p.instruments[cInstrument].chip.sample);
      else { chop.mode=ChopEditor::process; touchInvalidate(); }
      return;
    }
    chop.tap(p.instruments[cInstrument].chip.sample,r,c);
    touchInvalidate();
    return;
  }
  if (v==Page::sampler && !recording() && (r==2 || (r==14 && c==1 && !tempo)) &&
      p.instruments[cInstrument].chip.sample.frameCount) {
    storageSlot=cInstrument;
    androidStorage(4,p.instruments[cInstrument].name);
    return;
  }
  if (!r && hasTabs(v)) {
    if (v==Page::sound) {
      soundSlot=-1;
      if (c==4) { silence(); return; }
    }
    const auto fromInstrument=instrumentReturn;
    if (instrumentReturn.row>=0) {
      savedStep=instrumentReturn.row;
      savedPhrase=instrumentReturn.phrase;
      savedField=1;
      savedTop=instrumentReturn.top;
      instrumentReturn.row=-1;
    }
    if (recording() || tabPages[c]==v) return;
    if (v==Page::phrase) {
      savedPhrase=touchPhraseIndex();
      savedStep=touchPhraseRow();
      savedTop=stepTop;
      savedField=stepField;
    }
    tempo=false;
    if (c>=3) {
      navigate(c-1);
      if (c==3 && fromInstrument.row>=0) sampleReturn=fromInstrument;
    }
    else {
      sampleReturn.row=-1;
      silence();
      leaveSample();
      switchLevel(v,c);
      if (c==2 && currentScreen==&screenPhrase && savedPhrase>=0 && touchPhraseIndex()==savedPhrase) {
        stepTop=savedTop;
        stepField=savedField;
        touchSelectStep(savedStep,savedField);
      }
    }
    return;
  }
  if (v==Page::sound) { soundTap(r,c); return; }
  if (v==Page::sources) { inputListTap(r); return; }
  if ((v==Page::slots && r==13) || (v==Page::instruments && r==1 && c==1) ||
      (v==Page::sampler && r==3 && !recording())) {
    openSources();
    return;
  }
  if (v==Page::slots) { slotTap(r,c); return; }
  if (v==Page::types) {
    if (slotRow>=0) slotTypeTap(r);
    else typeTap(r);
    return;
  }
  if (v==Page::instruments) { instrumentTap(r,c); return; }
  if (tracker(v)) { trackerTap(v,r,c); return; }
  int i=r-3;
  if (r==1) { transport(transportKey(v,c)); return; }
  if (recording() && (r!=10 || c)) return;
  silence();

  if (r==14 && tempo) {
    static const int changes[]={-5,-1,1,5};
    if (appSettings.clockSource!=ClockSource::internal) { screenMessage(MESSAGE_TIME,"External clock"); return; }
    int bpm=std::clamp(int(p.tickRate*2.5f+.5f)+changes[c],3,500);
    p.tickRate=bpm*.4f;
    projectModified=1;
    appPublishProjectEdit();
    return;
  }
  if (r==14) {
    if (c==3) { detailed=currentScreen; currentScreen->fullRedraw(); return; }
    leaveSample();
    if (c==0) screenSetup(&screenSong,0);
    if (c==1) { inputTop=0; screenSetup(&screenAudioInput,0); }
    if (c==2) screenSetup(&screenSettings,0);
    return;
  }
  if (r==2) return;
  if (v==Page::mixer) {
    if (r==13) mixBank=c*4;
    else if (r==11 || r==12) touchMixEdit(mixBank+c,r-6,CellEditAction::tap);
    appPublishProjectEdit();
    return;
  }
  if (v==Page::inputs) {
    if (i<8) screenTouchTap(28,4+inputTop+i);
    else if (!c) { inputTop=0; press(6); }
    else navigate(2);
    return;
  }
  if (r==10) {
    if (c) {
      auto& sample=p.instruments[cInstrument].chip.sample;
      if (sample.slice) chop.preview(sample,true);
      else listen();
    } else if (!recording() && p.instruments[cInstrument].chip.sample.frameCount) {
      int track=touchInputTrack();
      leaveSample();
      sampler(true);
      screenApplyPending();
      if (currentScreen==&screenSampleSettings && track>=0) touchSetInputTrack(track);
    } else transport(2);
  }
  if (r==11) {
    if (c) {
      if (!p.instruments[cInstrument].chip.sample.frameCount) screenMessage(MESSAGE_TIME,"Import or record first");
      else if (sampleReturn.row>=0) {
        const auto dest=sampleReturn;
        const int sound=cInstrument;
        sampleReturn.row=-1;
        leaveSample();
        returnToStep(dest,sound);
      } else navigate(1);
    }
    else importSlot(-1);
  }
  if (r==12) {
    if (c && p.instruments[cInstrument].chip.sample.frameCount) {
      auto& sample=p.instruments[cInstrument].chip.sample;
      if (sample.start>=sample.end) { screenMessage(MESSAGE_TIME,"Set forward region first"); return; }
      chop.open(sample);
      touchChopRedraw(0);
    } else if (c) press(18);
    else { leaveSample(); sampler(true); }
  }
}

int slider(int r,int c) {
  auto& p=chipnomadState->project;
  auto v=page();
  if (v==Page::fxValue && r==4) return scale(EffectEditor::display(fxEditor.value)-fxEditor.low,fxEditor.high-fxEditor.low+1,255);
  if (v==Page::sound && r==13 && c==1) {
    auto field=soundValue(soundRow);
    if (!field.label || field.high<=field.low) return -1;
    if (field.high==FILTER_CUTOFF_MAX_HZ) return filterControlFromCutoff(field.value);
    return scale(field.value-field.low,field.high-field.low+1,255);
  }
  if (v==Page::mixer && mixBank+c<p.tracksCount) {
    if (r==3) return p.trackVolume[mixBank+c];
    if (r==10) return p.trackPan[mixBank+c];
  }
  if (v==Page::instruments) {
    auto& inst=p.instruments[cInstrument];
    if (inst.type==InstrumentType::none) return -1;
    if (r==10) return inst.volume;
    if (r==11 && inst.type==InstrumentType::Sample) return (inst.chip.sample.pitch+48)*255/96;
    if (r==12 && touchFilter()) return filterControlFromCutoff(touchFilter()->filterCutoffHz);
  }
  return -1;
}

int meter(int c,int height) {
  int t=mixBank+c;
  return monitorMeterHeight(std::max(monitorDisplayTrackPeak(t,0),monitorDisplayTrackPeak(t,1)),height);
}

bool adjust(int id,int startX,int x,int y,int w,int h,bool finish) {
  if (id<100 || w<=0 || h<=0) return false;
  auto v=page();
  if (v==Page::phrase && id>=124 && id<188 && (id-100)%8==0) {
    Surface rows{w,h,v,tools};
    int a=(id-100)/8,b=3;
    while (b<10 && y>=rows.y(b+1)) ++b;
    static bool marking=false;
    if (a==b && !marking) return false;
    marking=!finish;
    batch.range(phraseStep(stepTop,a),phraseStep(stepTop,b));
    tools=Dock::selection;
    touchInvalidate();
    return true;
  }
  if (v==Page::phrase && notePicker(tools) && (id-100)/8==1) {
    static bool dragging=false;
    if (!dragging && abs(x-startX)<std::max(6,w/40)) return false;
    dragging=!finish;
    editHistoryGesture(!finish);
    setTiming(scale(x,w,10)-5);
    if (finish) editHistoryGesture(false);
    return true;
  }
  if (v==Page::detail || tracker(v) || recording()) return false;
  Surface grid{w,h,v};
  int r=(id-100)/8,c=(id-100)%8;
  auto& p=chipnomadState->project;
  if (v==Page::fxValue && r==4) {
    fxEditor.value.value=fxEditor.low+scale(x,w,fxEditor.high-fxEditor.low);
    fxEditor.replaceDigit=true;
    editHistoryGesture(!finish);
    fxEditor.apply(false,finish);
    if (finish) editHistoryGesture(false);
    touchInvalidate();
    return true;
  }
  if (v==Page::sound && r==13 && c==1 && slider(r,c)>=0) {
    auto field=soundValue(soundRow);
    auto b=grid.bounds(r,c);
    int pos=x-b.left, width=b.right-b.left;
    int value=field.high==FILTER_CUTOFF_MAX_HZ ?
      int(filterCutoffFromControl(scale(pos,width,255))+.5f):
      field.low+scale(pos,width,field.high-field.low);
    editHistoryGesture(!finish);
    changeSound(soundRow,value);
    if (finish) editHistoryGesture(false);
    return true;
  }
  if (v==Page::mixer && r>=4 && r<=9 && mixBank+c<p.tracksCount) {
    p.trackVolume[mixBank+c]=100-scale(y-grid.y(4),grid.y(10)-grid.y(4),100);
  } else if (v==Page::mixer && r==10 && mixBank+c<p.tracksCount) {
    int pan=scale(x-grid.x(r,c),grid.x(r,c+1)-grid.x(r,c),255);
    p.trackPan[mixBank+c]=abs(pan-128)<9 ? 128:pan;
  } else if (v==Page::instruments && slider(r,c)>=0) {
    auto& inst=p.instruments[cInstrument];
    previewDirty=audition;
    int value=scale(x,w,255);
    if (r==10) inst.volume=value;
    if (r==11) inst.chip.sample.pitch=scale(x,w,96)-48;
    if (r==12) touchFilter()->filterCutoffHz=filterCutoffFromControl(value);
  } else if (v==Page::sampler && r>=4 && r<10) {
    auto& sample=p.instruments[cInstrument].chip.sample;
    if (!sample.frameCount || sample.start>=sample.end) return true;
    if (chop.active() && chop.mode!=ChopEditor::trim) {
      if (finish) chop.wave(sample,x,w);
      return true;
    }
    if (sample.slice) {
      if (finish) screenMessage(MESSAGE_TIME,"Trim / Chop to edit slices");
      return true;
    }
    static int handle=-1;
    if (handle<0) {
      if (chop.active()) chop.remember(sample);
      handle=(chop.active()?scale(touchWaveFrame(startX,w),sample.frameCount,255):scale(startX,w,255))>(sample.start+sample.end)/2;
    }
    int pos=chop.active()?scale(touchWaveFrame(x,w),sample.frameCount,255):scale(x,w,255);
    if (handle) sample.end=std::max(pos,sample.start+1);
    else sample.start=std::min(pos,sample.end-1);
    if (sample.loopStart<sample.start || sample.loopStart>sample.end) sample.loopStart=sample.start;
    if (finish) handle=-1;
    touchRegionChanged();
  } else return false;
  projectModified=1;
  appPublishProjectEdit();
  touchInvalidate();
  return true;
}
}

void ambrNewPhrase() {
  touch::resetTracker();
  touch::songTop=touch::stepTop=touch::stepField=0;
  touchSelectSong(0,0);
  screenSetup(&screenSong,0);
  touch::selectTrack(touch::Page::detail,0);
}

namespace touch {
// Keep track and instrument identities distinct while waiting for a second tap.
static constexpr int noteBase=PROJECT_MAX_INSTRUMENTS+PROJECT_MAX_TRACKS+16;
static constexpr int effectBase=noteBase+16;
bool finishBeforeNextTap(int target) {
  return target>=noteBase || (target>=PROJECT_MAX_INSTRUMENTS && target<PROJECT_MAX_INSTRUMENTS+PROJECT_MAX_TRACKS);
}
// An occupied note can sound on release. Empty cells still wait for the
// double-tap window, since a single tap there writes to the project.
bool previewOnRelease(int target) {
  if (target<noteBase || target>=effectBase || page()!=Page::phrase) return false;
  return chipnomadState->project.phrases[touchPhraseIndex()].rows[target-noteBase].note!=EMPTY_VALUE_8;
}
int gestureTarget(int id) {
  if (id<100) return -1;
  int row=(id-100)/8,col=(id-100)%8;
  auto v=page();
  if (v==Page::phrase && tools==Dock::selection) return -1;
  if ((v==Page::phrase || v==Page::chain) && tools==Dock::closed &&
      (row==11 || row==12) && col<4) {
    int t=(row-11)*4+col;
    return t<chipnomadState->project.tracksCount ? PROJECT_MAX_INSTRUMENTS+t:-1;
  }
  if (v==Page::phrase && row>=3 && row<=10 && col>=4 && col<4+effectColumns)
    return effectBase+(stepTop+row-3)*3+col-4;
  if (v==Page::phrase && row>=3 && row<=10 && col==1)
    return noteBase+stepTop+row-3;
  if (v==Page::phrase && row>=3 && row<=10 && col==2)
    return PROJECT_MAX_INSTRUMENTS+PROJECT_MAX_TRACKS+stepTop+row-3;
  if (v==Page::slots && row>=3 && row<=12 && !col) return slotTop+row-3;
  if (v==Page::instruments && instrumentReturn.row>=0 && row>=3 && row<=9 && !col)
    return instrumentTop+row-3;
  return cableTarget(id);
}

void specialTap(int id,int target,int count) {
  if (target<0 || gestureTarget(id)!=target) return;
  if (target>=effectBase) {
    fxEditor.open((target-effectBase)/3,(target-effectBase)%3,count);
    return;
  }
  if (target>=noteBase) {
    int row=target-noteBase;
    auto& p=chipnomadState->project;
    auto& step=p.phrases[touchPhraseIndex()].rows[row];
    if (count==1 && step.note==EMPTY_VALUE_8) {
      activate((id-100)/8,1);
    } else {
      stepField=0;
      touchSelectStep(row,0);
      tools=Dock::closed;
      silence();
      if (count==3) {
        touchEditStep(7,0);
        appPublishProjectEdit();
      } else if (count==2) {
        if (step.instrument<PROJECT_MAX_INSTRUMENTS) cInstrument=step.instrument;
        openNotePicker();
        if (tools==Dock::chops && chopPickerCount>12) screenMessage(MESSAGE_TIME,"Tap range to enter chop number");
      } else if (step.note<p.pitchTable.length && step.instrument<PROJECT_MAX_INSTRUMENTS &&
                 step.volume && !audioManager.preparePreviewInstrument(&p,step.instrument,nullptr)) {
        audition=timedPreview=true;
        previewEffectRow(&step,{FX_ID_EMPTY,0},true);
        previewEnd=std::chrono::steady_clock::now()+std::chrono::milliseconds(2000);
      }
    }
  } else if (target>=PROJECT_MAX_INSTRUMENTS+PROJECT_MAX_TRACKS) {
    int r=(id-100)/8;
    if (count==1) activate(r,2);
    else if (count==3) openStepInstruments(r);
    else openInstrumentFromStep(stepTop+r-3);
  } else if (target>=PROJECT_MAX_INSTRUMENTS) {
    int t=target-PROJECT_MAX_INSTRUMENTS;
    if (count==1) selectTrack(page(),t);
    else if (count==2) audioManager.toggleTrackMute(t);
    else audioManager.toggleTrackSolo(t);
  } else if (cableTarget(id)==target) {
    if (count==1) importSlot(target);
    else if (count==2) activate((id-100)/8,0);
    else startCable(target);
  } else if (page()==Page::instruments) {
    instrumentFromStepTap((id-100)/8,target,count);
  } else if (page()==Page::slots) {
    silence();
    cInstrument=target;
    if (count==1) listen();
    else if (count==2) assignSlot();
    else navigate(3);
  }
  touchInvalidate();
}
}
