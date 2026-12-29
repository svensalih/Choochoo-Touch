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
  const bool committed=apply && changed && validSteps() && touchCommitSteps(steps.phrase,steps.draft);
  if (apply && changed && !committed) screenMessage(MESSAGE_TIME_ERROR,"Step edit cancelled");
  const bool refresh=committed || steps.previewSent;
  steps.close();
  if (editingSteps(tools)) tools=Dock::closed;
  // A preview can still be queued after the finger returns to neutral.
  // Never clear an unrelated project refresh on a read-only exit.
  if (refresh) appPublishProjectEdit();
  touchInvalidate();
}

static const PlaybackTrackState* stepClock() {
  const auto* playing=chipnomadGetPlaybackStatus(chipnomadState);
  return playing->transportPlaying ? &playing->tracks[*pSongTrack]:nullptr;
}

static int stepTranspose(Project& p) {
  return barValue(p,p.song[*pSongRow][*pSongTrack],*pChainRow,true);
}
static bool beginSteps(StepMask mask,bool multi,bool swipe=false) {
  const int id=touchPhraseIndex();
  if (steps.active() || batchOpen || id<0 || id>=PROJECT_MAX_PHRASES) return false;
  auto& p=chipnomadState->project;
  steps.begin(p,id,*pSongTrack,editHistoryRevision(),mask,stepTranspose(p),multi,stepClock());
  if (steps.focus<0) { steps.close(); return false; }
  steps.direct=swipe;
  if (!swipe) steps.choose(StepEditor::Beats);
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
  if (release) {
    // A speed command may have arrived after the gesture started. Never
    // reinterpret a millisecond swipe as a whole-tick edit on release.
    const bool compatible=!steps.fine || StepEditor::fineClock(chipnomadState->project,stepClock());
    if (!compatible) screenMessage(MESSAGE_TIME,"Timing changed: try again");
    closeSteps(compatible);
  }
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
  return StepEditor::tickUs(p.tickRate,hit.timing)+(live ? evolveMarks.fineUs[row]:hit.dynamics.timingUs(p.tickRate));
}
int stepThumb(int field) {
  return steps.active() && tools==Dock::stepEdit ? steps.thumb(field,chipnomadState->project.tickRate):-1;
}
static void beatText(char* text,size_t size,int units) {
  if (!units) { snprintf(text,size,"0 Beat"); return; }
  for (int div=2;div<=128;div*=2) if (std::abs(units)==StepEditor::beat/div) {
    snprintf(text,size,"%c1/%d Beat",units<0 ? '-':'+',div);
    return;
  }
  const double value=double(units)/StepEditor::beat;
  if (std::abs(value)<.001) snprintf(text,size,"%c<.001 Beat",value<0 ? '-':'+');
  else snprintf(text,size,"%+.4g Beat",value);
}
static const char* stepCell(int r,int c) {
  static char text[96];
  auto& p=chipnomadState->project;
  if (tools==Dock::stepPad) {
    const int f=steps.key;
    if (r==1) {
      const auto div=steps.inBeats(f) ? StepEditor::beat:steps.ms(f) ? 1000.:1.;
      snprintf(text,sizeof(text),"%s  %s %s\n%g to %g",steps.names[f],*steps.input ? steps.input:"_",steps.unit(f),
               steps.lower(f,p.tickRate)/div,steps.upper(f,p.tickRate)/div);
      return text;
    }
    if (r<9) {
      if (!steps.inBeats(f)) return r==7 && c==0 && steps.send(f) ? "Track":"";
      const int div=128>>((r-stepFirstRail)*4+c);
      return div==1 ? "1 Beat":number("1/%d",div);
    }
    if (r<12) return number("%d",1+3*(r-9)+c);
    if (r==13) return c ? "Set":"Back";
    if (!c) return f==StepEditor::Pitch || f==StepEditor::Timing ? "+/-":"";
    return c==1 ? "0":c==2 ? (steps.ms(f) || steps.inBeats(f) ? ".":""):"Erase";
  }
  if (r==1) {
    if (steps.direct) {
      snprintf(text,sizeof(text),"Step %02d   %+.3f ms",steps.focus+1,noteShift(steps.focus)*.001);
    } else {
      const int shift=noteShift(steps.focus);
      char direction[48];
      if (shift) snprintf(direction,sizeof(direction),"%s %.2f ms",shift<0 ? "Earlier":"Later",std::abs(shift)*.001);
      else snprintf(direction,sizeof(direction),"On grid");
      const char* hint=steps.speedLimited ? "Speed: timing inactive":
        !steps.clockOK ? "Track timing: ticks only":
        steps.multiple ? "Sets matching notes":steps.fine ?
          (shift ? direction:"Tap Timing for units"):"Double tap label to reset";
      if (steps.fine && std::abs(noteShift(steps.focus))>StepEditor::limitUs(p.tickRate))
        hint="Beyond playback limit";
      snprintf(text,sizeof(text),steps.multiple ? "Edit %d notes%s\n%s":"Step %02d%s\n%s",
               steps.multiple ? steps.count[0]:steps.focus+1,steps.changed(p) ? " *":"",hint);
    }
    return text;
  }
  if (r==13) return c==0 ? "Cancel":c==2 ? "Done":steps.changed(p) ? "":steps.multiple ? "Select":"Tools";
  const int f=r-stepFirstRail;
  if (!c) {
    if (steps.multiple && steps.count[f] && steps.count[f]<steps.count[0]) {
      snprintf(text,sizeof(text),"%s %d",steps.names[f],steps.count[f]);
      return text;
    }
    return steps.names[f];
  }
  if (!steps.count[f]) return c==1 ? "":"n/a";
  if (steps.full(f)) return c==1 ? "":"FX full";
  if (c==1) return " ";
  if (steps.mixed(f,p.tickRate)) {
    snprintf(text,sizeof(text),"Mixed %s",steps.unit(f));
    return text;
  }
  const int value=steps.value(f,p.tickRate);
  if (steps.send(f)) {
    if (steps.slot(steps.draft.rows[steps.first[f]],f)<0) return "Track";
    snprintf(text,sizeof(text),"%d%%",value);
  }
  else if (steps.inBeats(f)) beatText(text,sizeof(text),value);
  else if (steps.ms(f)) {
    const int places=value%10 ? 3:value%100 ? 2:value%1000 ? 1:0;
    snprintf(text,sizeof(text),f==StepEditor::Timing && value ? "%+.*f ms":"%.*f ms",places,value/1000.);
  }
  else if (f==StepEditor::Timing) {
    const auto& row=steps.draft.rows[steps.focus];
    const int us=StepEditor::offset(row,p.tickRate);
    if (!steps.fine && row.dynamics.micros)
      snprintf(text,sizeof(text),"%+.3f ms\nstored",us/1000.);
    else if (us==StepEditor::tickUs(p.tickRate,value))
      snprintf(text,sizeof(text),"%+d ticks",value);
    else if (std::abs(us*double(p.tickRate))<10000)
      snprintf(text,sizeof(text),"%s<0.01 t",us<0 ? "-":"+");
    else snprintf(text,sizeof(text),"~%+.2f t",us*p.tickRate/1e6);
  }
  else if (f==StepEditor::Velocity) {
    if (steps.draft.rows[steps.first[f]].volume==EMPTY_VALUE_16) return "Inherit";
    snprintf(text,sizeof(text),"%d",value);
  } else snprintf(text,sizeof(text),"%+d %s",value,steps.unit(f));
  return text;
}

