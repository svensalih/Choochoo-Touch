// The same page and row definitions drive rendering and hit testing.
#include "touch_song.h"
int touchPhraseIndex();
int touchPhraseRow();
void touchSelectStep(int,int);
void touchSelectSong(int,int);
void touchMixEdit(int,int,CellEditAction);
const char* touchInputName();

namespace touch {
static int songTop, bank, stepTop, instrumentTop, inputTop, mixTrack, mixField, stepField;
static bool loop = true;
static bool tempo;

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
    case Page::instruments: instrumentTop=std::clamp(instrumentTop+delta,0,PROJECT_MAX_INSTRUMENTS-8); break;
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
    static const char* footer[]={"Project","Inputs","Settings","More"};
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
    if (stepField==0) return label(5+(r-11)*5+c);
    static const char* values[]={"- big","-1","+1","+ big","Note","Instr","Volume","Clear",
      "1-8","9-16","Undo","Redo"};
    return values[(r-11)*4+c];
  }
  if (v==Page::mixer) {
    if (r==2) {
      static const char* heads[]={"Track","Level","Pan","Mute","Solo"};
      return heads[c];
    }
    if (r<=10) {
      if (i>=p.tracksCount) return "";
      if (c==0) return number("%d",i+1);
      if (c==1) return number("%d%%",p.trackVolume[i]);
      if (c==2) return p.trackPan[i]==128 ? "C" : number("%+d",p.trackPan[i]-128);
      if (c==3) return audioManager.trackStates[i]==TRACK_MUTED ? "[M]" : "M";
      return audioManager.trackStates[i]==TRACK_SOLO ? "[S]" : "S";
    }
    static const char* values[]={"- big","-1","+1","+ big"};
    return r==11 ? values[c] : "";
  }
  if (v==Page::instruments) {
    if (r==2) return number("Instrument %d",cInstrument);
    if (r<=10) {
      const auto& inst=p.instruments[instrumentTop+i];
      if (!c) return number("Instr %d",instrumentTop+i);
      return inst.type==InstrumentType::none ? "Empty" : caption(inst.name[0] ?
        inst.name : getInstrumentDefinition(inst.type)->uiName);
    }
    static const char* tools[]={"Slots -","Slots +","Edit","Pool"};
    return r==11 ? tools[c] : "";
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
  if (r==2) return number("Sample  /  Instr %d",cInstrument);
  if (r==3) return caption(touchInputName());
  if (r==10) return caption(touchTakeLabel());
  if (r==11) {
    static const char* actions[]={"Inputs","Mic/USB","Source","Load WAV"};
    return actions[c];
  }
  if (r==12 && c==0) return "New slot";
  return "";
}

bool focus(int r,int c) {
  auto v=page();
  if (!r) return c==(int)v-1;
  if (r==1) return (c==0 && selected(30)) || (c==2 && recording()) || (c==3 && loop) || (c==4 && tempo);
  int i=r-3;
  if (i<0 || i>=8) return false;
  if (v==Page::song) return songTop+i==*pSongRow && bank+c-1==*pSongTrack && c;
  if (v==Page::phrase) return stepTop+i==touchPhraseRow() && c==stepField+1;
  if (v==Page::instruments) return instrumentTop+i==cInstrument;
  if (v==Page::inputs) return inputTop+i==audioInputManager.armedDeviceIndex(0);
  if (v==Page::mixer) return i==mixTrack && c==(mixField ? 2 : 1);
  return v==Page::sampler && r==10;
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

static void navigate(int tab) {
  if (recording()) return;
  if (focus(0,tab)) return;
  leaveSample();
  switch (tab) {
    case 0: screenSetup(&screenSong,0); break;
    case 1: openSong(*pSongRow,*pSongTrack); break;
    case 2: sampler(false); break;
    case 3: instrumentTop=cInstrument/8*8; screenSetup(&screenInstrument,cInstrument); break;
    case 4: screenSetup(&screenMixer,0); break;
  }
}

static void transport(int c) {
  if (c==1) { press(31); return; }
  if (c==2) {
    if (recording()) { press(16); return; }
    if (page()!=Page::sampler) { navigate(2); return; }
    if (!strcmp(touchTakeLabel(),"Rec")) press(16);
    else screenMessage(MESSAGE_TIME,"Use New slot for another take");
    return;
  }
  if (c==0) {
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
  if (recording() && r!=10) return;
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
    if (c==0) screenSetup(&screenProject,0);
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
    } else if (!stepField) press(5+(r-11)*5+c);
    else if (r==11) {
      const int keys[]={keyDown,keyLeft,keyRight,keyUp};
      command(keyEdit|keys[c]);
    } else if (r==12) {
      if (c==3) command(keyEdit|keyOpt);
      else { stepField=c; touchSelectStep(touchPhraseRow(),c); }
    } else if (c<2) stepTop=c*8;
    else phraseHistory(c==3);
    return;
  }
  if (v==Page::mixer) {
    if (i<8) {
      mixTrack=i;
      if (c<=2) mixField=c==2 ? 4:0;
      else touchMixEdit(i,c+2,CellEditAction::tap);
    } else if (r==11) {
      const CellEditAction actions[]={CellEditAction::decreaseBig,CellEditAction::decrease,
        CellEditAction::increase,CellEditAction::increaseBig};
      touchMixEdit(mixTrack,mixField,actions[c]);
    }
    appPublishProjectEdit();
    return;
  }
  if (v==Page::instruments) {
    if (i<8) {
      screenSetup(&screenInstrument,instrumentTop+i);
      if (c) detailed=&screenInstrument;
    } else if (c<2) scroll(c ? 8:-8);
    else if (c==2) detailed=currentScreen;
    else press(17);
    return;
  }
  if (v==Page::inputs) {
    if (i<8) screenTouchTap(28,4+inputTop+i);
    else if (!c) { inputTop=0; press(6); }
    else navigate(2);
    return;
  }
  if (r==10) press(16);
  if (r==11) {
    const int keys[]={7,17,15,18};
    press(keys[c]);
  }
  if (r==12) { leaveSample(); sampler(true); }
}
}
