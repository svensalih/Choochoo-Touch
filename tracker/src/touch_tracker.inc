// Included in namespace touch. Song stays the backing screen for the chain list:
// it keeps the same song cursor in classic and pattern projects.
int phraseTop() { return stepTop; }
static int chainId() { return chipnomadState->project.song[*pSongRow][*pSongTrack]; }
static int barCount() {
  auto& p=chipnomadState->project;
  if (chainId()>=PROJECT_MAX_CHAINS) return 0;
  if (p.viewMode==ViewMode::simplified) return std::min(16,int(p.patterns[chainId()].length));
  return 16;
}

// Cached only for the current editing session. Reconstruct from the arrangement
// after loading, without changing the original project's binary layout.
static int soundFor(int t) {
  auto& p=chipnomadState->project;
  auto valid=[&](int i) { return i>=0 && i<PROJECT_MAX_INSTRUMENTS &&
    p.instruments[i].type!=InstrumentType::none; };
  int& sound=trackSound[t];
  if (valid(sound)) return sound;
  for (int i=0;i<PROJECT_MAX_LENGTH;++i) {
    int ref=p.song[(*pSongRow+i)%PROJECT_MAX_LENGTH][t];
    if (ref>=PROJECT_MAX_CHAINS) continue;
    int count=p.viewMode==ViewMode::simplified ? std::min(16,int(p.patterns[ref].length)):16;
    for (int b=0;b<count;++b) {
      int id=barValue(p,ref,b);
      if (id>=PROJECT_MAX_PHRASES) continue;
      for (auto& s:p.phrases[id].rows)
        if (valid(s.instrument)) return sound=s.instrument;
    }
  }
  return sound=-1;
}

static const char* trackLabel(int t) {
  auto& p=chipnomadState->project;
  if (t<0 || t>=p.tracksCount) return "";
  int id=soundFor(t);
  static char text[24];
  const char* prefix=audioManager.trackStates[t]==TRACK_MUTED ? "M ":
    audioManager.trackStates[t]==TRACK_SOLO ? "S ":"";
  if (id<0) snprintf(text,sizeof(text),"%sT%d",prefix,t+1);
  else {
    auto& inst=p.instruments[id];
    const char* name=inst.name[0] ? inst.name:getInstrumentDefinition(inst.type)->uiName;
    snprintf(text,sizeof(text),"%sT%d %.5s",prefix,t+1,name);
  }
  return caption(text);
}

static void restoreSound(int t) {
  auto& p=chipnomadState->project;
  int sound=soundFor(t);
  if (sound<0) {
    // An unused track can start immediately with the last selected sound.
    if (cInstrument<PROJECT_MAX_INSTRUMENTS && p.instruments[cInstrument].type!=InstrumentType::none) return;
    sound=0;
    while (sound<PROJECT_MAX_INSTRUMENTS-1 && p.instruments[sound].type!=InstrumentType::none) ++sound;
  }
  cInstrument=sound;
}

static void selectTrack(Page v,int t) {
  auto& p=chipnomadState->project;
  if (t<0 || t>=p.tracksCount) return;
  int row=*pSongRow,step=v==Page::phrase ? touchPhraseRow():0;
  auto dest=openCell(&p,row,t);
  int ref=p.song[row][t];
  if (ref>=PROJECT_MAX_CHAINS) { screenMessage(MESSAGE_TIME_ERROR,"No free track slot"); return; }
  int bar=*pChainRow;
  if (bar<0 || bar>=16 || (p.viewMode==ViewMode::simplified && bar>=p.patterns[ref].length) ||
      barValue(p,ref,bar)>=PROJECT_MAX_PHRASES) bar=std::max(0,dest.bar);
  touchSelectSong(row,t);
  bank=t/4*4;
  *pChainRow=bar;
  chainTop=bar>=8 ? 7:0;
  tools=Dock::closed;
  if (dest.created) { projectModified=1; appPublishProjectEdit(); }
  restoreSound(t);
  chainView=v==Page::chain || dest.bar<0;
  screenSetup(chainView ? &screenSong:&screenPhrase,chainView ? 0:-2);
  screenApplyPending();
  if (currentScreen==&screenPhrase && touchPhraseIndex()>=0) {
    stepTop=phraseOffset(std::clamp(stepTop,step-8,step),tools);
    touchSelectStep(step,stepField);
  }
}

