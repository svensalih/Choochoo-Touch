// The list overlays Phrase so selection never switches to a different step.
void openStepInstruments(int row) {
  if (page()!=Page::phrase || row<3 || row>10) return;
  slots.quick=false;
  tools=Dock::closed;
  slotRow=stepTop+row-3;
  slotPhrase=touchPhraseIndex();
  slotPrevious=cInstrument;
  pickerSlot=-1;
  stepField=1;
  touchSelectStep(slotRow,stepField);
  int id=chipnomadState->project.phrases[slotPhrase].rows[slotRow].instrument;
  if (id>=PROJECT_MAX_INSTRUMENTS) id=cInstrument;
  slotTop=std::min(id/10*10,PROJECT_MAX_INSTRUMENTS-10);
  touchInvalidate();
}

static void openQuickInstruments(int row) {
  openStepInstruments(row);
  if (slotRow<0) return;
  auto& p=chipnomadState->project;
  int current=p.phrases[slotPhrase].rows[slotRow].instrument;
  slots.count=0;
  int selectedIndex=0;
  for (int id=0;id<PROJECT_MAX_INSTRUMENTS;++id) {
    if (p.instruments[id].type==InstrumentType::none) continue;
    if (id==current) selectedIndex=slots.count;
    slots.ids[slots.count++]=id;
  }
  // With no sounds yet, keep the full picker for WAV, Line In and synths.
  if (!slots.count) return;
  slots.quick=true;
  slotTop=std::min(selectedIndex/10*10,slots.lastTop());
}

static const char* slotText(int r,int c) {
  static char text[64];
  if (!r) return number("Phrase    Step %02d",slotRow+1);
  if (r==1) {
    if (!c) return slotTop ? "<":"";
    if (c==2) return slotTop<slots.lastTop() ? ">":"";
    if (slots.quick) return number("Sounds  %d",slots.count);
    snprintf(text,sizeof(text),"Instruments %02d - %02d",slotTop,slotTop+9);
    return text;
  }
  if (r==2) return slots.quick ? "Tap a sound to use it":"Tap to hear   2x to use";
  if (r==14) return "Cancel";
  if (r==13 && slots.quick) {
    int id=chipnomadState->project.phrases[slotPhrase].rows[slotRow].instrument;
    return id<PROJECT_MAX_INSTRUMENTS ? number("Edit instrument %02d",id):"";
  }
  if (r==13) return "Tap WAV  Hold Line In  2x Type";
  int id=slots.at(slotTop+r-3);
  if (id<0) return "";
  const auto& p=chipnomadState->project;
  auto& sound=p.instruments[id];
  const char* name=sound.type==InstrumentType::none ? "-----":sound.name[0] ?
    sound.name:getInstrumentDefinition(sound.type)->uiName;
  snprintf(text,sizeof(text),"%c %02d    %.24s",
    p.phrases[slotPhrase].rows[slotRow].instrument==id ? '>':' ',id,name);
  return caption(text);
}

static void assignSlot() {
  pickerSlot=-1;
  int row=slotRow;
  slotRow=-1;
  if (currentScreen!=&screenPhrase || touchPhraseIndex()!=slotPhrase) return;
  touchSelectStep(row,1);
  touchEditStep(4,cInstrument);
  trackSound[*pSongTrack]=cInstrument;
  appPublishProjectEdit();
}

static void slotTap(int r,int c) {
  if (r==14) { silence(); cInstrument=slotPrevious; slotRow=-1; return; }
  if (r==1 && c!=1) { scroll(c ? 10:-10); return; }
  if (slots.quick && r==13) {
    int id=chipnomadState->project.phrases[slotPhrase].rows[slotRow].instrument;
    if (id<PROJECT_MAX_INSTRUMENTS) { cInstrument=id; navigate(3); }
    return;
  }
  if (r<3 || r>12) return;
  int target=slots.at(slotTop+r-3);
  if (target<0) return;
  if (slots.quick) {
    if (chipnomadState->project.instruments[target].type==InstrumentType::none) return;
    cInstrument=target;
    assignSlot();
    previewStep();
    return;
  }
  cInstrument=target;
  if (chipnomadState->project.instruments[cInstrument].type==InstrumentType::none) chooseType();
  else assignSlot();
}

static void slotTypeTap(int r) {
  if (r>=3 && r<=12 && category>=0) {
    auto* entry=touchTypeItem(category,typeTop+r-3);
    if (!entry || pickerSlot!=cInstrument ||
        chipnomadState->project.instruments[cInstrument].type!=InstrumentType::none) return;
    touchSelectType(entry->value);
    // Replace the original picker's pending instrument screen with the source phrase.
    screenSetup(&screenPhrase,-2);
    screenApplyPending();
    if (chipnomadState->project.instruments[cInstrument].type!=InstrumentType::none) assignSlot();
    else { pickerSlot=-1; cInstrument=slotPrevious; }
    return;
  }
  typeTap(r);
  if (pickerSlot<0) cInstrument=slotPrevious;
}
