// The direct swipe and the inspector use the same draft, but have different
// commit boundaries. A cancelled pointer never commits the direct swipe.
static bool validSteps() {
  return steps.active() && currentScreen==&screenPhrase && !batchOpen &&
    (editingSteps(tools) || (steps.direct && tools==Dock::closed)) &&
    steps.phrase==touchPhraseIndex() && steps.track==*pSongTrack &&
    steps.revision==editHistoryRevision();
}

static void closeSteps(bool apply) {
  if (!steps.active()) return;
  const bool changed=steps.changed(chipnomadState->project);
  if (apply && changed && (!validSteps() || !touchCommitSteps(steps.phrase,steps.draft)))
    screenMessage(MESSAGE_TIME_ERROR,"Step edit cancelled");
  steps.close();
  if (editingSteps(tools)) tools=Dock::closed;
  // A draft may have returned to neutral while the mixer still holds the
  // previous value. Always restore the committed snapshot on exit.
  appPublishProjectEdit();
  touchInvalidate();
}

static int stepTranspose(Project& p) {
  return barValue(p,p.song[*pSongRow][*pSongTrack],*pChainRow,true);
}
static bool beginSteps(StepMask mask,bool multi,bool swipe=false) {
  const int id=touchPhraseIndex();
  if (steps.active() || batchOpen || id<0 || id>=PROJECT_MAX_PHRASES) return false;
  auto& p=chipnomadState->project;
  steps.begin(p,id,*pSongTrack,editHistoryRevision(),mask,stepTranspose(p),multi);
  if (steps.focus<0) { steps.close(); return false; }
  steps.direct=swipe;
  steps.origin=steps.value(StepEditor::Timing,p.tickRate);
  if (!swipe) {
    stepField=0;
    touchSelectStep(steps.focus,0);
    tools=Dock::stepEdit;
    stepTop=std::clamp(stepTop,steps.focus-visibleRows(Page::phrase,tools)+1,steps.focus);
  }
  touchInvalidate();
  return true;
}

static bool swipeStep(int row,int dx,int width,bool release) {
  if (!steps.active() && !beginSteps(StepMask::single(row),false,true)) return false;
  if (!steps.direct || !validSteps() || steps.focus!=row) return false;
  steps.swipe(chipnomadState->project,dx,width);
  touchInvalidate();
  if (release) closeSteps(true);
  return true;
}
static void cancelSwipe() { if (steps.direct) closeSteps(false); }

static const PhraseRow& visibleStep(int row) {
  if (steps.active()) return steps.draft.rows[row];
  return readPhrase(chipnomadState->project,touchPhraseIndex()).rows[row];
}
// Signed microseconds, before transport Swing / Drift. Live Evolve replaces
// only the fine component. A printed phrase already carries it in the row.
int noteShift(int row) {
  if (row<0 || row>=activeSteps || touchPhraseIndex()<0) return 0;
  const auto& p=chipnomadState->project;
  const auto& hit=visibleStep(row);
  if (!StepEditor::playable(p,hit)) return 0;
  if (batchOpen && batch.single && row==batch.first()) return StepEditor::tickUs(p.tickRate,batch.delta);
  const bool live=!steps.active() && tools==Dock::closed && evolveMarks.group.phrase==touchPhraseIndex() &&
    evolveMarks.preparedTrack==*pSongTrack;
  return StepEditor::tickUs(p.tickRate,hit.timing)+(live ? evolveMarks.fineUs[row]:hit.dynamics.micros);
}
int stepThumb(int field) {
  return steps.active() && tools==Dock::stepEdit ? steps.thumb(field,chipnomadState->project.tickRate):-1;
}
static const char* stepCell(int r,int c) {
  static char text[96];
  auto& p=chipnomadState->project;
  if (tools==Dock::stepPad) {
    const int f=steps.key;
    if (r==1) {
      const auto div=steps.ms(f) ? 1000.:1.;
      snprintf(text,sizeof(text),"%s  %s %s\n%g to %g",steps.names[f],*steps.input ? steps.input:"_",steps.unit(f),
               steps.lower(f,p.tickRate)/div,steps.upper(f,p.tickRate)/div);
      return text;
    }
    if (r<12) return number("%d",1+3*(r-9)+c);
    if (r==13) return c ? "Set":"Back";
    if (!c) return f==StepEditor::Pitch || f==StepEditor::Timing ? "+/-":"";
    return c==1 ? "0":c==2 ? (steps.ms(f) ? ".":""):"Erase";
  }
  if (r==1) {
    if (steps.direct) {
      snprintf(text,sizeof(text),"Step %02d   %+.3f ms",steps.focus+1,noteShift(steps.focus)*.001);
    } else {
      const char* hint=steps.multiple ? "Sets matching notes":steps.fine ? "Tap Timing for ms / ticks":"Double tap label to reset";
      snprintf(text,sizeof(text),steps.multiple ? "Edit %d notes%s\n%s":"Step %02d%s\n%s",
               steps.multiple ? steps.count[0]:steps.focus+1,steps.changed(p) ? " *":"",hint);
    }
    return text;
  }
  if (r==13) return c==0 ? "Cancel":c==2 ? "Done":steps.changed(p) ? "":steps.multiple ? "Select":"Tools";
  const int f=r-9;
  if (!c) {
    if (steps.multiple && steps.count[f] && steps.count[f]<steps.count[0]) {
      snprintf(text,sizeof(text),"%s %d",steps.names[f],steps.count[f]);
      return text;
    }
    return steps.names[f];
  }
  if (!steps.count[f]) return c==1 ? "":"n/a";
  if (c==1) return " ";
  if (steps.mixed(f,p.tickRate)) {
    snprintf(text,sizeof(text),"Mixed %s",steps.unit(f));
    return text;
  }
  const int value=steps.value(f,p.tickRate);
  if (steps.ms(f)) {
    const int places=value%10 ? 3:value%100 ? 2:value%1000 ? 1:0;
    snprintf(text,sizeof(text),f==StepEditor::Timing && value ? "%+.*f ms":"%.*f ms",places,value/1000.);
  }
  else if (f==StepEditor::Velocity) {
    if (steps.draft.rows[steps.first[f]].volume==EMPTY_VALUE_16) return "Inherit";
    snprintf(text,sizeof(text),"%d",value);
  } else snprintf(text,sizeof(text),"%+d %s",value,steps.unit(f));
  return text;
}

