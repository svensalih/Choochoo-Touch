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
  if (*p.trackNames[t]) snprintf(text,sizeof(text),"%sT%d %.5s",prefix,t+1,p.trackNames[t]);
  else if (id<0) snprintf(text,sizeof(text),"%sT%d",prefix,t+1);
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

static void rememberTrackCursor() {
  cursors[*pSongTrack]={*pSongRow,chainId(),*pChainRow,touchPhraseIndex(),
                        touchPhraseRow(),stepTop,stepField};
}

static void selectTrack(Page v,int t) {
  auto& p=chipnomadState->project;
  if (t<0 || t>=p.tracksCount) return;
  int row=*pSongRow,step=v==Page::phrase ? touchPhraseRow():0;
  if (v==Page::phrase) {
    // Preserve the vertical position on a first visit. A return visit restores
    // this track's own cursor, including the chain row and scroll window.
    rememberTrackCursor();
    auto dest=trackDestination(p,row,t,*pChainRow,step,stepTop,stepField,cursors[t]);
    touchSelectSong(row,t);
    *pChainRow=dest.bar;
    step=dest.step;
    stepTop=dest.top;
    stepField=dest.field;
    chainField=0;
    chainTop=dest.bar>=8 ? 7:0;
    bank=t/4*4;
    chainView=false;
    tools=Dock::closed;
    restoreSound(t);
    screenSetup(&screenPhrase,-2);
    screenApplyPending();
    if (currentScreen==&screenPhrase) {
      activeSteps=readPhrase(p,touchPhraseIndex()).steps();
      step=std::min(step,activeSteps-1);
      stepTop=phraseOffset(std::clamp(stepTop,step-visibleRows(Page::phrase,tools)+1,step),tools);
      touchSelectStep(step,stepField);
    }
    touchInvalidate();
    return;
  }
  // Chain keeps its explicit + Phrase action.
  if (v!=Page::detail && p.song[row][t]==EMPTY_VALUE_16) {
    touchSelectSong(row,t);
    *pChainRow=chainField=chainTop=0;
    bank=t/4*4;
    tools=Dock::closed;
    chainView=true;
    restoreSound(t);
    screenSetup(&screenSong,0);
    screenApplyPending();
    screenMessage(MESSAGE_TIME,"Tap + Phrase to create T%d",t+1);
    touchInvalidate();
    return;
  }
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
    activeSteps=readPhrase(p,touchPhraseIndex()).steps();
    step=std::min(step,activeSteps-1);
    stepTop=phraseOffset(std::clamp(stepTop,step-visibleRows(Page::phrase,tools)+1,step),tools);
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
  // Swipes browse existing chains only.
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
static int stepTiming(int row) {
  if (batchOpen && batch.single && row==batch.first()) return batch.delta;
  return readPhrase(chipnomadState->project,touchPhraseIndex()).rows[row].timing;
}
static bool trackerFocus(Page v,int r,int c) {
  if (v==Page::phrase && gridRow(v,tools,r) && phraseStep(stepTop,r,tools)>=activeSteps) return false;
  if (v==Page::phrase && tools==Dock::chops && (r==11 || r==12) && phraseChops()) {
    auto& row=readPhrase(chipnomadState->project,touchPhraseIndex()).rows[touchPhraseRow()];
    return chosenChop(row,phraseChops())==chopKey(r,c);
  }
  if (v==Page::phrase && editingSteps(tools) && gridRow(v,tools,r))
    return steps.targets[0].has(phraseStep(stepTop,r,tools)) && (steps.multiple || c==1);
  if (v==Page::phrase && tools==Dock::selection && gridRow(v,tools,r))
    return (batch.mask.has(phraseStep(stepTop,r,tools)))!=0;
  if (v==Page::phrase && r==13 && tools==Dock::step && c<3 && touchPhraseIndex()>=0 &&
      readPhrase(chipnomadState->project,touchPhraseIndex()).rows[touchPhraseRow()].note!=EMPTY_VALUE_8)
    return 1+std::clamp(stepTiming(touchPhraseRow()),-1,1)==c;
  if (trackRow(v,tools,r)) return trackAt(v,r,c)==*pSongTrack;
  if (r==14) return (!c && selected(30)) || (c==2 && tools==Dock::menu);
  if (r>=11 && tools==Dock::menu) return r==12 && c==1 && loop;
  if (v==Page::song && r==2 && c) return songTrack(bank,c)==*pSongTrack;
  if (v==Page::song && tools==Dock::songRows && gridRow(v,tools,r))
    return songTop+r-gridFirst(v,tools)==editRow;
  if (!gridRow(v,tools,r) || !c) return false;
  if (v==Page::song) return songTop+r-3==*pSongRow && songTrack(bank,c)==*pSongTrack;
  if (v==Page::chain) return chainTop+r-gridFirst(v,tools)==*pChainRow && c==chainField+1;
  return phraseStep(stepTop,r,tools)==touchPhraseRow() && c==stepField+1;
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
  auto& p=chipnomadState->project;
  int id=readPhrase(p,phrase).rows[touchPhraseRow()].instrument;
  if (id>=PROJECT_MAX_INSTRUMENTS) id=cInstrument;
  if (id>=PROJECT_MAX_INSTRUMENTS || p.instruments[id].type!=InstrumentType::Sample) return 0;
  return sampleDecodeSliceCount(p.instruments[id].chip.sample.slice);
}
static int chopNumber=0;
static void openNotePicker() {
  stepTop=std::max(stepTop,touchPhraseRow()-visibleRows(Page::phrase,Dock::piano)+1);
  chopPickerCount=phraseChops();
  tools=chopPickerCount ? Dock::chops:Dock::piano;
  if (chopPickerCount)
    chopPage=chosenChop(readPhrase(chipnomadState->project,touchPhraseIndex()).rows[touchPhraseRow()],chopPickerCount)/12;
}
static int chopKey(int r,int c) { return chopIndex(chopPage,r,c,chopPickerCount); }

// Render all sharing markers with one scan per edit, including Undo and Redo.
// makeUnique independently checks the live project before reserving any slots.
static bool sharedPhrase(const Project& p,int ref,int id) {
  static uint64_t revision=editHistoryRevision();
  static PhraseUsage usage(p);
  if (usageOwner!=&p || revision!=editHistoryRevision()) {
    usage=PhraseUsage(p);
    usageOwner=&p;
    revision=editHistoryRevision();
  }
  return usage.shared(ref,id);
}

static bool canMakeUnique(const Project& p) {
  return actionSong==*pSongRow && editTrack==*pSongTrack && editRow==*pChainRow &&
         editRef==chainId() && editRow>=0 && editRow<barCount() &&
         actionPhrase==barValue(p,editRef,editRow) && sharedPhrase(p,editRef,actionPhrase);
}

#include "touch_length.inc"

static const char* trackerCell(Page v,int r,int c) {
  if (v==Page::phrase && steps.active() && (r==1 || (editingSteps(tools) && r>=stepFirstRail && r<14)))
    return stepCell(r,c);
  if (v==Page::phrase && lengthPanel(tools) && r>=7 && r<14) return lengthLabel(r,c);
  if (v==Page::phrase && gridRow(v,tools,r) && phraseStep(stepTop,r,tools)>=activeSteps) return "";
  if (v==Page::phrase && tools==Dock::menu && r==1) {
    if (c) return "Evolve";
    return touchPhraseIndex()<0 ? "Empty phrase":number("Phrase %d",touchPhraseIndex());
  }
  if (v==Page::phrase && tools==Dock::menu && c==4) {
    if (r==11) return "Cycle";
    if (r==12) return "Drift";
    if (r==13) return "Length";
  }
  if (folded(v,tools,r)) return "";
  if (v==Page::phrase && tools==Dock::step && r==13) {
    if (touchPhraseIndex()<0) return "";
    if (c==3) return number("Humanize %d",activeSteps);
    auto& p=chipnomadState->project;
    const auto& step=readPhrase(p,touchPhraseIndex()).rows[touchPhraseRow()];
    if (step.note>=p.pitchTable.length) return "";
    if (c!=1) return !c ? "-":"+";
    if (step.dynamics.micros && !(batchOpen && batch.single)) {
      static char fine[32];
      snprintf(fine,sizeof(fine),"%+dt %+.1fms",step.timing,step.dynamics.timingUs(p.tickRate)/1000.);
      return fine;
    }
    return number("Timing %+d",stepTiming(touchPhraseRow()));
  }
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
  if (v==Page::phrase && r==1 && tools==Dock::step) {
    if (!c) return "Select steps";
    const auto& ph=readPhrase(chipnomadState->project,touchPhraseIndex());
    const auto& d=ph.rows[touchPhraseRow()].dynamics;
    if (c==2) return d.pitchCents ? "Reset pitch":"";
    return (d.startMicros || d.cut.valid() || d.held.valid()) ? "Reset start":"";
  }
  if (v==Page::phrase && tools==Dock::selection) {
    if (r==1) return c==2 ? "Evolve":c ? "All":number("Deselect %d",batch.count());
    if (r==12 || r==13) {
      static const char* items[]={"Timing","Humanize","Swing","Autofill","EQ","Edit","Cancel"};
      if (r==12 && c==1) return number("Humanize %d",batch.count());
      return items[(r-12)*3+c];
    }
    if (gridRow(v,tools,r) && !c && (batch.mask.has(phraseStep(stepTop,r,tools))))
      return number("*%02d",phraseStep(stepTop,r,tools)+1);
  }
  if (v==Page::song && tools==Dock::songRows) {
    if (r==1) return number("Row %02d   All tracks",editRow+1);
    if (r>=11 && r<=13) return songRowLabel(r,c);
  }
  if (trackRow(v,tools,r)) return trackLabel(trackAt(v,r,c));
  auto& p=chipnomadState->project;
  int ref=chainId();
  if (r==1 && gridFirst(v,tools)==3) {
    static char line[64];
    if (tools==Dock::numeric) {
      if (v==Page::song) snprintf(line,sizeof(line),"Chain %d",draft);
      else snprintf(line,sizeof(line),"Row %d    %s    %d",editRow+1,stepField==1 ? "Instrument":"Volume",draft);
    } else if (v==Page::song) {
      if (confirmNew) return !c ? "Discard edits?":c==1 ? "Cancel":"Discard";
      if (c) return c==1 ? "New":"Save";
      snprintf(line,sizeof(line),"%.19s%s",appSettings.projectFilename[0]?appSettings.projectFilename:"Untitled",
               projectModified?"*":"");
    }
    else {
      int t=*pSongTrack, phrase=touchPhraseIndex();
      char track[24];
      if (*p.trackNames[t]) snprintf(track,sizeof(track),"T%d %.8s",t+1,p.trackNames[t]);
      else snprintf(track,sizeof(track),"T%d",t+1);
      if (phrase<0) {
        if (p.instruments[cInstrument].type==InstrumentType::none)
          snprintf(line,sizeof(line),"%s   Tap Note to load",track);
        else snprintf(line,sizeof(line),"%s   Empty   Instr %02d",track,cInstrument);
      } else {
        const bool closed=tools==Dock::closed;
        const int sample=closed && p.instruments[cInstrument].type==InstrumentType::Sample ? cInstrument:-1;
        const auto* title=phraseContext.label(track,ref,phrase,sample,sharedPhrase(p,ref,phrase),
                                  closed && !selected(30),PhraseContext::Clock::now(),p.phrases[phrase].cycle);
        if (closed && !phraseContext.hint && evolveMarks.legend()) {
          static char marked[144];
          snprintf(marked,sizeof(marked),"%s\n%s",title,evolveMarks.legend());
          return marked;
        }
        return title;
      }
    }
    return line;
  }
  if (r==14) return c==0 ? "Play":c==1 ? "Stop":tools==Dock::menu ? "Close":"Menu";
  if (r>=11 && tools==Dock::menu) {
    const char* entries[]={projectModified?"Save *":"Save","Save As","Recent","Project","Record",loop ? "Loop on":"Loop off",number("Resample T%d",*pSongTrack+1),"More",
      editHistoryCanUndo()?"Undo":"",editHistoryCanRedo()?"Redo":"","Settings","Files"};
    return entries[(r-11)*4+c];
  }
  if (r==13 && v==Page::chain && tools==Dock::tracks) return c==1 ? "Done":"";
  if (r==13 && tools!=Dock::closed) {
    if (v==Page::chain && tools==Dock::chains) {
      if (!c) return canMakeUnique(p) ? "* Make unique":"";
      return editHistoryCanRedo() ? "Redo":"";
    }
    if (tools==Dock::piano) return !c ? "Oct -":c==1 ? "Oct +":"Done";
    return "";
  }
  if (r>=gridEnd(v,tools)) {
    if (tools==Dock::chains) {
      const char* items[]={"Copy","Paste","Duplicate",v==Page::chain ? "Remove":"Mark",editHistoryCanUndo()?"Undo":"","Done"};
      return items[(r-11)*3+c];
    }
    if (tools==Dock::step) {
      if (batchOpen && batch.single && r==12) return !c ? "Cancel":c==2 ? "Done":"";
      const char* edits[]={"Copy","Paste","Delete step",editHistoryCanUndo()?"Undo":"",editHistoryCanRedo()?"Redo":"","Done"};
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
  if (r==gridFirst(v,tools)-1) {
    if (v==Page::song) return !c ? "Row":trackLabel(songTrack(bank,c));
    if (v==Page::chain) {
      if (c) return c==1 ? "Phrase":"Transp";
      if (ref>=PROJECT_MAX_CHAINS) return number("T%d Ch--",*pSongTrack+1);
      static char heading[20];
      snprintf(heading,sizeof(heading),"T%d Ch%d",*pSongTrack+1,ref);
      return heading;
    }
    if (c>=4) return number("FX %d",c-3);
    static const char* heads[]={"FX +","Note","Instr","Volume"};
    if (!c && effectColumns==3) return "Hide";
    if (c==1 && tools==Dock::chops) return "Chop";
    if (c==2 && effectColumns>=2) return "Ins";
    if (c==3 && effectColumns) return "Vol";
    return heads[c];
  }
  int row=v==Page::phrase ? phraseStep(stepTop,r,tools):r-gridFirst(v,tools)+(v==Page::song ? songTop:chainTop);
  if (v==Page::chain && ref==EMPTY_VALUE_16)
    return row==0 ? (!c ? "01":c==1 ? "+ Phrase":""):"";
  if (v==Page::chain && row>=barCount()) return c==1 && appendTarget(row) ? "Paste":"";
  int track=v==Page::song && c ? songTrack(bank,c):*pSongTrack;
  if (track>=p.tracksCount) return "";
  auto& play=chipnomadGetPlaybackStatus(chipnomadState)->tracks[track];
  bool active=play.mode!=PlaybackMode::stopped && play.mode!=PlaybackMode::none &&
    play.songRow==(v==Page::song ? row:*pSongRow);
  if (v!=Page::song) active=active && play.chainRow==(v==Page::chain ? row:*pChainRow);
  if (v==Page::phrase && active)
    active=readPhrase(p,touchPhraseIndex()).sourceStep(play.phraseRow,play.cyclePhase)==row;
  if (!c && v==Page::phrase && touchPhraseIndex()>=0) {
    const int offset=noteShift(row);
    if (tools==Dock::closed)
      if (const char* label=evolveMarks.rowLabel(row,active,offset)) return label;
    const auto& hit=visibleStep(row);
    const auto& d=hit.dynamics;
    if (StepEditor::playable(p,hit) && (hit.hasTrim() || d.pitchCents || d.startMicros || d.cut.valid() ||
        StepEditor::slot(hit,StepEditor::Reverb)>=0 || StepEditor::slot(hit,StepEditor::Delay)>=0)) {
      static char mark[16];
      snprintf(mark,sizeof(mark),"%s%02d%s*",active ? ">":"",row+1,offset<0 ? "-":offset>0 ? "+":"");
      return mark;
    }
    if (offset<0) return number(active ? ">%02d-":"%02d-",row+1);
    if (offset>0) return number(active ? ">%02d+":"%02d+",row+1);
  }
  if (!c) return number(active ? "> %02d":"%02d",row+1);
  if (v==Page::song) {
    int id=p.song[row][track];
    const bool marked=p.songHighlight[row][track];
    if (id==EMPTY_VALUE_16) return marked ? "* --":"--";
    if (int n=Arrangement::restDuration(p,id)) {
      if (n%16) return number(active ? ">R %dst":marked ? "*R %dst":"R %dst",n);
      return number(active ? ">Rest %d":marked ? "*Rest %d":"Rest %d",n/16);
    }
    return number(active ? "> %02d":marked ? "* %02d":"%02d",id);
  }
  if (v==Page::chain) {
    int id=barValue(p,ref,row,c==2);
    if (c==2) return number("%+d",id);
    if (id==EMPTY_VALUE_16) return "--";
    return number(sharedPhrase(p,ref,id) ? "%02d*":"%02d",id);
  }
  const auto& step=visibleStep(row);
  if (c==1 && step.dynamics.rest && step.note<p.pitchTable.length &&
      !playbackRequiredHits(p,touchPhraseIndex(),track,*pSongRow,*pChainRow,&play).has(row)) return "Rest";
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

static void restoreTrackCursor() {
  if (currentScreen!=&screenPhrase) return;
  const auto& cursor=cursors[*pSongTrack];
  bool same=cursor.matches(*pSongRow,chainId(),touchPhraseIndex()) && cursor.bar==*pChainRow;
  stepTop=same ? cursor.top:0;
  stepField=same ? cursor.field:0;
  touchSelectStep(same ? cursor.step:0,stepField);
}

static void switchLevel(Page v,int tab) {
  tools=Dock::closed;
  auto& p=chipnomadState->project;
  if (!tab) {
    chainView=false;
    screenSetup(&screenSong,0);
    return;
  }
  if (tab==2 && (chainId()==EMPTY_VALUE_16 ||
      (barCount() && *pChainRow>=0 && *pChainRow<barCount() &&
       barValue(p,chainId(),*pChainRow)==EMPTY_VALUE_16))) {
    if (chainId()==EMPTY_VALUE_16) *pChainRow=0;
    chainView=false;
    screenSetup(&screenPhrase,-2);
    screenApplyPending();
    restoreTrackCursor();
    return;
  }
  if (chainId()==EMPTY_VALUE_16) { selectTrack(Page::chain,*pSongTrack); return; }
  if (!barCount()) { screenMessage(MESSAGE_TIME,"Tap an empty Song cell"); return; }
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
    screenMessage(MESSAGE_TIME,"Tap an empty Phrase cell");
    return;
  }
  chainView=false;
  stepTop=stepField=0;
  screenSetup(&screenPhrase,-1);
  screenApplyPending();
  restoreTrackCursor();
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
  if (phrase<0 || row<0 || row>=activeSteps) return;
  auto& rows=p.phrases[phrase].rows;
  if (rows[row].note>=p.pitchTable.length) return;
  if (!batchOpen) {
    if (ticks==rows[row].timing && !rows[row].dynamics.micros) return;
    batch.mask=StepMask::single(row);
    openBatch(int(BatchOp::timing),true);
  }
  batch.delta=ticks;
  batch.delta=batch.timingAt(rows,row,activeSteps);
  rhythmDirty=true;
  touchInvalidate();
}
static void trackerTap(Page v,int r,int c) {
  if (v==Page::phrase && lengthPanel(tools) && r<14) {
    if (r>=7) lengthTap(r,c);
    return;
  }
  if (v==Page::phrase && gridRow(v,tools,r) && phraseStep(stepTop,r,tools)>=activeSteps) return;
  if (v==Page::phrase && r==1 &&
      ((tools==Dock::menu && c==1) || (tools==Dock::selection && c==2))) {
    if (tools==Dock::menu) batch.range(0,activeSteps-1);
    if (!batch.mask) { screenMessage(MESSAGE_TIME,"Select steps first"); return; }
    int id=touchPhraseIndex();
    batch.evolveShared=id>=0 && sharedPhrase(chipnomadState->project,chainId(),id);
    openBatch(int(BatchOp::evolve));
    return;
  }
  if (v==Page::phrase && tools==Dock::menu && r==12 && c==4) {
    batch.range(0,activeSteps-1);
    openBatch(int(BatchOp::drift));
    return;
  }
  if (v==Page::phrase && tools==Dock::menu && (r==11 || r==13) && c==4) {
    auto& p=chipnomadState->project;
    int id=touchPhraseIndex();
    lengthEdit={activeSteps,activeSteps,id};
    if (r==11) lengthEdit.openCycle(readPhrase(p,id));
    lengthEdit.shared=lengthEdit.unique=id>=0 && sharedPhrase(p,chainId(),id);
    tools=lengthEdit.editingCycle ? Dock::cycle:Dock::length;
    return;
  }
  if (folded(v,tools,r)) return;
  if (v==Page::song && tools==Dock::songRows && r>=11 && r<=13) {
    songRowAction(RowAction((r-11)*3+c));
    return;
  }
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
  if (v==Page::phrase && tools==Dock::step && r==13) {
    if (c==3) { batch.range(0,activeSteps-1); openBatch(int(BatchOp::humanize)); return; }
    setTiming(c==1 ? 0:stepTiming(touchPhraseRow())+c-1);
    return;
  }
  if (v==Page::phrase && r==1 && tools==Dock::step) {
    const auto& d=readPhrase(chipnomadState->project,touchPhraseIndex()).rows[touchPhraseRow()].dynamics;
    if ((c==1 && (d.startMicros || d.cut.valid() || d.held.valid())) || (c==2 && d.pitchCents)) {
      touchEditStep(c==1 ? 11:12,0);
      appPublishProjectEdit();
      touchInvalidate();
      return;
    }
    batch.mask=StepMask::single(touchPhraseRow()); tools=Dock::selection; return;
  }
  if (v==Page::phrase && tools==Dock::selection && r<14) {
    if (gridRow(v,tools,r)) batch.mask^=StepMask::single(phraseStep(stepTop,r,tools));
    if (r==1) { if (c) batch.range(0,activeSteps-1); else batch.mask=0; }
    if (r==12 || r==13) {
      int action=(r-12)*3+c;
      if (action==6) { batch.mask=0; tools=Dock::closed; }
      else if (action==5) {
        if (!beginSteps(batch.mask,true)) screenMessage(MESSAGE_TIME,"Select notes first");
      }
      else {
        if (!batch.mask) screenMessage(MESSAGE_TIME,"Select steps first");
        else {
          if (action==int(BatchOp::fill)) {
            const int id=touchPhraseIndex();
            batch.evolveShared=id>=0 && sharedPhrase(chipnomadState->project,chainId(),id);
          }
          openBatch(action);
        }
      }
    }
    return;
  }
  if (trackRow(v,tools,r)) { selectTrack(v,trackAt(v,r,c)); return; }
  auto& p=chipnomadState->project;
  if (v==Page::phrase && r==1 && tools==Dock::closed &&
      p.instruments[cInstrument].type==InstrumentType::Sample) {
    silence();
    rememberSampleStep();
    screenSetup(&screenSampleSettings,cInstrument);
    return;
  }
  if (v==Page::song && r==1 && tools==Dock::closed) {
    bool discard=confirmNew;
    confirmNew=false;
    if (discard ? c==2:c==1) {
      if (projectModified && !discard) confirmNew=true;
      else { silence(); resetSounds(); projectCreateNewFromScreen(&screenSong); }
    } else if (!discard) {
      if (c==2) saveSongNow(); else songMenu();
    }
    touchInvalidate();
    return;
  }
  if (v==Page::song && r==2 && c && tools==Dock::closed) {
    chooseSongTrack(songTrack(bank,c));
    return;
  }
  if (v==Page::phrase && r==gridFirst(v,tools)-1) {
    if (!c) effectColumns=(effectColumns+1)%4;
    if (c>=4) effectColumns=c-4;
  }
  if (v==Page::phrase && gridRow(v,tools,r) && c>=4) {
    if (c<4+effectColumns) fxEditor.open(phraseStep(stepTop,r,tools),c-4,1);
    return;
  }
  if (r<gridFirst(v,tools)) return;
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
    else if (action==6) resampleTrack(*pSongTrack);
    else if (action==7) {
      if (v==Page::chain && !barCount()) return;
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
    if (v==Page::chain && tools==Dock::chains) {
      if (!c) detachPhrase();
      else if (editHistoryCanRedo()) { tools=Dock::closed; press(12); }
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
  if (r>=gridEnd(v,tools)) {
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
  int row=v==Page::phrase ? phraseStep(stepTop,r,tools):r-gridFirst(v,tools)+(v==Page::song ? songTop:chainTop);
  if (v==Page::song) {
    int track=c ? bank+c-1:*pSongTrack;
    if (track!=*pSongTrack || row!=*pSongRow) *pChainRow=chainTop=chainField=0;
    touchSelectSong(row,track);
    restoreSound(track);
    draft=chainId();
  } else if (v==Page::chain) {
    if (chainId()==EMPTY_VALUE_16 && !row && c==1) {
      auto created=openCell(&p,*pSongRow,*pSongTrack);
      if (created.created) {
        *pChainRow=chainField=0;
        tools=Dock::closed;
        projectModified=1;
        appPublishProjectEdit();
        touchInvalidate();
      } else screenMessage(MESSAGE_TIME_ERROR,"No free chain or phrase");
      return;
    }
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
    auto& step=readPhrase(p,touchPhraseIndex()).rows[row];
    if (c==1 && step.dynamics.rest && step.note<p.pitchTable.length &&
        !playbackRequiredHits(p,touchPhraseIndex(),*pSongTrack,*pSongRow,*pChainRow,
                              &chipnomadGetPlaybackStatus(chipnomadState)->tracks[*pSongTrack]).has(row)) {
      enterNote(10,0);
      tools=Dock::closed;
      return;
    }
    if (c==1 && step.note==EMPTY_VALUE_8) {
      int id=soundForTap(step);
      if (id<0) { openStepInstruments(r,true); return; }
      enterNote(5,id);
      tools=Dock::closed;
      return;
    }
    draft=stepField==1 ? (step.instrument==EMPTY_VALUE_8 ? cInstrument:step.instrument):
      (step.volume==EMPTY_VALUE_16 ? 100:step.volume);
  }
  if (draft==EMPTY_VALUE_16) draft=0;
  // Keep the target visible when a bottom editor opens.
  const int first=row-visibleRows(v,Dock::numeric)+1;
  if (v==Page::phrase && (!c || stepField)) stepTop=std::max(stepTop,first);
  if (c && v==Page::song) songTop=std::max(songTop,first);
  if (c && v==Page::chain) chainTop=std::max(chainTop,first);
  editRow=row;
  editTrack=*pSongTrack;
  editRef=chainId();
  editorPage=v;
  if (!c && v==Page::phrase && beginSteps(StepMask::single(row),false)) return;
  if (c && v==Page::phrase && !stepField) { openNotePicker(); return; }
  tools=!c ? (v==Page::phrase ? Dock::step:Dock::closed):v==Page::phrase && !stepField ? Dock::piano:Dock::numeric;
}