static int stepPointer=-1;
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
  if (gridRow(Page::phrase,tools,r)) {
    if (stepPointer>=0 || (steps.multiple && c!=1)) return true;
    const int row=phraseStep(stepTop,r,tools);
    if (row<0 || row>=steps.draft.steps()) return true;
    auto next=steps.draft.rows[row];
    const bool add=c==1 && next.note==EMPTY_VALUE_8;
    if (add && !touchTapNote(next,soundForTap(next))) {
      screenMessage(MESSAGE_TIME,"Select a sound first");
      return true;
    }
    if (!StepEditor::playable(p,next)) return true;
    // A valid number belongs to the old selection. Keep an invalid entry
    // open rather than moving it to another step or silently losing it.
    if (tools==Dock::stepPad && *steps.input && !steps.accept(p)) {
      screenMessage(MESSAGE_TIME,"Check range");
      return true;
    }
    if (add) { steps.draft.rows[row]=next; steps.pending=true; }
    steps.multiple=false;
    steps.select(p,StepMask::single(row),stepTranspose(p),stepClock());
    tools=Dock::stepEdit;
    touchSelectStep(row,0);
    if (c==1 && !stepClock()) auditionNote(steps.draft.rows[row],500);
  } else if (tools==Dock::stepPad) {
    if (r<stepFirstRail) return true;
    if (r<9) {
      if (steps.inBeats(steps.key)) {
        const int div=128>>((r-stepFirstRail)*4+c);
        const auto value=*steps.input=='-' ? -1.:1.;
        snprintf(steps.input,sizeof(steps.input),"%.8g",value/div);
      } else if (r==7 && !c && steps.send(steps.key)) {
        steps.inherit(steps.key); steps.key=-1; tools=Dock::stepEdit;
      }
    }
    else if (r<12) steps.digit('1'+(r-9)*3+c);
    else if (r==12) steps.digit("-0.<"[c]);
    else if (!c || steps.accept(p)) { steps.key=-1; tools=Dock::stepEdit; }
    else screenMessage(MESSAGE_TIME,"Check range");
  } else if (r==13) {
    const bool multiple=steps.multiple;
    if (c==1 && steps.changed(p)) return true;
    closeSteps(c==2);
    if (c==1) tools=multiple ? Dock::selection:Dock::step;
  } else if (r>=stepFirstRail && r<=12 && steps.count[r-stepFirstRail] && c==2) {
    if (steps.full(r-stepFirstRail)) { screenMessage(MESSAGE_TIME,"Free an FX slot first"); return true; }
    steps.key=r-stepFirstRail;
    steps.input[0]=0;
    tools=Dock::stepPad;
  }
  touchInvalidate();
  return true;
}

