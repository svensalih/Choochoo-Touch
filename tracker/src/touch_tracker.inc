// Included in namespace touch. Song stays the backing screen for the chain list:
// it keeps the same song cursor in classic and pattern projects.
static int chainId() { return chipnomadState->project.song[*pSongRow][*pSongTrack]; }
static int barCount() {
  auto& p=chipnomadState->project;
  if (chainId()>=PROJECT_MAX_CHAINS) return 0;
  if (p.viewMode==ViewMode::simplified) return std::min(16,int(p.patterns[chainId()].length));
  return 16;
}

static int selectedRow(Page v) {
  return v==Page::song ? *pSongRow:v==Page::chain ? *pChainRow:touchPhraseRow();
}

static bool trackerFocus(Page v,int r,int c) {
  if (!r) return c==(v==Page::song ? 0:v==Page::chain ? 1:2);
  if (r==14) return (!c && selected(30)) || (c==2 && tools==Dock::menu);
  if (r>=11 && tools==Dock::menu) return r==12 && c==1 && loop;
  if (r<3 || r>10 || !c) return false;
  if (v==Page::song) return songTop+r-3==*pSongRow && bank+c-1==*pSongTrack;
  if (v==Page::chain) return chainTop+r-3==*pChainRow && c==chainField+1;
  return stepTop+r-3==touchPhraseRow() && c==stepField+1;
}

static bool referenceField(Page v) {
  return v==Page::song || (v==Page::chain && !chainField);
}

static const char* trackerCell(Page v,int r,int c) {
  auto& p=chipnomadState->project;
  int ref=chainId();
  if (!r) {
    static const char* tabs[]={"Song","Chain","Phrase"};
    return tabs[c];
  }
  if (r==1) {
    static char line[64];
    if (tools==Dock::bpm) return number("Tempo   %d BPM",int(p.tickRate*2.5f+.5f));
    if (tools==Dock::numeric) {
      const char* field=v==Page::song ? "Chain":v==Page::chain ? (chainField ? "Transpose":"Phrase"):
        stepField==1 ? "Instrument":"Volume";
      snprintf(line,sizeof(line),"Row %d    %s    %d",editRow+1,field,draft);
    } else if (v==Page::song)
      snprintf(line,sizeof(line),"Track %d    Row %d    %d BPM",*pSongTrack+1,*pSongRow+1,int(p.tickRate*2.5f+.5f));
    else if (v==Page::chain)
      snprintf(line,sizeof(line),"Track %d    Row %d    Chain %d",*pSongTrack+1,*pSongRow+1,ref);
    else snprintf(line,sizeof(line),"Tr %d   Chain %d   Phrase %d",*pSongTrack+1,ref,touchPhraseIndex());
    return line;
  }
  if (r==14) return c==0 ? "Play":c==1 ? "Stop":tools==Dock::menu ? "Close":"Menu";
  if (r>=11 && tools==Dock::menu) {
    const char* entries[]={"Sample","Instr","Mixer","Project","Record",loop ? "Loop on":"Loop off","BPM","More",
      "Undo","Redo","Settings","Files"};
    return entries[(r-11)*4+c];
  }
  if (r==13) {
    if (tools==Dock::piano) return !c ? "Oct -":c==1 ? "Oct +":"Done";
    if (v==Page::song) return !c ? "Rows -":c==1 ? "Rows +":p.tracksCount<=4 ? "":bank ? "Tr 1-4":"Tr 5-8";
    return !c ? "1-8":c==1 ? "9-16":"Undo";
  }
  if (r>=11) {
    if (tools==Dock::step) {
      static const char* edits[]={"Copy","Paste","Delete","Undo","Redo","Done"};
      return edits[(r-11)*3+c];
    }
    if (tools==Dock::bpm) {
      static const char* choices[]={"-5","-1","+1","+5","","","", "Done"};
      return choices[(r-11)*4+c];
    }
    if (tools==Dock::piano) return label(pianoKey(r,c));
    if (r==11) {
      if (c==2) return number("%d",draft);
      return c==0 ? "-10":c==1 ? "<":c==3 ? ">":"+10";
    }
    if (c) return c==1 ? "Cancel":"OK";
    if (referenceField(v) && (v==Page::song ? ref:barValue(p,ref,*pChainRow))==EMPTY_VALUE_16) return "New";
    return v==Page::chain && chainField ? "Reset":"Clear";
  }
  if (r==2) {
    if (v==Page::song) return !c ? "Row":bank+c<=p.tracksCount ? number("Tr %d",bank+c):"";
    if (v==Page::chain) return !c ? "Row":c==1 ? "Phrase":"Transp";
    static const char* heads[]={"Step","Note","Instr","Volume"};
    return heads[c];
  }
  int row=r-3+(v==Page::song ? songTop:v==Page::chain ? chainTop:stepTop);
  if (v==Page::chain && row>=barCount()) return "";
  int track=v==Page::song && c ? bank+c-1:*pSongTrack;
  if (track>=p.tracksCount) return "";
  auto& play=chipnomadGetPlaybackStatus(chipnomadState)->tracks[track];
  bool active=play.mode!=PlaybackMode::stopped && play.mode!=PlaybackMode::none &&
    play.songRow==(v==Page::song ? row:*pSongRow);
  if (v!=Page::song) active=active && play.chainRow==(v==Page::chain ? row:*pChainRow);
  if (v==Page::phrase) active=active && play.phraseRow==row;
  if (!c) return number(active ? "> %02d":"%02d",row+1);
  if (v==Page::song) {
    int id=p.song[row][track];
    const bool marked=p.songHighlight[row][track];
    if (id==EMPTY_VALUE_16) return marked ? "* --":"--";
    return number(active ? "> %02d":marked ? "* %02d":"%02d",id);
  }
  if (v==Page::chain) {
    int id=barValue(p,ref,row,c==2);
    return id==EMPTY_VALUE_16 ? "--":number(c==2 ? "%+d":"%02d",id);
  }
  auto& step=p.phrases[touchPhraseIndex()].rows[row];
  if (c==1) return step.note==EMPTY_VALUE_8 ? "---":caption(noteName(&p,step.note));
  if (c==2) return step.instrument==EMPTY_VALUE_8 ? "--":number("%02d",step.instrument);
  return step.volume==EMPTY_VALUE_16 ? "--":number("%d",step.volume);
}

