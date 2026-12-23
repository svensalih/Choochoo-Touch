// Included in namespace touch. Only Apply writes to the editor project.
static LengthEdit lengthEdit;
static constexpr int lengthChoices[]={4,8,16,32,64,128};

static constexpr int cycleChoices[]={0,3,5,7,9,12};

static const char* lengthLabel(int r,int c) {
  const auto& d=lengthEdit;
  static char text[64];
  if (r==8) {
    if (d.editingCycle) {
      if (!d.value) return "Cycle off";
      if (d.value>d.original) return number("Max %d steps",d.original);
      snprintf(text,sizeof(text),"Repeat first %d of %d",d.value,d.original);
      return text;
    }
    if (d.confirm && readPhrase(chipnomadState->project,d.id).cycle>d.value)
      return number("Cut to %d + turn cycle off?",d.value);
    if (d.confirm) snprintf(text,sizeof(text),"Delete steps %d-%d?",d.value+1,d.original);
    else if (!d.value) return "Length   1-128 steps";
    else if (d.value%16==0)
      snprintf(text,sizeof(text),"%d steps   %d %s",d.value,d.value/16,d.value==16?"bar":"bars");
    else snprintf(text,sizeof(text),"Length   %d steps",d.value);
    return text;
  }
  if (r==9 && d.editingCycle) {
    if (!c) return "Off";
    return cycleChoices[c]<=d.original ? number("%d",cycleChoices[c]):"";
  }
  if (r==9) return number("%d",lengthChoices[c]);
  if (r<=11) return number("%d",chopDigit(r+1,c));
  if (r==12) {
    if (c) return d.shared ? (d.unique ? "Make unique":"Edit shared"):"";
    if (d.editingCycle) return d.value ? (d.carry ? "Continue":"Restart"):"";
    return d.value>d.original ? (d.repeat ? "Repeat pattern":"Add empty"):"";
  }
  if (!c) return "Cancel";
  if (c==1) return "Erase";
  if (d.editingCycle) return d.value>d.original ? "":"Apply";
  return d.confirm ? "Delete":d.value==d.original ? "Done":"Apply";
}

static void lengthTap(int r,int c) {
  auto& d=lengthEdit;
  if (r==8) return;
  if (r==9) {
    if (d.editingCycle && cycleChoices[c]>d.original) return;
    d.value=d.editingCycle ? cycleChoices[c] : lengthChoices[c];
    d.typing=d.confirm=false;
    return;
  }
  if (r<=11) { d.digit(chopDigit(r+1,c)); return; }
  if (r==12) {
    if (c) d.unique=!d.unique;
    else if (d.editingCycle) { if (d.value) d.carry=!d.carry; }
    else d.repeat=!d.repeat;
    d.confirm=false;
    return;
  }
  if (!c) { tools=Dock::closed; return; }
  if (c==1) { d.value/=10; d.typing=true; d.confirm=false; return; }
  if (d.editingCycle ? d.value>d.original : !d.value) return;
  auto& p=chipnomadState->project;
  if (touchPhraseIndex()!=d.id || readPhrase(p,d.id).steps()!=d.original) {
    tools=Dock::closed;
    return;
  }
  const auto& ph=readPhrase(p,d.id);
  if (d.editingCycle) {
    if (ph.cycle==d.value && (!d.value || ph.continueCycle==d.carry)) {
      tools=Dock::closed;
      return;
    }
  } else {
    if (d.value==d.original) { tools=Dock::closed; return; }
    if (!d.confirm && d.losesData(ph)) { d.confirm=true; return; }
  }
  const int steps=d.editingCycle ? d.original : d.value;
  int row=std::min(touchPhraseRow(),steps-1);
  {
    EditHistoryScope edit(d.editingCycle ? "Phrase cycle":"Phrase length");
    if (d.id<0 && !createAtCursor(p,*pSongRow,*pSongTrack,*pChainRow)) {
      screenMessage(MESSAGE_TIME_ERROR,"No free chain or phrase");
      return;
    }
    if (d.shared && d.unique &&
        makeUnique(p,*pSongRow,*pSongTrack,*pChainRow)!=UniqueResult::changed) {
      screenMessage(MESSAGE_TIME_ERROR,"Could not make unique");
      return;
    }
    int id=barValue(p,chainId(),*pChainRow);
    if (id>=PROJECT_MAX_PHRASES || !editHistoryCapture(EditObject::phrase,id) ||
        !d.apply(p.phrases[id])) return;
    projectModified=1;
  }
  batch.mask=0;
  tools=Dock::closed;
  appPublishProjectEdit();
  screenSetup(&screenPhrase,-2);
  screenApplyPending();
  activeSteps=steps;
  stepTop=phraseOffset(stepTop,tools);
  touchSelectStep(row,stepField);
  touchInvalidate();
}