static void chooseSongTrack(int t) {
  if (t==*pSongTrack || t<0 || t>=chipnomadState->project.tracksCount) return;
  // Only move the cursor. openCell would write to an empty destination.
  touchSelectSong(*pSongRow,t);
  *pChainRow=chainTop=chainField=0;
  restoreSound(t);
  touchInvalidate();
}
void dragSong(int distance,int width) {
  const auto& p=chipnomadState->project;
  songSlide=std::clamp(distance,bank+4<p.tracksCount ? -(width-width/5):0,bank ? width-width/5:0);
  touchInvalidate();
}
void swipeTracks(Page v,int direction) {
  if (!direction || page()!=v || tools!=Dock::closed) return;
  if (v==Page::song) {
    chooseSongTrack(adjacentSongTrack(*pSongTrack,chipnomadState->project.tracksCount,direction));
    return;
  }
  if (v!=Page::chain) return;
  auto& p=chipnomadState->project;
  // Browsing must never allocate a chain. Explicit choices retain New behavior.
  for (int t=*pSongTrack+direction;t>=0 && t<p.tracksCount;t+=direction) {
    if (p.song[*pSongRow][t]>=PROJECT_MAX_CHAINS) continue;
    selectTrack(Page::chain,t);
    touchInvalidate();
    return;
  }
  screenMessage(MESSAGE_TIME,"No more chains on this row");
}

static int selectedRow(Page v) {
  return v==Page::song ? *pSongRow:v==Page::chain ? *pChainRow:touchPhraseRow();
}

static int phraseChops();
static int chopKey(int,int);
static bool trackerFocus(Page v,int r,int c) {
  if (v==Page::phrase && tools==Dock::chops && (r==11 || r==12) && phraseChops()) {
    auto& row=chipnomadState->project.phrases[touchPhraseIndex()].rows[touchPhraseRow()];
    return chosenChop(row,phraseChops())==chopKey(r,c);
  }
  if (v==Page::phrase && tools==Dock::selection && gridRow(v,tools,r))
    return (batch.mask&(1u<<phraseStep(stepTop,r)))!=0;
  if (v==Page::phrase && r==1 && notePicker(tools) && touchPhraseIndex()>=0)
    return 1+std::clamp(int(chipnomadState->project.phrases[touchPhraseIndex()].rows[touchPhraseRow()].timing),-1,1)==c;
  if (trackRow(v,tools,r)) return trackAt(v,r,c)==*pSongTrack;
  if (r==14) return (!c && selected(30)) || (c==2 && tools==Dock::menu);
  if (r>=11 && tools==Dock::menu) return r==12 && c==1 && loop;
  if (v==Page::song && r==2 && c) return songTrack(bank,c)==*pSongTrack;
  if (!gridRow(v,tools,r) || !c) return false;
  if (v==Page::song) return songTop+r-3==*pSongRow && songTrack(bank,c)==*pSongTrack;
  if (v==Page::chain) return chainTop+r-3==*pChainRow && c==chainField+1;
  return phraseStep(stepTop,r)==touchPhraseRow() && c==stepField+1;
}

static bool referenceField(Page v) {
  return v==Page::song || (v==Page::chain && !chainField);
}

static bool appendTarget(int row) {
  auto& p=chipnomadState->project;
  int ref=chainId();
  return phraseCopy.ready && p.viewMode==ViewMode::simplified && ref<PROJECT_MAX_PATTERNS &&
    row<16 && row==barCount() && barValue(p,ref,row)==EMPTY_VALUE_16 && !barValue(p,ref,row,true);
}

static int chopPage=0;
static int phraseChops() {
  int phrase=touchPhraseIndex();
  if (phrase<0) return 0;
  auto& p=chipnomadState->project;
  int id=p.phrases[phrase].rows[touchPhraseRow()].instrument;
  if (id>=PROJECT_MAX_INSTRUMENTS) id=cInstrument;
  if (id>=PROJECT_MAX_INSTRUMENTS || p.instruments[id].type!=InstrumentType::Sample) return 0;
  return sampleDecodeSliceCount(p.instruments[id].chip.sample.slice);
}
static int chopNumber=0;
static void openNotePicker() {
  stepTop=std::max(stepTop,touchPhraseRow()-7);
  chopPickerCount=phraseChops();
  tools=chopPickerCount ? Dock::chops:Dock::piano;
  if (chopPickerCount)
    chopPage=chosenChop(chipnomadState->project.phrases[touchPhraseIndex()].rows[touchPhraseRow()],chopPickerCount)/12;
}
static int chopKey(int r,int c) { return chopIndex(chopPage,r,c,chopPickerCount); }