static void switchLevel(Page v,int tab) {
  tools=Dock::closed;
  auto& p=chipnomadState->project;
  if (!tab) {
    chainView=false;
    screenSetup(&screenSong,0);
    return;
  }
  if (!barCount()) { screenMessage(MESSAGE_TIME,"Select a Song cell and New"); return; }
  if (*pChainRow<0 || *pChainRow>=barCount()) *pChainRow=0;
  if (tab==1) {
    chainView=true;
    chainTop=*pChainRow/8*8;
    screenSetup(&screenSong,0);
    return;
  }
  if (v==Page::phrase) return;
  if (canonicalSimplifiedActive && p.viewMode==ViewMode::classic &&
      *pChainRow>=grooveboxTrackLength(&p,*pSongRow,*pSongTrack) &&
      barValue(p,chainId(),*pChainRow)<PROJECT_MAX_PHRASES) {
    screenMessage(MESSAGE_TIME,"Fill earlier chain rows first");
    return;
  }
  if (barValue(p,chainId(),*pChainRow)>=PROJECT_MAX_PHRASES) {
    chainView=true;
    screenSetup(&screenSong,0);
    screenMessage(MESSAGE_TIME,"Select a Phrase cell and New");
    return;
  }
  chainView=false;
  stepTop=stepField=0;
  screenSetup(&screenPhrase,-1);
  screenApplyPending();
  if (currentScreen==&screenPhrase) touchSelectStep(0,0);
}

static void saveCell(Page v,bool alternate) {
  auto& p=chipnomadState->project;
  if (editorPage!=v || editTrack!=*pSongTrack || editRow!=selectedRow(v) || editRef!=chainId()) {
    tools=Dock::closed;
    screenMessage(MESSAGE_TIME,"Select the cell again");
    return;
  }
  int value=draft;
  if (alternate) {
    bool create=referenceField(v) && (v==Page::song ? editRef:barValue(p,editRef,editRow))==EMPTY_VALUE_16;
    if (create) {
      value=v==Page::chain ? findEmptyPhraseForTrack(&p,editTrack):
        p.viewMode==ViewMode::simplified ? findEmptyPatternForTrack(&p,editTrack):findEmptyChainForTrack(&p,editTrack);
      if (value==EMPTY_VALUE_16) { screenMessage(MESSAGE_TIME_ERROR,"No free slot"); return; }
    } else value=v==Page::chain && chainField ? 0:EMPTY_VALUE_16;
  }
  if (v==Page::song) {
    if (!touchAssignSong(editRow,editTrack,value)) return;
    if (editRef!=value) *pChainRow=chainTop=chainField=0;
  } else if (v==Page::chain) {
    if (!writeBar(p,editRef,editRow,chainField,value)) return;
    currentScreen->fullRedraw();
  } else {
    if (stepField==1 && value==EMPTY_VALUE_16) value=EMPTY_VALUE_8;
    touchEditStep(stepField==1 ? 4:3,value);
    if (stepField==1 && value<PROJECT_MAX_INSTRUMENTS) cInstrument=value;
  }
  projectModified=1;
  appPublishProjectEdit();
  tools=Dock::closed;
}

