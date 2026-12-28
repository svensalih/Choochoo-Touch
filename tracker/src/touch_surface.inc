#include "touch_age_print.h"
#include "touch_fx_values.h"
#include "touch_note.h"
#include "touch_root.h"
#include "touch_length.h"
#include "send_gain.h"
#include "touch_context.h"
#include "track_saturation.h"
#include <future>
#include <climits>
#include "touch_stems.h"
#include "touch_wave_edit.h"
#include "touch_harmony.h"
#include "touch_batch.h"
#include "touch_evolve_save.h"
#include "phrase_print.h"
#include "touch_evolve_view.h"
#include "touch_step_editor.h"
bool touchCommitSteps(int,const Phrase&);
#include <cstring>
#include "touch_eq.h"
bool writeBatch(touch::Batch&,int);
#include "touch_chain.h"
#include "touch_song_rows.h"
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
#include "touch_arrangement.h"
#include "screens/screen_project.h"
int touchPhraseIndex();
bool touchBlankGrid();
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
bool touchTapNote(PhraseRow&,int);
void touchImportWav(const char*,bool);
void touchInvalidate();
void touchDraftMarkers(const InstrumentSample&,int);
void touchChopRedraw(int);
touch::WaveWindow touchWindow();
void touchSetWindow(touch::WaveWindow);
bool touchProcessWave(int,InstrumentSample&);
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
static Arrangement arrangement;
static const char* arrangementText(int,int);
static void arrangementDialog(int,const std::string&);
static void stopArrangement() {
  if (arrangement.listening) chipnomadQueuePlaybackStop(chipnomadState);
  arrangement.listening=false;
}
static void closeArrangement() {
  stopArrangement();
  arrangement.active=false;
  touchInvalidate();
}
static const AppScreen* sourceOwner;
static int sourceTop;
static InstrumentReturn instrumentReturn, sampleReturn, slotDestination;
static TrackCursor cursors[PROJECT_MAX_TRACKS];
static int slotRow=-1,slotTop,slotPrevious,slotPhrase;
static const char* slotText(int,int);
static int pickerSlot=-1,category=-1,pendingType=-1,typeTop;
static const char* typeRow(int);
static const char* instrumentRow(int,int);

static void rememberTrackCursor();
static int trackSound[PROJECT_MAX_TRACKS];
static ChainCopy chainCopy;
static SongRowCopy rowCopy;
static uint64_t rowRevision;
static PhraseCopy phraseCopy;
static const Project* usageOwner;
static PhraseContext phraseContext;
static EvolveMarks evolveMarks;
static StepEditor steps;
static void closeSteps(bool apply);
static int actionSong=-1,actionPhrase=-1;
static void cancelBatch();
static TrackNameEdit trackNameEdit;
static uint64_t ageSession=0;
static root::Editor rootEditor;
static int musicSlot=-1;
void resetSounds() {
  closeSteps(false);
  musicSlot=-1;
  musicPad=musicRow=beatMarkerOpen=false;
  source::library.reset();
  rootEditor.close();
  rootKeyView=rootTempoView=false;
  music::copiedKey.clear();
  ++ageSession;
  trackNameEdit={};
  if (arrangement.active) closeArrangement();
  cancelBatch();
  sourceOwner=nullptr;
  rowCopy.ready=false;
  chainCopy.ready=phraseCopy.ready=false;
  usageOwner=nullptr;
  phraseContext={};
  evolveMarks={};
  actionSong=actionPhrase=-1;
  slotDestination={};
  slotRow=sampleReturn.row=instrumentReturn.row=-1;
  std::fill_n(cursors,PROJECT_MAX_TRACKS,TrackCursor{});
  std::fill_n(trackSound,PROJECT_MAX_TRACKS,-1);
}
static const char* trackLabel(int t);
static int songTop, bank, stepTop, instrumentTop, inputTop, mixBank, stepField;
static Dock tools=Dock::closed;
Dock dock() { return arrangement.active && arrangement.choosingRest ? Dock::rest:tools; }
static bool chainView;
static int chainTop;
static int chainField;
static int draft;
static bool confirmNew;
static int volumeDigits=-1;
static Page editorPage;
static int editRow,editTrack,editRef;
static const char* trackerCell(Page,int,int);
static bool trackerFocus(Page,int,int);
static void trackerTap(Page,int,int);
void resetTracker() {
  closeSteps(false);
  if (arrangement.active) closeArrangement();
  confirmNew=false; volumePad=Page::detail;
  cancelBatch();
  instrumentReturn.row=-1;
  slotRow=-1;
  pickerSlot=-1;
  chainView=false;
  tools=Dock::closed;
  chainTop=chainField=0;
}


static bool loop = true;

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

static int soundForTap(const PhraseRow& step) {
  return tapInstrument(chipnomadState->project,step,cInstrument,trackSound[*pSongTrack]);
}

static void auditionNote(const PhraseRow& step,int milliseconds) {
  auto& p=chipnomadState->project;
  silence();
  if (step.note>=p.pitchTable.length || step.instrument>=PROJECT_MAX_INSTRUMENTS ||
      !step.volume || audioManager.preparePreviewInstrument(&p,step.instrument,nullptr)) return;
  audition=timedPreview=true;
  previewEffectRow(&step,{FX_ID_EMPTY,0},true);
  previewEnd=std::chrono::steady_clock::now()+std::chrono::milliseconds(milliseconds);
}