// The parameter label owns double taps, the middle rail owns horizontal
// changes, and the number opens precision input. None overlaps row scrolling.

// Re-evaluate the selected track on Play, Stop and groove changes. Other
// fields and their pending number entry must survive a timing mode change.
static void refreshStepClock(const PlaybackTrackState* live) {
  if (!steps.active() || steps.direct || !validSteps()) return;
  auto& p=chipnomadState->project;
  if (steps.clockOK==StepEditor::fineClock(p,live) &&
      steps.speedLimited==StepEditor::differentSpeed(p,live)) return;
  const int field=steps.key;
  const bool wasFine=!steps.ticks;
  const bool onRail=stepPointer==100+8*stepFirstRail+1;
  steps.select(p,steps.targets[StepEditor::Timing],stepTranspose(p),live);
  steps.key=field;
  if (!wasFine && (field==StepEditor::Timing || onRail)) steps.choose(StepEditor::Ticks);
  if (wasFine && steps.ticks && field==StepEditor::Timing) {
    steps.key=-1;
    tools=Dock::stepEdit;
    screenMessage(MESSAGE_TIME,"Timing changed: try again");
  }
  if (onRail && wasFine && steps.ticks) stepPointer=-1;
  touchInvalidate();
}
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
    if (r<stepFirstRail || r>12 || c==2) return false;
    id=target;
    owner=finger;
  }
  if (id<0) return false;
  if (owner!=finger) return true;
  if (tools!=Dock::stepEdit || !validSteps()) { id=-1; return true; }
  const int r=(id-100)/8,c=(id-100)%8,f=r-stepFirstRail;
  auto& p=chipnomadState->project;
  const Surface surface{w,h,Page::phrase,tools};
  if (steps.full(f) && event==Contact::down)
    screenMessage(MESSAGE_TIME,"Free an FX slot first");
  if (steps.count[f] && c) {
    auto b=surface.bounds(r,c);
    if (b.right>b.left) steps.slide(p,f,x-b.left,b.right-b.left);
    lastLabel=-1;
  } else if (steps.count[f] && event==Contact::up && surface.hit(x,y)==id) {
    if (lastLabel==id && previousRow==steps.focus && previousEdit==steps.revision && now-when<300u) {
      if (steps.send(f)) steps.inherit(f);
      else {
        if (f==StepEditor::Timing && steps.fine)
          steps.choose(StepEditor::Unit((steps.preferred+2)%3));
        steps.set(p,f,f==StepEditor::Velocity ? 100:0);
      }
      lastLabel=-1;
    } else {
      lastLabel=id; previousRow=steps.focus; previousEdit=steps.revision; when=now;
      if (f==StepEditor::Timing && steps.fine) steps.choose(StepEditor::Unit((steps.preferred+1)%3));
    }
  }
  if (event==Contact::up) id=-1;
  touchInvalidate();
  return true;
}
