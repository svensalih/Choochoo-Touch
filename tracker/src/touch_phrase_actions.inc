void openPhraseActions(int id) {
  int r=(id-100)/8;
  if (page()!=Page::chain || !gridRow(Page::chain,tools,r) || (id-100)%8!=1 ||
      chainTop+r-gridFirst(Page::chain,tools)>=barCount()) return;
  trackerTap(Page::chain,r,1);
  actionSong=*pSongRow;
  actionPhrase=barValue(chipnomadState->project,editRef,editRow);
  tools=Dock::chains;
  touchInvalidate();
}

static void detachPhrase() {
  auto& p=chipnomadState->project;
  if (!canMakeUnique(p)) return;
  tools=Dock::closed;
  auto result=makeUnique(p,actionSong,editTrack,editRow);
  if (result!=UniqueResult::changed) {
    if (result!=UniqueResult::unchanged)
      screenMessage(MESSAGE_TIME_ERROR,result==UniqueResult::noChain ? "No free chain":
        result==UniqueResult::noPhrase ? "No free phrase":"Cannot save undo");
    return;
  }
  projectModified=1;
  currentScreen->fullRedraw();
  appPublishProjectEdit();
}

static void pastePhrase(const PhraseCopy& clip,int target,bool duplicate) {
  tools=Dock::closed;
  int row=clip.paste(chipnomadState->project,chainId(),target,*pSongTrack,duplicate);
  if (row<0) { screenMessage(MESSAGE_TIME_ERROR,"No free row or phrase"); return; }
  *pChainRow=row;
  chainField=0;
  chainTop=row>=8 ? 7:0;
  projectModified=1;
  currentScreen->fullRedraw();
  appPublishProjectEdit();
}

static void phraseAction(int action) {
  tools=Dock::closed;
  if (action==5) return;
  if (action==4) { press(11); return; }
  if (editRow!=*pChainRow || editTrack!=*pSongTrack || editRef!=chainId() ||
      editRow<0 || editRow>=barCount()) return;
  auto& p=chipnomadState->project;
  if (action==0) {
    screenMessage(MESSAGE_TIME,phraseCopy.capture(p,editRef,editRow) ?
      "Phrase copied":"Select a phrase");
    return;
  }
  if (action==3) {
    // Remove only this reference. Other chains may still use the phrase.
    if (!writeBar(p,editRef,editRow,false,EMPTY_VALUE_16)) return;
  } else {
    PhraseCopy clip=phraseCopy;
    if (action==2 && !clip.capture(p,editRef,editRow)) {
      screenMessage(MESSAGE_TIME,"Select a phrase");
      return;
    }
    if (!clip.ready || (action==1 && barValue(p,editRef,editRow)!=EMPTY_VALUE_16)) {
      screenMessage(MESSAGE_TIME,"Copy, then paste in empty cell");
      return;
    }
    pastePhrase(clip,editRow,action==2);
    return;
  }
  projectModified=1;
  currentScreen->fullRedraw();
  appPublishProjectEdit();
}