static void enterNote(int action,int value) {
  if (action==9) {
    auto& p=chipnomadState->project;
    auto test=readPhrase(p,touchPhraseIndex()).rows[touchPhraseRow()];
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
  // The automatic note already sounded on finger-up.
  if (action!=5 && (!selected(30) || action==9)) auditionNote(step,500);
}

#include "touch_sources.inc"
static const char* number(const char*,int);
static const char* caption(const char*);
void chooseType();
static void transport(int);
static bool recording();
#include "touch_age_actions.inc"
#include "touch_sound.inc"
#include "touch_root.inc"
#include "touch_track_fx.inc"
static TrackFXEditor trackFX;
static void hearFX(int phrase,int row,uint8_t instrument,FXCell value,bool start,bool finish) {
  auto& project=chipnomadState->project;
  auto& step=project.phrases[phrase].rows[row];
  const bool send=value.command==fxRSN || value.command==fxDSN;
  const bool sampleFX=value.command==fxSCF || value.command==fxSRS || value.command==fxSVL;
  // Match sequencer column order for duplicate commands.
  if (send || sampleFX) for (auto cell : step.fx) if (cell.command==value.command) value=cell;
  if (selected(30)) {
    if (audition) silence();
    chipnomadQueueLiveFX(chipnomadState,*pSongTrack,*pSongRow,*pChainRow,row,value);
    return;
  }
  if (step.note>=project.pitchTable.length || instrument>=PROJECT_MAX_INSTRUMENTS || !step.volume) return;
  if (!timedPreview) {
    silence();
    if (audioManager.preparePreviewInstrument(&project,instrument,nullptr)) return;
    audition=timedPreview=true;
    start=true;
  }
  // An expired one-shot has no input left to process. Replay once
  // on release in stopped preview, never retrigger a held sample or Song.
  const bool ended=finish && !start && (send || sampleFX) &&
    project.instruments[instrument].type==InstrumentType::Sample && previewSampleFrame()<0;
  previewEffectRow(&step,value,start || ended || (finish && !chipnomadLiveFX(value.command)));
  previewEnd=std::chrono::steady_clock::now()+std::chrono::seconds(3);
}
#include "touch_fx.inc"
#include "touch_stems.inc"
static void openSampleMusic(int beatMode=-1);
#include "touch_chop.inc"
static void showSavedPhrase(int source) {
  const int row=touchPhraseRow();
  projectModified=1;
  appPublishProjectEdit();
  screenSetup(&screenPhrase,-2);
  screenApplyPending();
  touchSelectStep(row,stepField);
  screenMessage(MESSAGE_TIME,"Phrase %d saved as %d",source,touchPhraseIndex());
  touchInvalidate();
}
static bool playingBeat;
static void stopBeatPreview() {
  if (playingBeat) silence();
  playingBeat=false;
}
static void previewBeat(const InstrumentSample& region) {
  // Drag probes reuse the active voice so the retrigger can fade the previous tail.
  if (!beatMarkerOpen || !playingBeat) silence();
  audition=playingBeat=playEditorRegion(&region,false);
  if (!playingBeat) screenMessage(MESSAGE_TIME,"Cannot preview beat");
}
#include "touch_batch.inc"
#include "touch_sample_music.inc"

Page page() {
  if (musicSlot>=0) {
    if (sampleMusicCurrent()) return Page::sampleInfo;
    closeSampleMusic();
  }
  musicRow=false;
  if (trackFXOpen && currentScreen!=&screenMixer) {
    trackFX.interaction.cancel();
    trackFXOpen=false;
  }
  if (arrangement.active) {
    if (currentScreen==&screenSong && chipnomadState &&
        arrangement.matches(chipnomadState->project,*pSongRow,*pSongTrack,*pChainRow))
      return Page::arrange;
    closeArrangement();
  }
  if (batchOpen) {
    if (!validBatch()) cancelBatch();
    else if (!batch.single) return Page::batch;
  }
  if (currentScreen!=&screenSampleSettings || !chop.active()) chop.mode=ChopEditor::closed;
  processOpen=chop.mode==ChopEditor::process;
  sampleActions=false;
  if (currentScreen!=&screenSampleSettings || recording()) chop.data=nullptr;
  else if (chipnomadState) {
    const auto& sample=chipnomadState->project.instruments[cInstrument].chip.sample;
    if (sample.data) {
      chop.bind(sample);
      sampleActions=chop.history.limit || sampleTrimmed(sample);
    } else chop.data=nullptr;
  }
  chopHome=chop.mode==ChopEditor::home;
  harmonyOpen=chop.mode==ChopEditor::harmonic;
  harmonyGrid=harmonyOpen && chop.canAlign();
  beatChopOpen=chop.mode==ChopEditor::beatChop;
  thresholdOpen=chop.mode==ChopEditor::threshold;
  chopOpen=chop.mode!=ChopEditor::closed;
  trimOpen=chop.mode==ChopEditor::trim;
  manualOpen=chop.mode==ChopEditor::manual;
  returnToPhrase=sampleReturn.row>=0 && currentScreen==&screenSampleSettings && !recording() &&
                 chipnomadState && chipnomadState->project.instruments[cInstrument].chip.sample.frameCount;
  wideWave=chop.compact() && !tempoPad(Page::sampler,11);
  if (fxEditor.phrase>=0 || fxEditor.blank) {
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
    if (currentScreen==&screenPhrase && slotDestination.matches(*pSongTrack,*pSongRow,*pChainRow,touchPhraseIndex()))
      return pickerSlot>=0 ? Page::types:Page::slots;
    slotRow=pickerSlot=-1;
  }
  if (currentScreen == &screenSong) {
    songTop=std::min(songTop,PROJECT_MAX_LENGTH-visibleRows(Page::song,tools));
    chainTop=std::min(chainTop,16-visibleRows(Page::chain,tools));
    bank=*pSongTrack/4*4;
    if (chainView) {
      if (chipnomadState->project.song[*pSongRow][*pSongTrack]==EMPTY_VALUE_16) chainTop=0;
      return Page::chain;
    }
    chainView=false;
    return Page::song;
  }
  if (currentScreen == &screenPhrase && (touchPhraseIndex() >= 0 || touchBlankGrid())) {
    activeSteps=readPhrase(chipnomadState->project,touchPhraseIndex()).steps();
    stepTop=phraseOffset(stepTop,tools);
    return Page::phrase;
  }
  if (soundSlot>=0) return Page::sound;
  if (currentScreen == &screenInstrument) {
    const auto& inst=chipnomadState->project.instruments[cInstrument];
    musicRow=inst.type==InstrumentType::Sample && inst.chip.sample.data && inst.chip.sample.frameCount;
    rootShortcut=chipnomadState->project.instruments[cInstrument].type==InstrumentType::Sample;
    return pickerSlot==cInstrument ? Page::types:Page::instruments;
  }
  pickerSlot=-1;
  if (currentScreen == &screenSampleSettings) {
    const auto& inst=chipnomadState->project.instruments[cInstrument];
    musicRow=!chopOpen && !recording() && inst.type==InstrumentType::Sample &&
             inst.chip.sample.data && inst.chip.sample.frameCount;
    return Page::sampler;
  }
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
      chainTop=bar>=8 ? 7:0;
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
  touchSelectSong(row,track);
  chainView=true;
  screenSetup(&screenSong,0);
  screenMessage(MESSAGE_TIME,"Tap + Phrase to create");
}

static void rememberSampleStep() {
  rememberTrackCursor();
  int savedPhrase=touchPhraseIndex(),savedStep=touchPhraseRow();
  sampleReturn={savedStep,savedPhrase,*pSongTrack,*pSongRow,*pChainRow,stepTop};
  // A tapped note can belong to a different sample than the last edited one.
  auto& p=chipnomadState->project;
  int sound=readPhrase(p,savedPhrase).rows[savedStep].instrument;
  if (sound<PROJECT_MAX_INSTRUMENTS && p.instruments[sound].type==InstrumentType::Sample)
    cInstrument=sound;
}
static bool recording() { return currentScreen==&screenSampleSettings && touchTakeActive(); }
static void leaveSample() {
  if (currentScreen==&screenSampleSettings) {
    silence();
    chop.history.clear();
    command(keyOpt);
    screenApplyPending();
  }
}

void scroll(int delta) {
  if (tracker(page()) && tools!=Dock::selection && !editingSteps(tools)) tools=Dock::closed;
  switch (page()) {
    case Page::fxList: case Page::fxPick: if (fxEditor.help) break; fxEditor.top=std::clamp(fxEditor.top+delta,0,std::max(0,fxEditor.count-10)); break;
    case Page::arrange:
      arrangement.top=std::clamp(arrangement.top+delta,0,arrangement.maxTop());
      arrangement.unplaced=-1;
      break;
    case Page::sources: sourceTop=std::clamp(sourceTop+delta,0,std::max(0,audioInputManager.deviceCount()-8)); break;
    case Page::chain: chainTop=std::clamp(chainTop+delta,0,16-closedRows(Page::chain)); break;
    case Page::song: songTop=std::clamp(songTop+delta,0,PROJECT_MAX_LENGTH-closedRows(Page::song)); break;
    case Page::phrase: stepTop=phraseOffset(stepTop+delta,tools); break;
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

#include "touch_step_editor.inc"
#include "touch_grid.inc"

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
  if (((row>=2 && row<=9) || row==13) && !sourceOwner) touchSetInputTrack(-1);
}

#include "touch_direct.inc"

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
  if (v==Page::sampleInfo) return sampleMusicText(r,c);
  if (volumePad==v && v!=Page::detail && r>=11 && r<=13) {
    if (r<13) return number("%d",chopDigit(r,c));
    return !c ? (v==Page::phrase ? "Clear":"Cancel"):c==1 ? number("Vol %d",draft):"Done";
  }
  if (tempoCell(v,r,c)) return bpmText();
  if (tempoPad(v,r)) return padText(r,c);
  if (v==Page::batch) return evolveMenu ? evolveCell(r,c):batchText(r,c);
  if (v==Page::fxList || v==Page::fxPick || v==Page::fxValue) return fxEditor.text(r,c);
  if (!r && hasTabs(v)) return tabNames[c];
  if (v==Page::arrange) return arrangementText(r,c);
  if (v==Page::sound && soundGroup==SoundGroup::age && (r==8 || r==9) &&
      p.instruments[cInstrument].type==InstrumentType::Sample && p.instruments[cInstrument].chip.sample.age.amount)
    return ageReading(r-8);
  if (v==Page::sound && soundGroup==SoundGroup::root) return rootText(r,c);
  if (v==Page::sound) return soundText(r,c);
  if (v==Page::sources) return inputListRow(r);
  if (v==Page::slots && r==13) return inputLink();
  if (v==Page::instruments && r==1 && c==1) {
    if (instrumentReturn.row<0) return inputLink();
    static char line[64];
    snprintf(line,sizeof(line),"%s\nTap hear  2x to step %02d",inputLink(),instrumentReturn.row+1);
    return line;
  }
  if (v==Page::slots) return slotText(r,c);
  if (v==Page::types) return typeRow(r);
  if (v==Page::instruments) return instrumentRow(r,c);
  if (tracker(v)) return trackerCell(v,r,c);
  const int i=r-3;
  if (r==1) {
    static const char* transport[]={"Play","Stop","Rec","Loop","BPM"};
    c=transportKey(v,c);
    if (c==1 && recording()) return "Stop all";
    if (c==4) return bpmText();
    return transport[c];
  }
  if (v==Page::mixer && trackFXOpen) return trackFX.text(r,c);
  if (v!=Page::sampler && r==14) {
    static const char* footer[]={"< Song","Inputs","Settings","More"};
    return footer[c];
  }
  if (v==Page::mixer) {
    if (r==13) return c==0 ? "Tr 1-4":c==1 && p.tracksCount>4 ? "Tr 5-8":c==2 ? "Resample":c==3 ? "Track FX":"";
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
    if (r==12 && !c) return appSettings.audioInputMonitor ? "Monitor on":"Monitor off";
    return "";
  }
  if (r==2) {
    if (musicRow && c) return sampleMusicLabel(false);
    if (const char* status=captureStatus()) return status;
    if (const char* status=gestureReadout()) return status;
    auto& inst=p.instruments[cInstrument];
    if (harmonyOpen) return chop.harmonyText(inst.chip.sample,r,c);
    if (beatChopOpen) return chop.beatText(r,c);
    if (thresholdOpen) return "Threshold Chop";
    if (v==Page::sampler && chop.active() && inst.chip.sample.slice) {
      static char info[40];
      snprintf(info,sizeof(info),"Chop %d / %d   Instr %d",chop.selected+1,
               sampleDecodeSliceCount(inst.chip.sample.slice),cInstrument);
      return info;
    }
    if (musicRow) {
      if (!inst.name[0]) return number("I%02d",cInstrument);
      char shortName[12];
      snprintf(shortName,sizeof(shortName),"%.11s",inst.name);
      return caption(shortName);
    }
    return inst.chip.sample.frameCount && inst.name[0] ? caption(inst.name):number("Sample  /  Instr %d",cInstrument);
  }
  if (v==Page::sampler && chop.active() && r>=3)
    return chop.text(p.instruments[cInstrument].chip.sample,r,c);
  if (r==3) {
    if (recording()) return c?"":touchInputMeter();
    if (c) return "Resample";
    if (touchInputTrack()>=0) return number("Input   Resample T%d",touchInputTrack()+1);
    return inputLink();
  }
  if (recording()) return r==14 && !c ? (inputWaitingForSignal() || touchTrackArmed() ? "Cancel":"Stop rec"):"";
  if (r==sampleReturnRow() && returnToPhrase) {
    static char label[32];
    snprintf(label,sizeof(label),"Use T%d step %02d",sampleReturn.track+1,sampleReturn.row+1);
    return label;
  }
  if (r==13 && sampleActions) return chop.text(p.instruments[cInstrument].chip.sample,r,c);
  if (r==14) return !c ? "Record":c==1 ? "Load sample":p.instruments[cInstrument].chip.sample.frameCount ? "Chop":"";
  return "";
}

bool focus(int r,int c) {
  auto v=page();
  if (v==Page::sampleInfo) return sampleMusicFocus(r,c);
  if (v==Page::sampler && harmonyOpen && r>=12 && !tempoPad(v,r))
    return chop.harmonyReady() && ((r==13 && c==int(chop.more)) || (r==12 && chop.aligned));
  if (v==Page::sampler && beatChopOpen && r>=10 && !tempoPad(v,r)) return chop.beatFocus(r,c);
  if (v==Page::arrange) return !r ? c==int(arrangement.phrase):
    arrangement.selected>=0 && arrangement.idAt(r)==arrangement.selected;
  if (v==Page::batch && suggestMenu) {
    const auto& s=batch.suggestion;
    if (suggestView==SuggestView::pick)
      return (r>=3 && r<3+referenceCount && referenceChoices[r-3].track==s.reference.track) ||
             (r==14 && !c && selected(30));
    if (r>=4 && r<=6) return s.style==suggestionStyle(r,c);

    if (r>=9 && r<=12) return s.added().has(suggestionRow(r,c));
    return (r==7 && !c && s.style<0) || (r==14 && !c && selected(30));
  }
  if (v==Page::batch && evolveMenu) {
    const int id=evolvePanel.action(r);
    if (evolvePanel.listedStep(r)>=0) return evolvePanel.listedStep(r)==evolvePanel.stepsSelected;
    if (id==EvolvePanel::StepsPlay) return !c && selected(30);
    if (id>=EvolvePanel::ActivityDirection && id<=EvolvePanel::ProtectLast) return activityFocus(id,c);
    if (id>=EvolvePanel::CutBack && id<=EvolvePanel::CutEnter) return cutFocus(id,c);
    if (id>=EvolvePanel::PitchPattern && id<=EvolvePanel::KeyHint) return pitchKeyFocus(id,c);
    return (id==EvolvePanel::Direction && (c==batch.evolveDirection || (c==3 && batch.evolveSemitones))) ||
      (id==EvolvePanel::Motion && batch.evolveMode==(c+1)%4) ||
      (id==EvolvePanel::Accent && batch.evolveMode==EvolveSettings::AccentBeat+c) ||
      (id==EvolvePanel::TimePattern && batch.timingMode==c+1) ||
      (id==EvolvePanel::TimePattern2 && batch.timingMode==(c+4)%6) ||
      (id==EvolvePanel::TimeSide && batch.timingSide==c) ||
      (id==EvolvePanel::TimeUnit && batch.timingBeats==c) ||
      (id==EvolvePanel::Division && batch.evolveTiming==c+1) ||
      (id==EvolvePanel::Order && c==batch.activityOrder()) ||
      (id==EvolvePanel::Switches && (c ? batch.evolveFrozen:batch.evolveBypass)) ||
      (id==EvolvePanel::Transport && !c && selected(30));
  }
  if (v==Page::batch && driftMenu && r==1) return c==int(followMenu);
  if (v==Page::batch && driftMenu && followMenu)
    return ((r==2 || r==3) && batch.followSource==(r-2)*4+c+1) ||
      (r==6 && batch.followSource && batch.followAmount==50*(c-2)) ||
      (r==10 && batch.driftBypass) || (r==14 && !c && selected(30));
  if (v==Page::batch && driftMenu)
    return (r==2 && c==batch.driftDirection) ||
      (r==3 && c==(batch.directed() ? batch.driftMode:batch.driftBeats)) ||
      (r==4 && batch.directed() && c==(driftLayout==DriftSettings::FullCycle ?
        batch.cycleEnd-DriftSettings::Bar:batch.driftBeats)) ||
      (r==7 && driftLayout==DriftSettings::Rate && batch.driftLimit!=DriftSettings::Continue &&
        batch.rateEnd==(c<2 ? c:c+1)) ||
      (r==9 && batch.directed() && c==batch.driftLimit) ||
      (r==10 && batch.driftBypass) || (r==14 && !c && selected(30));
  if (v==Page::batch && eqMenu)
    return (r==0 && c==batch.scope) || (r==10 && c==batch.band) ||
      (r==13 && !c && batch.bypass) || (r==14 && !c && selected(30));
  if (volumePad==v && r>=11 && r<=13) return false;
  if (tempoPad(v,r)) return false;
  if (tempoCell(v,r,c)) return tempoPage==v;
  if (v==Page::fxList || v==Page::fxPick || v==Page::fxValue) return r==14 && !c && selected(30);
  if (!r && hasTabs(v)) return tabPages[c]==v || (v==Page::sound && c==4);
  if (v==Page::sound && soundGroup==SoundGroup::age) {
    const auto& a=chipnomadState->project.instruments[cInstrument].chip.sample.age;
    if (r==2) return c==1+a.timed;
    return (r==13 && c==0 && chipnomadState->project.instruments[cInstrument].ageFreeze.active(chipnomadState->project.instruments[cInstrument].chip.sample)) ||
      (r==11 && c==1) || (r==14 && c==1 && selected(30)) ||
      (r==(a.timed ? 12:7) && a.bypass);
  }
  if (v==Page::sound && soundGroup==SoundGroup::root) return rootEditor.selected(r,c);
  if (v==Page::sound) return r==soundRow && soundValue(r).label;
  if (v==Page::slots) return slotPhrase>=0 && r>=3 && r<13 && slotTop+r-3==
    chipnomadState->project.phrases[slotPhrase].rows[slotRow].instrument;
  if (v==Page::types) {
    auto item=category>=0 && pendingType<0 && r>=3 && r<=12 ? touchTypeItem(category,typeTop+r-3):nullptr;
    return item && item->value==touchCurrentType();
  }
  if (v==Page::instruments) return r>=3 && r<=9 && instrumentTop+r-3==cInstrument;
  if (tracker(v)) return trackerFocus(v,r,c);

  if (r==1) {
    c=transportKey(v,c);
    if (v==Page::sampler && !recording()) {
      if (c==3) return chop.repeat;
      return c==0 && audition && editorPreviewFrame(chipnomadState->project.instruments[cInstrument].chip.sample.data)>=0;
    }
    return (c==0 && selected(30)) || (c==3 && loop);
  }
  int i=r-3;
  if (v==Page::mixer && trackFXOpen) return trackFX.focus(r,c);
  if (v==Page::mixer) return r==13 && c==mixBank/4;
  if (v==Page::sampler) return r==14 && !c && recording();
  return v==Page::inputs && i>=0 && i<8 && inputTop+i==audioInputManager.armedDeviceIndex(0);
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

#include "touch_song_rows.inc"
#include "touch_capture.inc"
static void returnToStep(const InstrumentReturn&,int);
#include "touch_quick_wav.inc"

static int storageSlot=-1;
void pollImport() {
  pollRoot();
  pollSampleMusic();
  chop.pollHarmony();
  if (interactionOpen && chipnomadState && trackFX.interaction.poll()) touchInvalidate();
  pollPrint();
  if (steps.active() && !steps.direct && chipnomadState && validSteps()) refreshStepClock(stepClock());
  if (soundSlot>=0 && soundGroup==SoundGroup::age && chipnomadState) {
    static AgeTarget previous[2];
    static int playing=-1;
    const auto* reading=chipnomadGetPlaybackStatus(chipnomadState);
    bool changed=playing!=reading->transportPlaying;
    playing=reading->transportPlaying;
    for (int row=0;row<2;++row) {
      const auto target=ageTarget(row);
      if (!previous[row].sameDisplay(target)) changed=true;
      previous[row]=target;
    }
    if (changed) touchInvalidate();
  }
  if (evolveMenu && batchTrack>=0 && chipnomadState) {
    static int previous=-1,previousCount=-1,previousStart=-1,previousMemory=-1;
    const auto& status=*chipnomadGetPlaybackStatus(chipnomadState);
    const auto& now=status.evolve[batchTrack];
    const int shown=!evolveLive(status,batchTrack,batchPhrase) ? -1:now.percent+(now.returning ? 101:0);
    const int playing=evolvePlaying(status);
    const int start=batch.startPlan.scope ? int(now.cutRevision):batch.evolveStartMs && !batch.evolveActivity ? now.lastStartPlusOne:0;
    const int memory=batch.evolveMemory ? 256*now.memoryRow+now.memoryLevel:0;
    if (shown!=previous || playing!=previousCount || start!=previousStart || memory!=previousMemory) touchInvalidate();
    previousMemory=memory;
    previousStart=start;
    previous=shown;
    previousCount=playing;
  }
  const int phrase=currentScreen==&screenPhrase && !batchOpen && tools==Dock::closed ? touchPhraseIndex():-1;
  if (chipnomadState && phrase>=0 && phrase<PROJECT_MAX_PHRASES && pSongTrack &&
      chipnomadState->project.phrases[phrase].evolve.enabled()) {
    auto& p=chipnomadState->project;
    const int transpose=barValue(p,p.song[*pSongRow][*pSongTrack],*pChainRow,true);
    if (evolveMarks.update(p,phrase,*pSongTrack,*chipnomadGetPlaybackStatus(chipnomadState),
                           editHistoryRevision(),transpose,*pSongRow,*pChainRow)) touchInvalidate();
  } else if (evolveMarks.group.phrase>=0) {
    evolveMarks={};
    touchInvalidate();
  }
  if (driftMenu && batchTrack>=0 && chipnomadState) {
    static int previousMs=0,previousSource=0;
    const auto* playing=chipnomadGetPlaybackStatus(chipnomadState);
    const auto& d=playing->tracks[batchTrack].drift;
    if (followMenu && batch.followSource) {
      const auto& src=playing->tracks[batch.followSource-1];
      int ms=src.drift.blocked ? INT_MIN:src.mode==PlaybackMode::stopped ? INT_MAX:src.drift.currentMs;
      if (ms!=previousSource) { previousSource=ms; touchInvalidate(); }
    }
    int shown=d.blocked ? INT_MIN:!d.random ? INT_MAX:d.currentMs;
    if (previousMs!=shown) { previousMs=shown; touchInvalidate(); }
  }
  if (phraseContext.expire(PhraseContext::Clock::now())) touchInvalidate();
  if (inputsChanged && !recording() && !audioInputManager.armedCount()) {
    inputsChanged=false;
    audioInputManager.enumerate();
    sourceTop=0;
    touchInvalidate();
  }
  if (stems.valid() && stems.wait_for(std::chrono::seconds(0))==std::future_status::ready)
    screenMessage(MESSAGE_TIME,stems.get()?"Saved in samples/Stems":"Stem export failed");
  // Coalesce slider motion and retry if the audio snapshot queue was busy.
  if (previewDirty && audition && refreshInstrumentPreview(&chipnomadState->project.instruments[cInstrument]))
    previewDirty=false;
  int action;
  std::string value;
  if (takeStorageChoice(action,value) && !recording()) {
    if (action==13) {
      if (page()==Page::song && trackNameEdit.apply(chipnomadState->project,value.c_str()))
        projectModified=1;
      trackNameEdit={};
      touchInvalidate();
    } else if (action>=9 && action<=12) {
      if (page()==Page::arrange) arrangementDialog(action,value);
    } else if (action<5 || action==14 || (page()==Page::sampler && storageSlot==cInstrument)) {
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
  if (recording() || !importStillCurrent() || fileGetDefaultDirectory(root,sizeof(root)) ||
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
    EditHistoryScope edit("Load sound");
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
  trackFX.interaction.cancel();
  trackFXOpen=false;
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
  if ((c==0 || c==3) && page()==Page::sampler && !recording()) {
    const auto& sample=chipnomadState->project.instruments[cInstrument].chip.sample;
    if (c==0) chop.play(sample);
    else chop.toggleLoop(sample);
    return;
  }
  if (c==1) {
    if (recording()) transport(2);
    silence();
    press(31);
    return;
  }
  if (c==2) {
    silence();
    if (recording()) {
      if (touchInputTrack()>=0) press(16);
      else { touchFinishExternal(); audioInputManager.disarmAll(); }
      return;
    }
    if (page()!=Page::sampler) { navigate(2); return; }
    if (!chipnomadState->project.instruments[cInstrument].chip.sample.frameCount && !strcmp(touchTakeLabel(),"Rec")) {
      if (touchInputTrack()<0) {
        if (touchArmCable() && !touchStartCable()) audioInputManager.disarmAll();
      } else press(16);
    }
    else screenMessage(MESSAGE_TIME,"No empty instrument");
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

}

static void phraseHistory(bool redo) {
  if (!(redo ? editHistoryRedo() : editHistoryUndo())) return;
  appPublishProjectEdit();
  screenSetup(&screenPhrase,-2);
}

static void resampleTrack(int track) {
  if (track<0 || track>=chipnomadState->project.tracksCount) return;
  navigate(2);
  screenApplyPending();
  if (page()==Page::sampler) {
    touchSetInputTrack(track);
    screenMessage(MESSAGE_TIME,"T%d ready - tap Record",track+1);
  }
}
#include "touch_tracker.inc"
#include "touch_arrangement.inc"
#include "touch_instruments.inc"
#include "touch_step_instruments.inc"
#include "touch_instrument_return.inc"
#include "touch_volume.inc"

void activate(int r,int c) {
  auto v=page();
  if (v==Page::detail || r<0 || r>=Surface::count || c<0 ||
      c>=Surface{1,1,v,dock()}.columnsAt(r)) return;
  if (v==Page::sampleInfo) { sampleMusicTap(r,c); return; }
  if (v==Page::phrase && editingSteps(tools) && stepTap(r,c)) return;
  if (confirmNew && !(v==Page::song && r==1 && tools==Dock::closed)) confirmNew=false;
  if (!*cell(r,c)) {
    if (v==Page::fxValue) fxEditor.close();
    return;
  }
  auto& p=chipnomadState->project;
  if (v==Page::arrange) {
    if (r) { arrangementTap(r,c); return; }
    closeArrangement();
    v=page();
    if (tabPages[c]==v) return;
  }
  if (batchOpen && batch.single && !(r==13 && c<3) && !(r==14 && c<2)) {
    if (r==12) {
      batchTap(c==2 ? 13:14,2);
      touchInvalidate();
      return;
    }
    cancelBatch();
  }
  if (tempoCell(v,r,c)) { if (!recording()) openTempo(false); return; }
  if (v==Page::batch) {
    if (evolveMenu) evolveTap(r,c);
    else batchTap(r,c);
    touchInvalidate();
    return;
  }
  if (v==Page::fxList || v==Page::fxPick || v==Page::fxValue) { fxEditor.tap(r,c); return; }
  if (v==Page::sampler && !recording()) {
    auto& inst=p.instruments[cInstrument];
    auto& sample=inst.chip.sample;
    if (r==2 && c && musicRow) { openSampleMusic(); return; }
    if ((thresholdOpen || beatChopOpen || harmonyOpen) && r==2) return;
    if (r==2 && sample.data && !trimOpen) {
      silence();
      if (processOpen) chop.mode=ChopEditor::closed;
      else chop.open(sample,ChopEditor::process);
      touchInvalidate();
      return;
    }
    if (processOpen && r==14) {
      silence();
      if (!c) {
        storageSlot=cInstrument;
        androidStorage(4,inst.name);
      } else if (c==1) splitStems(sample);
      else {
        chop.mode=ChopEditor::closed;
        detailed=currentScreen;
        currentScreen->fullRedraw();
      }
      return;
    }
    if ((chop.active() && r>=3) || (r==13 && sampleActions)) {
      chop.tap(sample,r,c);
      touchInvalidate();
      return;
    }
  }
  if (!r && hasTabs(v)) {
    if (v==Page::mixer && trackFXOpen) {
      trackFX.interaction.cancel();
      trackFXOpen=false;
      touchInvalidate();
    }
    if (v==Page::sound) {
      if (soundGroup==SoundGroup::root) leaveRoot();
      soundSlot=-1;
      if (c==4) { silence(); return; }
    }
    const auto fromInstrument=instrumentReturn;
    instrumentReturn.row=-1;
    // A second visit to the active Chain tab opens its track chooser.
    if (v==Page::chain && tabPages[c]==v && !recording()) {
      tools=tools==Dock::tracks ? Dock::closed:Dock::tracks;
      if (tools==Dock::tracks)
        chainTop=std::clamp(chainTop,*pChainRow-visibleRows(v,tools)+1,*pChainRow);
      touchInvalidate();
      return;
    }
    if (recording() || tabPages[c]==v) return;
    if (v==Page::phrase) rememberTrackCursor();
    if (c==2 && (v==Page::instruments || v==Page::sound) && fromInstrument.row<0 &&
        p.instruments[cInstrument].type!=InstrumentType::none)
      trackSound[*pSongTrack]=cInstrument;
    if (c>=3) {
      navigate(c-1);
      if (c==3 && fromInstrument.row>=0) sampleReturn=fromInstrument;
    }
    else {
      sampleReturn.row=-1;
      silence();
      leaveSample();
      switchLevel(v,c);
    }
    return;
  }
  if (v==Page::sound && soundGroup==SoundGroup::root) { rootTap(r,c); return; }
  if (v==Page::sound) { soundTap(r,c); return; }
  if (v==Page::sources) { inputListTap(r); return; }
  if ((v==Page::slots && r==13) || (v==Page::instruments && r==1 && c==1) ||
      (v==Page::sampler && r==3 && !recording())) {
    openSources();
    if (v==Page::sampler && c) resampleSources=true;
    return;
  }
  if (v==Page::slots) { slotTap(r,c); return; }
  if (v==Page::types) {
    if (slotRow>=0) slotTypeTap(r);
    else typeTap(r);
    return;
  }
  if (v==Page::instruments) { instrumentTap(r,c); return; }
  if (tracker(v)) {
    // Long presses still enter trackerTap directly for the clipboard menu.
    if (openArrangement(v,r,c)) return;
    trackerTap(v,r,c);
    if (v==Page::phrase && tools==Dock::numeric && stepField==2 && c==3) {
      volumePad=v; volumeDigits=-1;
    }
    return;
  }
  int i=r-3;
  if (r==1) { transport(transportKey(v,c)); return; }
  if (recording() && (r!=14 || c)) return;
  silence();

  if (v==Page::mixer && trackFXOpen) {
    trackFX.tap(r,c);
    if (!trackFXOpen) mixBank=trackFX.track/4*4;
    touchInvalidate();
    return;
  }
  if (v!=Page::sampler && r==14) {
    if (c==3) { detailed=currentScreen; currentScreen->fullRedraw(); return; }
    leaveSample();
    if (c==0) screenSetup(&screenSong,0);
    if (c==1) { inputTop=0; screenSetup(&screenAudioInput,0); }
    if (c==2) screenSetup(&screenSettings,0);
    return;
  }
  if (r==2 && v!=Page::mixer) return;
  if (v==Page::mixer) {
    if (r==13 && c==3) { trackFX.open(mixBank,*pSongTrack); touchInvalidate(); return; }
    if (r==2) { resampleTrack(mixBank+c); return; }
    if (r==13 && c==2) {
      navigate(2);
      screenApplyPending();
      if (page()==Page::sampler) { openSources(); resampleSources=true; }
    }
    else if (r==13) mixBank=c*4;
    else if (r==11 || r==12) touchMixEdit(mixBank+c,r-6,CellEditAction::tap);
    appPublishProjectEdit();
    return;
  }
  if (v==Page::inputs) {
    if (r==12 && !c) {
      appSettings.audioInputMonitor=!appSettings.audioInputMonitor;
      audioInputManager.setMonitor(appSettings.audioInputMonitor);
      settingsSave();
      if (appSettings.audioInputMonitor) screenMessage(MESSAGE_TIME,"Monitor on - use headphones");
    } else if (i<8) screenTouchTap(28,4+inputTop+i);
    else if (!c) { inputTop=0; press(6); }
    else navigate(2);
    return;
  }
  if (r==sampleReturnRow() && returnToPhrase) {
    const auto dest=sampleReturn;
    const int sound=cInstrument;
    sampleReturn.row=-1;
    leaveSample();
    returnToStep(dest,sound);
  } else if (r==14 && c==1) importSlot(-1);
  else if (r==14 && !c) {
    if (!recording() && p.instruments[cInstrument].chip.sample.frameCount) {
      const int previous=cInstrument, track=touchInputTrack();
      leaveSample();
      sampler(true);
      screenApplyPending();
      if (cInstrument==previous || currentScreen!=&screenSampleSettings) return;
      if (track>=0) touchSetInputTrack(track);
    }
    transport(2);
  } else if (r==14) {
    auto& sample=p.instruments[cInstrument].chip.sample;
    if (sample.start>=sample.end) { screenMessage(MESSAGE_TIME,"Set forward region first"); return; }
    chop.open(sample);
    touchChopRedraw(chop.selected);
  }
}

int slider(int r,int c) {
  if (volumePad!=Page::detail && r>=11 && r<=13) return -1;
  if (page()==Page::sampler && thresholdOpen && r==10) return chop.level*255/100;
  auto& p=chipnomadState->project;
  auto v=page();
  if (v==Page::batch && eqMenu) {
    const auto& band=batch.eq.bands[batch.band];
    if (r==12 && c==1) return scale(band.q-kEQQMin,kEQQMax-kEQQMin+1,255);
    if (r==11) return c ? scale(band.gain+30,61,255):int(EQGraph::normalized(band.frequency)*255);
    return -1;
  }
  if (v==Page::batch && c==((driftMenu || evolveMenu || suggestMenu) ? 0:1)) {
    auto field=rhythmControl(evolveMenu ? evolvePanel.action(r):r);
    if (field.field) return field.thumb();
  }
  if (tempoPad(v,r) || tempoCell(v,r,c)) return -1;
  if (v==Page::fxValue && r==4) return fxEditor.sliderPosition();
  if (v==Page::sound && soundGroup==SoundGroup::age) {
    const int type=ageTypeAt(r,c);
    if (type>=0) {
      int amount=p.instruments[cInstrument].chip.sample.ageMix.level[type];
      return amount>0 ? scale(amount,101,255):-1;
    }
    const auto field=soundValue(r);
    return field.label ? scale(field.value-field.low,field.high-field.low+1,255):-1;
  }
  if (v==Page::sound && r==13 && c==1) {
    auto field=soundValue(soundRow);
    if (!field.label || field.high<=field.low || (soundGroup==SoundGroup::basic && soundRow==3)) return -1;
    if (field.high==FILTER_CUTOFF_MAX_HZ) return filterControlFromCutoff(field.value);
    return scale(field.value-field.low,field.high-field.low+1,255);
  }
  if (v==Page::mixer && trackFXOpen) return trackFX.slider(r);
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
  if (v==Page::sampler && thresholdOpen && !tempoPad(v,(id-100)/8) && ((id-100)/8==10 || (id-100)/8==11)) {
    int value=scale(x,w,100);
    if (value!=chop.level) chop.detect(chipnomadState->project.instruments[cInstrument].chip.sample,value);
    return true;
  }
  if (v==Page::batch && suggestMenu) {
    if ((id-100)/8!=3) return false;
    auto control=rhythmControl(3);
    if (!control.field) return false;
    const auto rail=waveArea(w);
    control.set(control.at(std::clamp(x-rail.left,0,rail.width-1),rail.width),finish);
    return true;
  }
  if (v==Page::batch && eqMenu) return adjustEQ(id,x,y,w,h,finish);
  if (v==Page::batch && evolveMenu)
    return (id-100)%8==0 && adjustEvolve((id-100)/8,startX,x,w,h,finish,rhythmDragging);
  const bool inlineTiming=v==Page::phrase && tools==Dock::step && id==100+13*8+1;
  if (inlineTiming || (v==Page::batch && (id-100)%8==(driftMenu ? 0:1))) {
    int row=(id-100)/8;
    auto field=rhythmControl(row);
    if (!inlineTiming && !field.field) return false;
    if (!driftMenu && !rhythmDragging && abs(x-startX)<std::max(6,w/40)) return false;
    rhythmDragging=!finish;
    const auto b=Surface{w,h,v,tools}.bounds(row,driftMenu ? 0:1);
    if (inlineTiming) setTiming(scale(x-b.left,b.right-b.left,10)-5);
    else field.set(field.at(x-b.left,b.right-b.left));
    return true;
  }
  if (v==Page::detail || tracker(v) || recording()) return false;
  Surface grid{w,h,v};
  int r=(id-100)/8,c=(id-100)%8;
  auto& p=chipnomadState->project;
  if (v==Page::fxValue && r==4) {
    fxEditor.moveSlider(x,w);
    editHistoryGesture(!finish);
    fxEditor.apply(false,finish);
    if (finish) editHistoryGesture(false);
    touchInvalidate();
    return true;
  }
  if (v==Page::sound && soundGroup==SoundGroup::age) {
    const int type=ageTypeAt(r,c);
    const auto field=soundValue(r);
    if (type<0 && !field.label) return false;
    const auto b=grid.bounds(r,c);
    const int value=type>=0 ? ageDrag.level(startX,x,b.left,b.right-b.left,finish)
      :field.low+scale(x,w,field.high-field.low);
    // Keep motion within the touch handler even before horizontal intent
    // is clear. Only a short release is handed back as a toggle.
    if (value<0) return !finish;
    editHistoryGesture(!finish);
    if (type>=0) changeAgeType(type,value);
    else changeSound(r,value);
    if (finish) editHistoryGesture(false);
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
  if (v==Page::mixer && trackFXOpen) {
    if (!trackFX.adjust(r,x,w,finish)) return false;
    touchInvalidate();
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
    if (r==10) return false;
    if (r==11) inst.chip.sample.pitch=scale(x,w,96)-48;
    if (r==12) touchFilter()->filterCutoffHz=filterCutoffFromControl(value);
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
static constexpr int noteBase=PROJECT_MAX_INSTRUMENTS+PROJECT_MAX_TRACKS+PHRASE_STEPS;
static constexpr int effectBase=noteBase+PHRASE_STEPS;
static constexpr int arrangementBase=effectBase+PHRASE_STEPS*3;
static constexpr int restTarget=arrangementBase+PROJECT_MAX_PHRASES;
static constexpr int holdRecordTarget=arrangementBase+PROJECT_MAX_PHRASES+1;
bool finishBeforeNextTap(int target) {
  return (target>=noteBase && target<arrangementBase) || (target>=PROJECT_MAX_INSTRUMENTS && target<PROJECT_MAX_INSTRUMENTS+PROJECT_MAX_TRACKS);
}
// Resolve the sound on release. Keep a blank cell unchanged during the
// double-tap window, so opening the picker never writes a provisional C4.
bool deliverOnRelease(int id,int target) {
  if (target<noteBase || target>=effectBase || page()!=Page::phrase) return false;
  auto step=readPhrase(chipnomadState->project,touchPhraseIndex()).rows[target-noteBase];
  // A Rest is a real note. Wait for the double-tap window before waking it
  // so entering the note picker alone never changes the arrangement.
  if (step.dynamics.rest) return false;
  if (step.note!=EMPTY_VALUE_8) {
    specialTap(id,target,1);
    return true;
  }
  if (touchTapNote(step,soundForTap(step))) auditionNote(step,2000);
  return false;
}
int gestureTarget(int id) {
  if (id<100) return -1;
  int row=(id-100)/8,col=(id-100)%8;
  auto v=page();
  if (v==Page::arrange) {
    if (row==2 && col==2 && arrangement.canRest() && !arrangement.choosingRest &&
        arrangement.suggestedRest) return restTarget;
    int ref=arrangement.idAt(row);
    return ref<0 ? -1:arrangementBase+ref;
  }
  if (v==Page::phrase && (tools==Dock::selection || editingSteps(tools) || lengthPanel(tools) ||
        (gridRow(v,tools,row) && phraseStep(stepTop,row,tools)>=activeSteps))) return -1;
  if (trackRow(v,tools,row) && col<4) {
    int t=trackAt(v,row,col);
    return t<chipnomadState->project.tracksCount ? PROJECT_MAX_INSTRUMENTS+t:-1;
  }
  if (v==Page::phrase && gridRow(v,tools,row) && col>=4 && col<4+effectColumns)
    return effectBase+phraseStep(stepTop,row,tools)*3+col-4;
  if (v==Page::phrase && gridRow(v,tools,row) && col==1)
    return noteBase+phraseStep(stepTop,row,tools);
  if (v==Page::phrase && gridRow(v,tools,row) && col==2)
    return PROJECT_MAX_INSTRUMENTS+PROJECT_MAX_TRACKS+phraseStep(stepTop,row,tools);
  if (v==Page::slots && row==2 && col==1 && appSettings.quickStop==2)
    return holdRecordTarget;
  if (v==Page::slots && row>=3 && row<=12 && !col) return slotTop+row-3;
  if (v==Page::instruments && instrumentReturn.row>=0 && row>=3 && row<=9 && !col)
    return instrumentTop+row-3;
  return cableTarget(id);
}

void specialTap(int id,int target,int count) {
  if (target<0 || gestureTarget(id)!=target) return;
  if (page()==Page::arrange) {
    if (target==restTarget) chooseRest(count==3 ? 0:arrangement.suggestedSteps);
    else arrangementGesture((id-100)/8,count);
    return;
  }
  if (page()==Page::slots && target==holdRecordTarget) {
    if (count==3) quickStepSound(true);
    else slotTap(2,1);
    return;
  }
  if (target>=effectBase) {
    fxEditor.open((target-effectBase)/3,(target-effectBase)%3,count);
    return;
  }
  if (target>=noteBase) {
    int row=target-noteBase;
    auto& p=chipnomadState->project;
    auto& step=readPhrase(p,touchPhraseIndex()).rows[row];
    if (count==1 && (step.note==EMPTY_VALUE_8 || step.dynamics.rest)) {
      activate((id-100)/8,1);
    } else {
      silence();
      if (count==3 && step.note==EMPTY_VALUE_8 && step.instrument==EMPTY_VALUE_8 && step.volume==EMPTY_VALUE_16) {
        openStepInstruments((id-100)/8,true);
        return;
      }
      stepField=0;
      touchSelectStep(row,0);
      tools=Dock::closed;
      if (count==3) {
        const bool hadNote=step.note!=EMPTY_VALUE_8;
        touchEditStep(7,0);
        const int id=touchPhraseIndex();
        const auto& updated=readPhrase(p,id).rows[row];
        if (hadNote && id>=0 && updated.note==EMPTY_VALUE_8 && !selected(30)) {
          bool fx=false;
          for (const auto& cell:updated.fx) fx|=cell.command<fxTotalCount;
          phraseContext.cleared(id,fx,PhraseContext::Clock::now());
        }
        appPublishProjectEdit();
      } else if (count==2) {
        if (step.instrument<PROJECT_MAX_INSTRUMENTS) cInstrument=step.instrument;
        openNotePicker();
        if (tools==Dock::chops && chopPickerCount>12) screenMessage(MESSAGE_TIME,"Tap range to enter chop number");
      } else auditionNote(step,2000);
    }
  } else if (target>=PROJECT_MAX_INSTRUMENTS+PROJECT_MAX_TRACKS) {
    int r=(id-100)/8;
    if (count==1) activate(r,2);
    else if (count==3) openStepInstruments(r);
    else openInstrumentFromStep(phraseStep(stepTop,r,tools));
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
