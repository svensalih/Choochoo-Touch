// Row operations live on the row number, separate from the Chain clipboard.
static void openSongRows(int r) {
  if (tools!=Dock::closed || !gridRow(Page::song,tools,r)) return;
  trackerTap(Page::song,r,0);
  rowRevision=editHistoryRevision();
  tools=Dock::songRows;
  songTop=std::max(songTop,editRow-visibleRows(Page::song,tools)+1);
  touchInvalidate();
}

static const char* songRowLabel(int r,int c) {
  static const char* items[]={"Repeat","Duplicate","Insert","Copy","Paste","Delete row","Undo","Redo","Done"};
  int i=(r-11)*3+c;
  if (RowAction(i)==RowAction::undo && !editHistoryCanUndo()) return "";
  if (RowAction(i)==RowAction::redo && !editHistoryCanRedo()) return "";
  if (RowAction(i)==RowAction::paste && (!rowCopy.ready || rowCopy.mode!=chipnomadState->project.viewMode))
    return "";
  return items[i];
}

static void songRowAction(RowAction op) {
  tools=Dock::closed;
  touchInvalidate();
  if (op==RowAction::done) return;
  if (op==RowAction::undo) { editHistoryUndo(); return; }
  if (op==RowAction::redo) { editHistoryRedo(); return; }
  if (editRow!=*pSongRow || editTrack!=*pSongTrack || rowRevision!=editHistoryRevision()) {
    screenMessage(MESSAGE_TIME,"Select row again");
    return;
  }
  auto& p=chipnomadState->project;
  switch (editSongRow(p,editRow,op,rowCopy)) {
    case RowResult::copied: screenMessage(MESSAGE_TIME,"Row %02d copied",editRow+1); return;
    case RowResult::empty: screenMessage(MESSAGE_TIME,"No chains on row"); return;
    case RowResult::full: screenMessage(MESSAGE_TIME_ERROR,"No room at end of Song"); return;
    case RowResult::noSlots: screenMessage(MESSAGE_TIME_ERROR,"Not enough free chains"); return;
    case RowResult::noCopy: screenMessage(MESSAGE_TIME,"Copy a row first"); return;
    case RowResult::failed: screenMessage(MESSAGE_TIME_ERROR,"Row unchanged"); return;
    case RowResult::changed: break;
  }
  int row=rowDestination(editRow,op);
  touchSelectSong(row,editTrack);
  songTop=std::clamp(songTop,std::max(0,row-closedRows(Page::song)+1),PROJECT_MAX_LENGTH-closedRows(Page::song));
  *pChainRow=chainTop=chainField=0;
  grooveboxDiscardUndo();
  appPublishProjectEdit();
  currentScreen->fullRedraw();
}
