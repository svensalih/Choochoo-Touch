// The clipboard owns row data only. Phrase IDs intentionally stay shared.
static void chainAction(int action) {
  tools=Dock::closed;
  auto& p=chipnomadState->project;
  if (action==5 || editRow!=*pSongRow || editTrack!=*pSongTrack || editRef!=chainId()) return;
  if (action==4) { press(11); return; }
  if (action==3) {
    EditHistoryScope edit("Song highlight");
    if (!editHistoryCapture(EditObject::song)) return;
    p.songHighlight[editRow][editTrack]^=1;
    projectModified=1;
    return;
  }
  if (action==0) {
    if (chainCopy.capture(p,editRef)) screenMessage(MESSAGE_TIME,"Chain copied");
    return;
  }
  ChainCopy copy=chainCopy;
  if (action==2 && !copy.capture(p,editRef)) return;
  int row=copy.destination(p,editRow,editTrack,action==2);
  if (row<0) {
    screenMessage(MESSAGE_TIME,action==2 ? "No empty row below":"Copy, then paste in empty cell");
    return;
  }
  {
    EditHistoryScope edit(action==2 ? "Duplicate chain":"Paste chain");
    if (!editHistoryCapture(&p,EditObject::song)) return;
    bool simple=p.viewMode==ViewMode::simplified;
    int slot=simple ? findEmptyPatternForTrack(&p,editTrack):findEmptyChainForTrack(&p,editTrack);
    if (slot==EMPTY_VALUE_16) { screenMessage(MESSAGE_TIME_ERROR,"No free chain"); return; }
    if (!editHistoryCapture(&p,simple ? EditObject::pattern:EditObject::chain,slot)) return;
    if (simple) p.patterns[slot]=copy.pattern;
    else p.chains[slot]=copy.chain;
    p.song[row][editTrack]=slot;
    projectModified=1;
  }
  touchSelectSong(row,editTrack);
  songTop=std::clamp(songTop,std::max(0,row-closedRows(Page::song)+1),row);
  *pChainRow=chainTop=chainField=0;
  currentScreen->fullRedraw();
  appPublishProjectEdit();
}
