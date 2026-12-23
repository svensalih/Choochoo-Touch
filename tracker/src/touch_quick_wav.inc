// WAV selection from a blank slot does not require the sample editor.
static bool quickWav(Page origin,int target,const char* path) {
  if ((origin!=Page::slots && origin!=Page::instruments) || page()!=origin ||
      target<0 || target>=PROJECT_MAX_INSTRUMENTS) return false;
  auto& sound=chipnomadState->project.instruments[target];
  if (sound.type!=InstrumentType::none) return false;
  const auto dest=instrumentReturn;
  const int previous=cInstrument;
  const int row=slotRow,phrase=slotPhrase;
  silence();
  cInstrument=target;
  touchSelectType(int(InstrumentType::Sample));
  if (sound.type!=InstrumentType::Sample) { cInstrument=previous; return false; }
  touchImportWav(path,false);
  const bool loaded=sound.chip.sample.frameCount>0;
  if (!loaded) {
    // Roll back only the new slot. Never replace an existing sound.
    touchSelectType(int(InstrumentType::none));
    cInstrument=previous;
  }
  if (origin==Page::slots) {
    screenSetup(&screenPhrase,-2);
    screenApplyPending();
    if (currentScreen!=&screenPhrase || touchPhraseIndex()!=phrase) return false;
    slotRow=row;
    if (loaded) assignSlot();
  } else if (loaded && dest.row>=0) {
    instrumentReturn.row=-1;
    returnToStep(dest,target);
  } else {
    screenSetup(&screenInstrument,cInstrument);
    screenApplyPending();
  }
  return loaded;
}