static void trackerTap(Page v,int r,int c) {
  auto& p=chipnomadState->project;
  if (r==0) { switchLevel(v,c); return; }
  if (r==1 || r==2) return;
  if (r==14) {
    if (c==2) tools=tools==Dock::menu ? Dock::closed:Dock::menu;
    else transport(c);
    return;
  }
  if (r>=11 && tools==Dock::menu) {
    tools=Dock::closed;
    int action=(r-11)*4+c;
    if (action<3) navigate(action+2);
    else if (action==3) screenSetup(&screenProject,0);
    else if (action==4) transport(2);
    else if (action==5) transport(3);
    else if (action==6) tools=Dock::bpm;
    else if (action==7) {
      if (v==Page::chain && p.viewMode==ViewMode::classic && !canonicalSimplifiedActive) {
        screenSetup(&screenChain,-1);
        screenApplyPending();
      }
      detailed=currentScreen;
      currentScreen->fullRedraw();
    } else if (action<10) {
      if (v==Page::phrase) phraseHistory(action==9);
      else press(action==8 ? 11:12);
    } else if (action==10) screenSetup(&screenSettings,0);
    else screenSetup(&screenManage,0);
    return;
  }
  if (r==13) {
    if (tools==Dock::piano) {
      if (c==2) tools=Dock::closed;
      else press(32+c);
      return;
    }
    tools=Dock::closed;
    if (v==Page::song) {
      if (c==2) bank=bank ? 0:4;
      else scroll(c ? 8:-8);
    } else if (c==2) {
      if (v==Page::phrase) phraseHistory(false);
      else press(11);
    } else if (v==Page::chain) chainTop=c*8;
    else stepTop=c*8;
    return;
  }
  if (r>=11) {
    if (tools==Dock::step) {
      tools=Dock::closed;
      if (r==11) { touchEditStep(c,0); appPublishProjectEdit(); }
      else if (c<2) phraseHistory(c==1);
      return;
    }
    if (tools==Dock::bpm) {
      if (r==12) { tools=Dock::closed; return; }
      if (appSettings.clockSource!=ClockSource::internal) { screenMessage(MESSAGE_TIME,"External clock"); return; }
      static const int changes[]={-5,-1,1,5};
      int bpm=std::clamp(int(p.tickRate*2.5f+.5f)+changes[c],3,500);
      p.tickRate=bpm*.4f;
      projectModified=1;
      appPublishProjectEdit();
    } else if (tools==Dock::piano) press(pianoKey(r,c));
    else if (tools==Dock::numeric) {
      if (r==12) {
        if (c==1) tools=Dock::closed;
        else saveCell(v,c==0);
      } else {
        static const int delta[]={-10,-1,0,1,10};
        int hi=v==Page::song ? PROJECT_MAX_CHAINS-1:v==Page::chain ?
          (chainField ? 127:PROJECT_MAX_PHRASES-1):stepField==1 ? PROJECT_MAX_INSTRUMENTS-1:127;
        draft=std::clamp(draft+delta[c],v==Page::chain && chainField ? -128:0,hi);
      }
    }
    return;
  }
  int row=r-3+(v==Page::song ? songTop:v==Page::chain ? chainTop:stepTop);
  if (v==Page::song) {
    int track=c ? bank+c-1:*pSongTrack;
    if (track!=*pSongTrack || row!=*pSongRow) *pChainRow=chainTop=chainField=0;
    touchSelectSong(row,track);
    draft=chainId();
  } else if (v==Page::chain) {
    *pChainRow=row;
    chainField=c==2;
    draft=barValue(p,chainId(),row,chainField);
  } else {
    stepField=std::max(0,c-1);
    touchSelectStep(row,stepField);
    auto& step=p.phrases[touchPhraseIndex()].rows[row];
    draft=stepField==1 ? (step.instrument==EMPTY_VALUE_8 ? cInstrument:step.instrument):
      (step.volume==EMPTY_VALUE_16 ? 100:step.volume);
  }
  if (draft==EMPTY_VALUE_16) draft=0;
  editRow=row;
  editTrack=*pSongTrack;
  editRef=chainId();
  editorPage=v;
  tools=!c ? (v==Page::phrase ? Dock::step:Dock::closed):v==Page::phrase && !stepField ? Dock::piano:Dock::numeric;
}