static bool stepTap(int r,int c) {
  if (!validSteps()) { closeSteps(false); return true; }
  if (r==14 && c<2) return false;
  if (!r || r==14) {
    if (steps.changed(chipnomadState->project) || tools==Dock::stepPad) {
      screenMessage(MESSAGE_TIME,"Finish step edit first"); return true;
    }
    closeSteps(false);
    return false;
  }
  auto& p=chipnomadState->project;
  if (tools==Dock::stepPad) {
    if (r<9) return true;
    if (r<12) steps.digit('1'+(r-9)*3+c);
    else if (r==12) steps.digit("-0.<"[c]);
    else if (!c || steps.accept(p)) { steps.key=-1; tools=Dock::stepEdit; }
    else screenMessage(MESSAGE_TIME,"Check range");
  } else if (r==13) {
    const bool multiple=steps.multiple;
    if (c==1 && steps.changed(p)) return true;
    closeSteps(c==2);
    if (c==1) tools=multiple ? Dock::selection:Dock::step;
  } else if (gridRow(Page::phrase,tools,r) && !steps.multiple) {
    const int row=phraseStep(stepTop,r,tools);
    if (row<steps.draft.steps() && StepEditor::playable(p,steps.draft.rows[row])) {
      steps.select(p,StepMask::single(row),stepTranspose(p));
      touchSelectStep(row,0);
    }
  } else if (r>=9 && r<=12 && steps.count[r-9] && c==2) {
    steps.key=r-9;
    steps.input[0]=0;
    tools=Dock::stepPad;
  }
  touchInvalidate();
  return true;
}

// The parameter label owns double taps, the middle rail owns horizontal
// changes, and the number opens precision input. None overlaps row scrolling.
static int stepPointer=-1;
static bool stepContact(Contact event,int64_t finger,int x,int y,int w,int h,unsigned now) {
  static int64_t owner;
  int& id=stepPointer;
  static int lastLabel=-1,previousRow=-1;
  static unsigned when;
  static uint64_t previousEdit;
  if (event==Contact::down) {
    if (id>=0 && owner!=finger) return true;
    id=-1;
    if (tools!=Dock::stepEdit || !validSteps() || w<=0 || h<=0) return false;
    int target=Surface{w,h,Page::phrase,tools}.hit(x,y);
    int r=(target-100)/8,c=(target-100)%8;
    if (r<9 || r>12 || c==2) return false;
    id=target;
    owner=finger;
  }
  if (id<0) return false;
  if (owner!=finger) return true;
  if (tools!=Dock::stepEdit || !validSteps()) { id=-1; return true; }
  const int r=(id-100)/8,c=(id-100)%8,f=r-9;
  auto& p=chipnomadState->project;
  const Surface surface{w,h,Page::phrase,tools};
  if (steps.count[f] && c) {
    auto b=surface.bounds(r,c);
    if (b.right>b.left) steps.slide(p,f,x-b.left,b.right-b.left);
    lastLabel=-1;
  } else if (steps.count[f] && event==Contact::up && surface.hit(x,y)==id) {
    if (lastLabel==id && previousRow==steps.focus && previousEdit==steps.revision && now-when<300u) {
      steps.set(p,f,f==StepEditor::Velocity ? 100:0);
      lastLabel=-1;
    } else {
      lastLabel=id; previousRow=steps.focus; previousEdit=steps.revision; when=now;
      if (f==StepEditor::Timing && steps.fine) steps.ticks=!steps.ticks;
    }
  }
  if (event==Contact::up) id=-1;
  touchInvalidate();
  return true;
}
