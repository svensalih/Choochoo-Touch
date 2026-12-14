// The same page and row definitions drive rendering and hit testing.
#include "touch_song.h"
int touchPhraseIndex();
int touchPhraseRow();
void touchSelectStep(int,int);
void touchSelectSong(int,int);
void touchMixEdit(int,int,CellEditAction);
const char* touchInputName();

#include "meter_display.h"
#include "synth/multimode_filter.h"
void touchEditStep(int,int);
void touchImportWav(const char*);
void touchInvalidate();
void touchRegionChanged();
bool takeImportedWav(char*,int);
InstrumentVoicePostSettings* touchFilter();

namespace touch {
static int songTop, bank, stepTop, instrumentTop, inputTop, mixBank, pickTop, stepField;
static bool loop = true;
static bool tempo;
static bool audition;
static void silence() {
  if (audition) audioManager.stopSamplePreview();
  audition=false;
}
static void listen() {
  silence();
  auto& p=chipnomadState->project;
  if (audioManager.preparePreviewInstrument(&p,cInstrument,nullptr)) {
    screenMessage(MESSAGE_TIME,"Select a sound first");
    return;
  }
  audition=true;
  audioManager.previewMidiNote(36,100);
}

Page page() {
  if (!appHasProject() || !currentScreen || charEditIsOpen()) return Page::detail;
  if (detailed && detailed != currentScreen) detailed = nullptr;
  if (detailed) return Page::detail;
  if (currentScreen == &screenSong) return Page::song;
  if (currentScreen == &screenPhrase && touchPhraseIndex() >= 0) return Page::phrase;
  if (currentScreen == &screenInstrument) return Page::instruments;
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

static bool recording() { return currentScreen==&screenSampleSettings && touchTakeActive(); }
static void leaveSample() {
  if (currentScreen==&screenSampleSettings) {
    command(keyOpt);
    screenApplyPending();
  }
}

void scroll(int delta) {
  switch (page()) {
    case Page::song: songTop=std::clamp(songTop+delta,0,PROJECT_MAX_LENGTH-8); break;
    case Page::phrase: stepTop=std::clamp(stepTop+delta,0,8); break;
    case Page::instruments: instrumentTop=std::clamp(instrumentTop+delta,0,PROJECT_MAX_INSTRUMENTS-5); break;
    case Page::inputs: inputTop=std::clamp(inputTop+delta,0,std::max(0,audioInputManager.deviceCount()-8)); break;
    default: break;
  }
}

const char* cell(int r,int c) {
  auto& p=chipnomadState->project;
  const Page v=page();
  const int i=r-3;
  if (r==0) {
    static const char* tabs[]={"Song","Phrase","Sample","Instr","Mixer"};
    return tabs[c];
  }
  if (r==1) {
    static const char* transport[]={"Play","Stop","Rec","Loop","BPM"};
    if (c==4) return number("%d BPM",(int)(p.tickRate*2.5f+.5f));
    if (c==2 && recording()) return "REC *";
    return transport[c];
  }
  if (r==14 && tempo) {
    static const char* bpm[]={"-5 BPM","-1 BPM","+1 BPM","+5 BPM"};
    return bpm[c];
  }
  if (r==14) {
    if (v==Page::phrase) {
      static const char* footer[]={"Oct -","Oct +","Undo","More"};
      return footer[c];
    }
    static const char* footer[]={v==Page::song ? "Project":"< Song","Inputs","Settings","More"};
    return footer[c];
  }
  if (v==Page::song) {
    if (r==2) return c==0 ? "Row" : bank+c<=p.tracksCount ? number("Tr %d",bank+c) : "";
    if (r<=10) {
      if (!c) return number("%d",songTop+i+1);
      const int t=bank+c-1;
      if (t>=p.tracksCount) return "";
      const auto ref=p.song[songTop+i][t];
      auto& play=chipnomadGetPlaybackStatus(chipnomadState)->tracks[t];
      if (ref==EMPTY_VALUE_16) return "+";
      return number(play.mode!=PlaybackMode::stopped && play.songRow==songTop+i ? "> %d":"%d",ref);
    }
    static const char* song[]={"Rows -","Rows +","Tr 1-4","Tr 5-8",
      "Undo","Redo","Files","Chain","Open","New","Save","Export"};
    return song[(r-11)*4+c];
  }
  if (v==Page::phrase) {
    if (r==2) {
      static const char* heads[]={stepTop ? "1-8 >":"9-16 >","Note","Instr","Volume"};
      return heads[c];
    }
    if (r<=10) {
      int n=stepTop+i;
      const auto& row=p.phrases[touchPhraseIndex()].rows[n];
      auto& play=chipnomadGetPlaybackStatus(chipnomadState)->tracks[*pSongTrack];
      if (!c) return number(play.mode!=PlaybackMode::stopped && play.songRow==*pSongRow &&
        play.chainRow==*pChainRow && play.phraseRow==n ? "> %d":"%d",n+1);
      if (c==1) return row.note==EMPTY_VALUE_8 ? "+" : caption(noteName(&p,row.note));
      if (c==2) return row.instrument==EMPTY_VALUE_8 ? "--" : number("%d",row.instrument);
      return row.volume==EMPTY_VALUE_16 ? "--" : number("%d",row.volume);
    }
    if (r==13) {
      static const char* tools[]={"Copy","Paste","Delete","< Song"};
      return tools[c];
    }
    if (!stepField) return label(pianoKey(r,c));
    if (stepField==1) {
      if (r==11) return c==0 ? "Lower":c==4 ? "Higher":"";
      int index=pickTop+c;
      return index<PROJECT_MAX_INSTRUMENTS && p.instruments[index].type!=InstrumentType::none ?
        number("%d",index):"";
    }
    if (r==11) return " ";
    return c==0 ? "-1":c==6 ? "+1":c==3 ? "Vol":"";
  }
  if (v==Page::mixer) {
    if (r==13) return c==0 ? "Tr 1-4":c==1 && p.tracksCount>4 ? "Tr 5-8":"";
    int t=mixBank+c;
    if (t>=p.tracksCount) return "";
    if (r==2) return number("Tr %d",t+1);
    if (r==3) return number("%d%%",p.trackVolume[t]);
    if (r<10) return "";
    if (r==10) return p.trackPan[t]==128 ? "Pan C":number("Pan %+d",p.trackPan[t]-128);
    if (r==11) return audioManager.trackStates[t]==TRACK_MUTED ? "[Mute]":"Mute";
    return audioManager.trackStates[t]==TRACK_SOLO ? "[Solo]":"Solo";
  }
  if (v==Page::instruments) {
    if (r==2) return number("Instrument %d",cInstrument);
    if (r<8) {
      const auto& inst=p.instruments[instrumentTop+i];
      if (!c) return number("Select %d",instrumentTop+i);
      return inst.type==InstrumentType::none ? "Empty" : caption(inst.name[0] ?
        inst.name : getInstrumentDefinition(inst.type)->uiName);
    }
    const auto& inst=p.instruments[cInstrument];
    if (r==11) {
      static const char* tools[]={"Slots -","Slots +","Edit","Pool"};
      return tools[c];
    }
    if (inst.type==InstrumentType::none) return r==12 && !c ? "+Sample":"";
    if (r==8) return number("Volume  %d",inst.volume);
    if (r==9 && inst.type==InstrumentType::Sample) return number("Pitch  %+d st",inst.chip.sample.pitch);
    if (r==10 && touchFilter()) return number("Filter  %d Hz",int(touchFilter()->filterCutoffHz));
    if (r==12) return c==0 ? "Preview":c==1 ? "Stop":c==2 ? "Phrase":
      touchFilter() ? (touchFilter()->filterEnabled ? "Filter on":"Filter off"):"";
    return "";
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
    auto& inst=p.instruments[cInstrument];
    return inst.chip.sample.frameCount && inst.name[0] ? caption(inst.name):number("Sample  /  Instr %d",cInstrument);
  }
  if (r==3) return caption(touchInputName());
  if (r==10) return c ? "Preview":recording() ? "Stop":p.instruments[cInstrument].chip.sample.frameCount ? "New recording":"Record";
  if (r==11) return c ? "Use as Instrument":"Import Audio";
  if (r==12) return c ? "Load WAV":"New slot";
  if (r==13) {
    static const char* actions[]={"Inputs","Mic/USB","Source","Stop"};
    return actions[c];
  }
  return "";
}

bool focus(int r,int c) {
  auto v=page();
  if (!r) return c==(int)v-1;
  if (r==1) return (c==0 && selected(30)) || (c==2 && recording()) || (c==3 && loop) || (c==4 && tempo);
  int i=r-3;
  if (v==Page::mixer) return r==13 && c==mixBank/4;
  if (i<0 || i>=8) return false;
  if (v==Page::song) return songTop+i==*pSongRow && bank+c-1==*pSongTrack && c;
  if (v==Page::phrase) return stepTop+i==touchPhraseRow() && c==stepField+1;
  if (v==Page::instruments) return r<8 && instrumentTop+i==cInstrument;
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

void pollImport() {
  char name[128],root[PATH_LENGTH],path[PATH_LENGTH];
  if (!takeImportedWav(name,sizeof(name))) return;
  if (page()!=Page::sampler || recording() || fileGetDefaultDirectory(root,sizeof(root)) ||
      snprintf(path,sizeof(path),"%s/samples/%s",root,name)>=int(sizeof(path))) {
    screenMessage(MESSAGE_TIME,"Imported to samples");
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
  touchImportWav(path);
  touchInvalidate();
}

static void navigate(int tab) {
  silence();
  mixBank=0;
  if (recording()) return;
  if (focus(0,tab)) return;
  leaveSample();
  switch (tab) {
    case 0: screenSetup(&screenSong,0); break;
    case 1: openSong(*pSongRow,*pSongTrack); break;
    case 2: sampler(false); break;
    case 3: instrumentTop=std::min(int(cInstrument)/5*5,PROJECT_MAX_INSTRUMENTS-5); screenSetup(&screenInstrument,cInstrument); break;
    case 4: screenSetup(&screenMixer,0); break;
  }
}

static void transport(int c) {
  if (c==1) { silence(); press(31); return; }
  if (c==2) {
    silence();
    if (recording()) { press(16); return; }
    if (page()!=Page::sampler) { navigate(2); return; }
    if (!chipnomadState->project.instruments[cInstrument].chip.sample.frameCount && !strcmp(touchTakeLabel(),"Rec")) press(16);
    else screenMessage(MESSAGE_TIME,"Use New slot for another take");
    return;
  }
  if (c==0) {
    silence();
    if (selected(30)) return;
    const auto level=page()==Page::phrase ? ScreenPlaybackLevel::phrase : ScreenPlaybackLevel::song;
    if (level==ScreenPlaybackLevel::phrase) {
      if (!queueLinkAlignedStart(*pSongRow,*pChainRow,loop,level,*pSongTrack))
        chipnomadQueuePlaybackStartPhrase(chipnomadState,*pSongTrack,*pSongRow,*pChainRow,loop);
    } else if (!queueLinkAlignedStart(*pSongRow,0,loop))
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

void activate(int r,int c) {
  auto v=page();
  if (v==Page::detail || r<0 || r>=Surface::count || c<0 ||
      c>=Surface{1,1,v}.columnsAt(r) || !*cell(r,c)) return;
  auto& p=chipnomadState->project;
  int i=r-3;
  if (r==1) { transport(c); return; }
  if (recording() && (r!=10 || c)) return;
  silence();
  if (!r) { tempo=false; navigate(c); return; }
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
    if (v==Page::phrase) {
      if (c==2) phraseHistory(false);
      else press(32+c);
      return;
    }
    leaveSample();
    if (c==0) screenSetup(v==Page::song ? &screenProject : &screenSong,0);
    if (c==1) { inputTop=0; screenSetup(&screenAudioInput,0); }
    if (c==2) screenSetup(&screenSettings,0);
    return;
  }
  if (r==2) {
    if (v==Page::phrase && !c) stepTop=stepTop ? 0:8;
    return;
  }
  if (v==Page::song) {
    if (r<=10) {
      if (c) openSong(songTop+i,bank+c-1);
      else touchSelectSong(songTop+i,*pSongTrack);
    } else if (r==11) {
      if (c<2) scroll(c ? 8:-8);
      else bank=c==3 && p.tracksCount>4 ? 4:0;
    } else if (r==12) {
      const int keys[]={11,12,10,6};
      press(keys[c]);
    } else {
      const int x[]={7,17,12,21};
      screenSetup(&screenProject,0);
      screenApplyPending();
      screenTouchTap(x[c],projectRowY(0));
      command(keyEdit);
    }
    return;
  }
  if (v==Page::phrase) {
    if (r<=10) {
      stepField=std::max(0,c-1);
      touchSelectStep(stepTop+i,stepField);
      pickTop=cInstrument/7*7;
    } else if (r==13) {
      if (c==3) navigate(0);
      else { touchEditStep(c,0); appPublishProjectEdit(); }
    } else if (!stepField) press(pianoKey(r,c));
    else if (stepField==1) {
      if (r==11) pickTop=std::clamp(pickTop+(c?7:-7),0,(PROJECT_MAX_INSTRUMENTS-1)/7*7);
      else { cInstrument=pickTop+c; touchEditStep(4,cInstrument); appPublishProjectEdit(); }
    } else if (r==12 && (c==0 || c==6)) {
      auto vol=p.phrases[touchPhraseIndex()].rows[touchPhraseRow()].volume;
      touchEditStep(3,(vol==EMPTY_VALUE_16 ? 100:int(vol))+(c?1:-1));
      appPublishProjectEdit();
    }
    return;
  }
  if (v==Page::mixer) {
    if (r==13) mixBank=c*4;
    else if (r==11 || r==12) touchMixEdit(mixBank+c,r-6,CellEditAction::tap);
    appPublishProjectEdit();
    return;
  }
  if (v==Page::instruments) {
    if (r<8) {
      cInstrument=instrumentTop+i;
      screenSetup(&screenInstrument,cInstrument);
      screenApplyPending();
      if (c && p.instruments[cInstrument].type!=InstrumentType::none) listen();
    } else if (r==11) {
      if (c<2) scroll(c ? 5:-5);
      else if (c==2) detailed=currentScreen;
      else press(17);
    } else if (r==12) {
      if (p.instruments[cInstrument].type==InstrumentType::none) touchCreateSampler();
      else if (!c) listen();
      else if (c==2) navigate(1);
      else if (c==3 && touchFilter()) {
        auto* post=touchFilter();
        if (!post->filterCharacter) post->filterCharacter=1;
        post->filterEnabled=!post->filterEnabled;
        projectModified=1;
        appPublishProjectEdit();
      }
    }
    return;
  }
  if (v==Page::inputs) {
    if (i<8) screenTouchTap(28,4+inputTop+i);
    else if (!c) { inputTop=0; press(6); }
    else navigate(2);
    return;
  }
  if (r==10) {
    if (c) listen();
    else if (!recording() && p.instruments[cInstrument].chip.sample.frameCount) {
      leaveSample();
      sampler(true);
      screenMessage(MESSAGE_TIME,"Select input, then Record");
    } else transport(2);
  }
  if (r==11) {
    if (c) {
      if (!p.instruments[cInstrument].chip.sample.frameCount) screenMessage(MESSAGE_TIME,"Import or record first");
      else navigate(1);
    }
    else fileImportDocument("*/*","touch-wav");
  }
  if (r==12) {
    if (c) press(18);
    else { leaveSample(); sampler(true); }
  }
  if (r==13) {
    const int keys[]={7,17,15,31};
    press(keys[c]);
  }
}

int slider(int r,int c) {
  auto& p=chipnomadState->project;
  auto v=page();
  if (v==Page::mixer && mixBank+c<p.tracksCount) {
    if (r==3) return p.trackVolume[mixBank+c];
    if (r==10) return p.trackPan[mixBank+c];
  }
  if (v==Page::phrase && stepField==2 && r==11) {
    int vol=p.phrases[touchPhraseIndex()].rows[touchPhraseRow()].volume;
    return vol>127 ? 200 : vol*255/127;
  }
  if (v==Page::instruments) {
    auto& inst=p.instruments[cInstrument];
    if (inst.type==InstrumentType::none) return -1;
    if (r==8) return inst.volume;
    if (r==9 && inst.type==InstrumentType::Sample) return (inst.chip.sample.pitch+48)*255/96;
    if (r==10 && touchFilter()) return filterControlFromCutoff(touchFilter()->filterCutoffHz);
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
  if (v==Page::detail || recording()) return false;
  Surface grid{w,h,v};
  int r=(id-100)/8,c=(id-100)%8;
  auto& p=chipnomadState->project;
  if (v==Page::mixer && r>=4 && r<=9 && mixBank+c<p.tracksCount) {
    p.trackVolume[mixBank+c]=100-scale(y-grid.y(4),grid.y(10)-grid.y(4),100);
  } else if (v==Page::mixer && r==10 && mixBank+c<p.tracksCount) {
    int pan=scale(x-grid.x(r,c),grid.x(r,c+1)-grid.x(r,c),255);
    p.trackPan[mixBank+c]=abs(pan-128)<9 ? 128:pan;
  } else if (v==Page::phrase && stepField==2 && r==11) {
    if (finish) { touchEditStep(3,scale(x,w,127)); appPublishProjectEdit(); touchInvalidate(); }
    return true;
  } else if (v==Page::instruments && slider(r,c)>=0) {
    auto& inst=p.instruments[cInstrument];
    int value=scale(x,w,255);
    if (r==8) inst.volume=value;
    if (r==9) inst.chip.sample.pitch=scale(x,w,96)-48;
    if (r==10) touchFilter()->filterCutoffHz=filterCutoffFromControl(value);
  } else if (v==Page::sampler && r>=4 && r<10) {
    auto& sample=p.instruments[cInstrument].chip.sample;
    if (!sample.frameCount || sample.start>=sample.end) return true;
    static int handle=-1;
    if (handle<0) handle=scale(startX,w,255)>(sample.start+sample.end)/2;
    int pos=scale(x,w,255);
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
