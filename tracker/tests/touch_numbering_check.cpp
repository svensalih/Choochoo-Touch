// Android allocation with the real project functions, independent of the desktop banks.
#include "touch_song.h"
#include "touch_song_rows.h"
#include <cassert>
#include <cstdio>
#include <cstring>

EditHistoryScope::EditHistoryScope(const char*) {}
EditHistoryScope::~EditHistoryScope() {}
bool editHistoryCapture(Project*, EditObject, int) { return true; }

static Project p;
static void check(ViewMode mode) {
  p.viewMode=mode;
  p.tracksCount=PROJECT_MAX_TRACKS;
  for (auto& row:p.song) for (auto& cell:row) cell=EMPTY_VALUE_16;
  for (auto& id:p.patternToChainMap) id=EMPTY_VALUE_16;
  for (auto& id:p.chainToPatternMap) id=EMPTY_VALUE_16;
  for (auto& c:p.chains) chainClear(&c);
  for (auto& f:p.phrases) phraseClear(&f);
  for (auto& b:p.patterns) patternClear(&b);
  for (int t=0;t<PROJECT_MAX_TRACKS;++t) {
    int id=(t+1)*10;
    assert(touch::openCell(&p,0,t).created);
    assert(p.song[0][t]==id && touch::barValue(p,id,0)==id);
    touch::PhraseCopy copy;
    assert(copy.capture(p,id,0));
    assert(copy.paste(p,id,0,t,true)==1);
    assert(touch::barValue(p,id,1)==id+1);
    p.song[1][t]=id;
    assert(touch::makeUnique(p,1,t,0)==touch::UniqueResult::changed);
    assert(p.song[1][t]==id+1 && touch::barValue(p,id+1,0)==id+2);
    assert(touch::barValue(p,id+1,1)==id+1 && touch::barValue(p,id,0)==id);
  }
  touch::SongRowCopy rows;
  using touch::RowResult;
  using touch::RowAction;
  assert(touch::editSongRow(p,0,RowAction::duplicate,rows)==RowResult::changed);
  for (int t=0;t<PROJECT_MAX_TRACKS;++t) {
    int id=(t+1)*10;
    assert(p.song[0][t]==id && p.song[1][t]==id+2 && p.song[2][t]==id+1);
    assert(touch::barValue(p,id+2,0)==id && touch::barValue(p,id+2,1)==id+1);
  }
  assert(touch::editSongRow(p,1,RowAction::erase,rows)==RowResult::changed);
  for (int t=0;t<PROJECT_MAX_TRACKS;++t) {
    int id=(t+1)*10+2;
    if (mode==ViewMode::classic) chainClear(&p.chains[id]);
    else patternClear(&p.patterns[id]);
  }
  // Existing work in other tracks, inactive rows and named slots is retained.
  p.song[2][7]=22;
  p.chains[0].rows[15].phrase=23;
  p.patterns[0].bars[15].phrase=24;
  p.phrases[25].name[0]='A';
  assert(touch::openCell(&p,3,1).created);
  assert(p.song[3][1]==23 && touch::barValue(p,23,0)==26);
  assert(p.song[2][7]==22);
  for (int i=0;i<10;++i) {
    p.song[4+i][0]=10+i;
    p.phrases[10+i].name[0]='X';
  }
  assert(touch::openCell(&p,14,0).created);
  assert(p.song[14][0]==90 && touch::barValue(p,90,0)==90);
}
int main() {
  check(ViewMode::classic);
  check(ViewMode::simplified);
  bool slots[PROJECT_MAX_PHRASES]{};
  slots[20]=slots[0]=slots[1023]=true;
  assert(allocateTrackSlot(slots,1024,0)==1023);
  assert(allocateTrackSlot(slots,1024,0)==0);
  assert(allocateTrackSlot(slots,1024,0)==20);
  assert(allocateTrackSlot(slots,1024,0)==-1);
  puts("Android decimal track allocation passed");
}
