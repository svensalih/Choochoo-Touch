// Keep the destination independent of cInstrument, which changes on audition.
static void openInstrumentFromStep(int row) {
  int phrase=touchPhraseIndex();
  if (row<0 || row>=activeSteps) return;
  int sound=phrase<0 ? cInstrument:chipnomadState->project.phrases[phrase].rows[row].instrument;
  stepField=1;
  touchSelectStep(row,1);
  rememberTrackCursor();
  if (sound<PROJECT_MAX_INSTRUMENTS) cInstrument=sound;
  navigate(3);
  screenApplyPending();
  if (currentScreen!=&screenInstrument) return;
  instrumentReturn={row,phrase,*pSongTrack,*pSongRow,*pChainRow,stepTop};
}

static void returnToStep(const InstrumentReturn& dest,int target) {
  if (dest.track!=*pSongTrack || dest.song!=*pSongRow || dest.bar!=*pChainRow) return;
  screenSetup(&screenPhrase,-2);
  screenApplyPending();
  if (currentScreen!=&screenPhrase || !dest.matches(*pSongTrack,*pSongRow,*pChainRow,touchPhraseIndex())) return;
  cInstrument=target;
  stepField=1;
  stepTop=dest.top;
  slotDestination=dest;
  slotPhrase=dest.phrase;
  slotRow=dest.row;
  assignSlot();
}

static void instrumentFromStepTap(int row,int target,int count) {
  if (instrumentReturn.row<0 || target!=instrumentTop+row-3 ||
      target<0 || target>=PROJECT_MAX_INSTRUMENTS ||
      chipnomadState->project.instruments[target].type==InstrumentType::none) return;
  if (count==1) { instrumentTap(row,0); return; }
  if (count!=2) return;
  auto dest=instrumentReturn;
  instrumentReturn.row=-1;
  silence();
  returnToStep(dest,target);
}