static const char* trackerCell(Page v,int r,int c) {
  if (v==Page::phrase && tools==Dock::step && r==13 && c==2) return "Humanize 16";
  if (v==Page::phrase && tools==Dock::chopNumber) {
    if (r==1) {
      static char text[32];
      snprintf(text,sizeof(text),"Chop 1-%d     %d",chopPickerCount,chopNumber);
      return text;
    }
    if (r==11 || r==12) return number("%d",chopDigit(r,c));
    if (r==13) return !c ? "Erase":c==1 ? "Cancel":"Set";
  }
  if (v==Page::phrase && tools==Dock::chops && r>=11 && r<=13) {
    if (r==13) {
      if (!c) return chopPage ? "Prev":"";
      if (c==2) return 12*(chopPage+1)<chopPickerCount ? "Next":"";
      if (c==3) return "Done";
      static char range[20];
      snprintf(range,sizeof(range),"%d-%d",12*chopPage+1,std::min(12*(chopPage+1),chopPickerCount));
      return range;
    }
    int index=chopKey(r,c);
    if (index>=chopPickerCount) return "";
    static char key[24];
    auto& p=chipnomadState->project;
    if (index<p.pitchTable.length) snprintf(key,sizeof(key),"%d/%s",index+1,noteName(&p,index));
    else snprintf(key,sizeof(key),"%d",index+1);
    return key;
  }
  if (v==Page::phrase && r==1 && tools==Dock::step) return "Select steps";
  if (v==Page::phrase && tools==Dock::selection) {
    if (r==1) return c ? "All":number("Selected %d  /  Tap rows",batch.count());
    if (r==12 || r==13) {
      static const char* items[]={"Timing","Humanize","Swing","Autofill","EQ","Done"};
      if (r==12 && c==1) return number("Humanize %d",batch.count());
      return items[(r-12)*3+c];
    }
    if (gridRow(v,tools,r) && !c && (batch.mask&(1u<<phraseStep(stepTop,r))))
      return number("*%02d",phraseStep(stepTop,r)+1);
  }
  if (trackRow(v,tools,r)) return trackLabel(trackAt(v,r,c));
  auto& p=chipnomadState->project;
  int ref=chainId();
  if (r==1) {
    static char line[64];
    if (v==Page::phrase && notePicker(tools)) {
      if (c!=1) return !c ? "Earlier":"Later";
      if (touchPhraseIndex()<0) return "Timing";
      int ticks=p.phrases[touchPhraseIndex()].rows[touchPhraseRow()].timing;
      if (!ticks) return "Timing 0";
      bool half=abs(ticks)==3 && p.grooves[0].speed[0]==6 && p.grooves[0].speed[1]==6 &&
                p.grooves[0].speed[2]==EMPTY_VALUE_8;
      return number(half ? "%+d (1/2)":"%+d ticks",ticks);
    }
    if (tools==Dock::numeric) {
      const char* field=v==Page::song ? "Chain":v==Page::chain ? (chainField ? "Transpose":"Phrase"):
        stepField==1 ? "Instrument":"Volume";
      snprintf(line,sizeof(line),"Row %d    %s    %d",editRow+1,field,draft);
    } else if (v==Page::song) {
      if (c) return "Save";
      snprintf(line,sizeof(line),"%.13s%s  T%d  Row %d",appSettings.projectFilename[0]?appSettings.projectFilename:"Untitled",
               projectModified?"*":"",*pSongTrack+1,*pSongRow+1);
    } else if (v==Page::chain)
      snprintf(line,sizeof(line),"Track %d    Row %d    Chain %d",*pSongTrack+1,*pSongRow+1,ref);
    else if (tools==Dock::closed && p.instruments[cInstrument].type==InstrumentType::Sample)
      snprintf(line,sizeof(line),"T%d  Ch %d  Ph %d   Sample %02d",*pSongTrack+1,ref,touchPhraseIndex(),cInstrument);
    else snprintf(line,sizeof(line),"Tr %d   Chain %d   Phrase %d",*pSongTrack+1,ref,touchPhraseIndex());
    return line;
  }
  if (r==14) return c==0 ? "Play":c==1 ? "Stop":tools==Dock::menu ? "Close":"Menu";
  if (r>=11 && tools==Dock::menu) {
    const char* entries[]={projectModified?"Save *":"Save","Save As","Recent","Project","Record",loop ? "Loop on":"Loop off","BPM","More",
      editHistoryCanUndo()?"Undo":"",editHistoryCanRedo()?"Redo":"","Settings","Files"};
    return entries[(r-11)*4+c];
  }
  if (r==13 && v==Page::chain && tools==Dock::tracks) return c==1 ? "Done":"";
  if (r==13 && tools!=Dock::closed) {
    if (v==Page::chain && tools==Dock::chains && c==2) return editHistoryCanRedo() ? "Redo":"";
    if (tools==Dock::piano) return !c ? "Oct -":c==1 ? "Oct +":"Done";
    return "";
  }
  if (r>=3+visibleRows(v,tools)) {
    if (tools==Dock::chains) {
      const char* items[]={"Copy","Paste","Duplicate",v==Page::chain ? "Delete":"Mark",editHistoryCanUndo()?"Undo":"","Done"};
      return items[(r-11)*3+c];
    }
    if (tools==Dock::step) {
      const char* edits[]={"Copy","Paste","Delete",editHistoryCanUndo()?"Undo":"",editHistoryCanRedo()?"Redo":"","Done"};
      return edits[(r-11)*3+c];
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
    if (v==Page::song) return !c ? "Row":trackLabel(songTrack(bank,c));
    if (v==Page::chain) return !c ? "Row":c==1 ? "Phrase":"Transp";
    if (c>=4) return number("FX %d",c-3);
    static const char* heads[]={"FX +","Note","Instr","Volume"};
    if (!c && effectColumns==3) return "Hide";
    if (c==1 && tools==Dock::chops) return "Chop";
    if (c==2 && effectColumns>=2) return "Ins";
    if (c==3 && effectColumns) return "Vol";
    return heads[c];
  }
  int row=v==Page::phrase ? phraseStep(stepTop,r):r-3+(v==Page::song ? songTop:chainTop);
  if (v==Page::chain && row>=barCount()) return c==1 && appendTarget(row) ? "Paste":"";
  int track=v==Page::song && c ? songTrack(bank,c):*pSongTrack;
  if (track>=p.tracksCount) return "";
  auto& play=chipnomadGetPlaybackStatus(chipnomadState)->tracks[track];
  bool active=play.mode!=PlaybackMode::stopped && play.mode!=PlaybackMode::none &&
    play.songRow==(v==Page::song ? row:*pSongRow);
  if (v!=Page::song) active=active && play.chainRow==(v==Page::chain ? row:*pChainRow);
  if (v==Page::phrase) active=active && play.phraseRow==row;
  if (!c && v==Page::phrase && touchPhraseIndex()>=0) {
    auto offset=p.phrases[touchPhraseIndex()].rows[row].timing;
    if (offset<0) return number(active ? ">%02d-":"%02d-",row+1);
    if (offset>0) return number(active ? ">%02d+":"%02d+",row+1);
  }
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
  if (c>=4 && c<7) {
    auto cell=step.fx[c-4];
    if (cell.command>=fxTotalCount) return "---";
    static char label[16];
    snprintf(label,sizeof(label),"%s %d",fxNames[cell.command].name,EffectEditor::display(cell));
    return label;
  }
  if (c==1 && step.note<p.pitchTable.length && step.instrument<PROJECT_MAX_INSTRUMENTS &&
      p.instruments[step.instrument].type==InstrumentType::Sample) {
    int n=sampleDecodeSliceCount(p.instruments[step.instrument].chip.sample.slice);
    if (n) return number(effectColumns?"#%d":"Chop %d",chosenChop(step,n)+1);
  }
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
  if (chainId()==EMPTY_VALUE_16) { selectTrack(tab==1 ? Page::chain:Page::detail,*pSongTrack); return; }
  if (!barCount()) { screenMessage(MESSAGE_TIME,"Select a Song cell and New"); return; }
  if (*pChainRow<0 || *pChainRow>=barCount()) *pChainRow=0;
  if (tab==1) {
    chainView=true;
    chainTop=*pChainRow>=8 ? 7:0;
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
    if (stepField==1 && value<PROJECT_MAX_INSTRUMENTS) trackSound[*pSongTrack]=cInstrument=value;
  }
  projectModified=1;
  appPublishProjectEdit();
  tools=Dock::closed;
}

#include "touch_chain.inc"
#include "touch_phrase_actions.inc"
static void setTiming(int ticks) {
  int phrase=touchPhraseIndex(),row=touchPhraseRow();
  auto& p=chipnomadState->project;
  if (phrase<0 || row<0 || row>=16) return;
  auto& rows=p.phrases[phrase].rows;
  if (rows[row].note>=p.pitchTable.length) return;
  int low=row ? -5+std::clamp(int(rows[row-1].timing),0,5):-5;
  int high=row<15 ? 5+std::clamp(int(rows[row+1].timing),-5,0):5;
  int next=std::clamp(ticks,low,high);
  if (next==rows[row].timing) return;
  touchEditStep(8,next);
  appPublishProjectEdit();
  touchInvalidate();
}
static void trackerTap(Page v,int r,int c) {
  if (v==Page::phrase && (tools==Dock::chops || tools==Dock::chopNumber) && r>=11 && r<=13) {
    if (!chopPickerCount || phraseChops()!=chopPickerCount) { tools=Dock::closed; return; }
    if (tools==Dock::chopNumber) {
      if (r<13) {
        int next=chopNumber*10+chopDigit(r,c);
        if (next<=chopPickerCount) chopNumber=next;
        else screenMessage(MESSAGE_TIME,"Maximum %d",chopPickerCount);
      } else if (!c) chopNumber/=10;
      else if (c==1) tools=Dock::chops;
      else if (chopNumber>0) {
        enterNote(9,chopNumber-1);
        openNotePicker();
      } else screenMessage(MESSAGE_TIME,"Enter a chop number");
    } else if (r==13) {
      if (c==3) tools=Dock::closed;
      else if (c==1) { chopNumber=0; tools=Dock::chopNumber; }
      else chopPage=std::clamp(chopPage+(c?1:-1),0,(chopPickerCount-1)/12);
    } else if (chopKey(r,c)<chopPickerCount) enterNote(9,chopKey(r,c));
    return;
  }
  if (v==Page::phrase && tools==Dock::step && r==13 && c==2) {
    batch.mask=0xffff; openBatch(int(BatchOp::humanize)); return;
  }
  if (v==Page::phrase && r==1 && tools==Dock::step) {
    batch.mask=1u<<touchPhraseRow(); tools=Dock::selection; return;
  }
  if (v==Page::phrase && tools==Dock::selection && r<14) {
    if (gridRow(v,tools,r)) batch.mask^=1u<<phraseStep(stepTop,r);
    if (r==1 && c==1) batch.mask=0xffff;
    if (r==12 || r==13) {
      int action=(r-12)*3+c;
      if (action==5) tools=Dock::closed;
      else {
        if (!batch.mask) screenMessage(MESSAGE_TIME,"Select steps first");
        else openBatch(action);
      }
    }
    return;
  }
  if (trackRow(v,tools,r)) { selectTrack(v,trackAt(v,r,c)); return; }
  auto& p=chipnomadState->project;
  if (v==Page::phrase && r==1 && notePicker(tools)) {
    if (touchPhraseIndex()<0) return;
    auto& note=p.phrases[touchPhraseIndex()].rows[touchPhraseRow()];
    if (note.note>=p.pitchTable.length) { screenMessage(MESSAGE_TIME,"Choose a note first"); return; }
    setTiming(c==1 ? 0 : int(note.timing)+c-1);
    return;
  }
  if (v==Page::phrase && r==1 && tools==Dock::closed &&
      p.instruments[cInstrument].type==InstrumentType::Sample) {
    silence();
    rememberSampleStep();
    screenSetup(&screenSampleSettings,cInstrument);
    return;
  }
  if (v==Page::song && r==1 && tools==Dock::closed) { if (c) saveSongNow(); else songMenu(); return; }
  if (v==Page::song && r==2 && c && tools==Dock::closed) {
    chooseSongTrack(songTrack(bank,c));
    return;
  }
  if (v==Page::phrase && r==2) {
    if (!c) effectColumns=(effectColumns+1)%4;
    if (c>=4) effectColumns=c-4;
  }
  if (v==Page::phrase && gridRow(v,tools,r) && c>=4) {
    if (c<4+effectColumns) fxEditor.open(phraseStep(stepTop,r),c-4,1);
    return;
  }
  if (v==Page::chain && r==1 && (tools==Dock::closed || tools==Dock::tracks)) {
    tools=tools==Dock::closed ? Dock::tracks:Dock::closed;
    if (tools==Dock::tracks) chainTop=std::clamp(chainTop,*pChainRow-7,*pChainRow);
    touchInvalidate();
    return;
  }
  if (r==1 || r==2) return;
  if (r==14) {
    if (c==2) tools=tools==Dock::menu ? Dock::closed:Dock::menu;
    else transport(c);
    return;
  }
  if (r>=11 && tools==Dock::menu) {
    tools=Dock::closed;
    int action=(r-11)*4+c;
    if (!action) saveSongNow();
    else if (action==1) androidStorage(6,appSettings.projectFilename);
    else if (action==2) androidStorage(7,"");
    else if (action==3) screenSetup(&screenProject,0);
    else if (action==4) transport(2);
    else if (action==5) transport(3);
    else if (action==6) openTempo(false);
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
  if (r==13 && tools!=Dock::closed) {
    if (v==Page::chain && tools==Dock::chains && c==2) {
      tools=Dock::closed;
      press(12);
      return;
    }
    if (tools==Dock::piano) {
      if (c==2) tools=Dock::closed;
      else press(32+c);
      return;
    }
    tools=Dock::closed;
    return;
  }
  if (r>=3+visibleRows(v,tools)) {
    if (tools==Dock::chains) {
      int action=(r-11)*3+c;
      if (v==Page::chain) phraseAction(action);
      else if (v==Page::song) chainAction(action);
      return;
    }
    if (tools==Dock::step) {
      tools=Dock::closed;
      if (r==11) { touchEditStep(c,0); appPublishProjectEdit(); }
      else if (c<2) phraseHistory(c==1);
      return;
    }
    if (tools==Dock::piano) {
      press(pianoKey(r,c));
    }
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
  int row=v==Page::phrase ? phraseStep(stepTop,r):r-3+(v==Page::song ? songTop:chainTop);
  if (v==Page::song) {
    int track=c ? bank+c-1:*pSongTrack;
    if (track!=*pSongTrack || row!=*pSongRow) *pChainRow=chainTop=chainField=0;
    touchSelectSong(row,track);
    restoreSound(track);
    draft=chainId();
  } else if (v==Page::chain) {
    if (row>=barCount()) {
      if (c==1 && appendTarget(row)) pastePhrase(phraseCopy,row,false);
      return;
    }
    *pChainRow=row;
    chainField=c==2;
    draft=barValue(p,chainId(),row,chainField);
  } else {
    stepField=std::max(0,c-1);
    touchSelectStep(row,stepField);
    auto& step=p.phrases[touchPhraseIndex()].rows[row];
    if (c==1 && step.note==EMPTY_VALUE_8) {
      int id=soundForTap(step);
      if (id<0) { openStepInstruments(r); return; }
      enterNote(5,id);
      tools=Dock::closed;
      return;
    }
    draft=stepField==1 ? (step.instrument==EMPTY_VALUE_8 ? cInstrument:step.instrument):
      (step.volume==EMPTY_VALUE_16 ? 100:step.volume);
  }
  if (draft==EMPTY_VALUE_16) draft=0;
  // Opening the bottom editor leaves eight rows. Keep its target visible.
  if (v==Page::phrase && r>10) stepTop=row-7;
  if (c && v==Page::song && r>10) songTop=row-7;
  if (c && v==Page::chain && r>10) chainTop=row-7;
  editRow=row;
  editTrack=*pSongTrack;
  editRef=chainId();
  editorPage=v;
  if (c && v==Page::phrase && !stepField) { openNotePicker(); return; }
  tools=!c ? (v==Page::phrase ? Dock::step:Dock::closed):v==Page::phrase && !stepField ? Dock::piano:Dock::numeric;
}
