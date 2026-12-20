// The list overlays Phrase so selection never switches to a different step.
void openStepInstruments(int row,bool fromNote) {
  if (page()!=Page::phrase || !gridRow(Page::phrase,tools,row)) return;
  slotRow=phraseStep(stepTop,row,tools);
  tools=Dock::closed;
  slotPhrase=touchPhraseIndex();
  slotDestination={slotRow,slotPhrase,*pSongTrack,*pSongRow,*pChainRow,stepTop,fromNote};
  slotPrevious=cInstrument;
  pickerSlot=-1;
  stepField=1;
  touchSelectStep(slotRow,stepField);
  int id=slotPhrase<0 ? cInstrument:chipnomadState->project.phrases[slotPhrase].rows[slotRow].instrument;
  if (id>=PROJECT_MAX_INSTRUMENTS) id=cInstrument;
  slotTop=std::min(id/10*10,PROJECT_MAX_INSTRUMENTS-10);
  touchInvalidate();
}

static const char* slotText(int r,int c) {
  static char text[64];
  if (!r) return number("Phrase    Step %02d",slotRow+1);
  if (r==1) {
    if (!c) return slotTop ? "<":"";
    if (c==2) return slotTop+10<PROJECT_MAX_INSTRUMENTS ? ">":"";
    snprintf(text,sizeof(text),"Instruments %02d - %02d",slotTop,slotTop+9);
    return text;
  }
  if (r==2) return "Tap to hear   2x to use";
  if (r==14) return "Cancel";
  if (r==13) return "Tap import  Hold REC  2x Type";
  int id=slotTop+r-3;
  const auto& p=chipnomadState->project;
  auto& sound=p.instruments[id];
  const char* name=sound.type==InstrumentType::none ? "-----":sound.name[0] ?
    sound.name:getInstrumentDefinition(sound.type)->uiName;
  snprintf(text,sizeof(text),"%c %02d    %.24s",
    slotPhrase>=0 && p.phrases[slotPhrase].rows[slotRow].instrument==id ? '>':' ',id,name);
  return caption(text);
}

static void assignSlot() {
  pickerSlot=-1;
  int row=slotRow;
  slotRow=-1;
  if (currentScreen!=&screenPhrase || row!=slotDestination.row ||
      !slotDestination.matches(*pSongTrack,*pSongRow,*pChainRow,touchPhraseIndex())) return;
  stepTop=slotDestination.top;
  stepField=slotDestination.fromNote ? 0:1;
  touchSelectStep(row,stepField);
  touchEditStep(slotDestination.fromNote ? 5:4,cInstrument);
  if (touchPhraseIndex()<0) return;
  trackSound[*pSongTrack]=cInstrument;
  appPublishProjectEdit();
}

static void slotTap(int r,int c) {
  if (r==14) { silence(); cInstrument=slotPrevious; slotRow=-1; return; }
  if (r==1 && c!=1) { scroll(c ? 10:-10); return; }
  if (r<3 || r>12) return;
  cInstrument=slotTop+r-3;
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
