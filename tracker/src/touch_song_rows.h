#pragma once

#include "touch_chain.h"
#include "edit_history.h"
#include "pattern_utils.h"
#include "project_utils.h"
#include <algorithm>

namespace touch {
// A row clipboard snapshots the order, transposition, names and highlights.
// Phrase contents are shared, just as when copying an individual Chain.
struct SongRowCopy {
  ChainCopy tracks[PROJECT_MAX_TRACKS]{};
  uint8_t marks[PROJECT_MAX_TRACKS]{};
  ViewMode mode{};
  bool ready=false;

  bool capture(const Project& p,int row) {
    if (row<0 || row>=PROJECT_MAX_LENGTH) return false;
    SongRowCopy next;
    next.mode=p.viewMode;
    for (int t=0;t<PROJECT_MAX_TRACKS;++t) {
      next.marks[t]=p.songHighlight[row][t];
      auto ref=p.song[row][t];
      if (ref==EMPTY_VALUE_16) continue;
      if (!next.tracks[t].capture(p,ref)) return false;
      next.ready=true;
    }
    if (!next.ready) return false;
    *this=next;
    return true;
  }
};

enum class RowAction { repeat, duplicate, insert, copy, paste, erase, undo, redo, done };
enum class RowResult { changed, copied, empty, full, noSlots, noCopy, failed };
inline bool rowOccupied(const Project& p,int row) {
  for (int t=0;t<PROJECT_MAX_TRACKS;++t)
    if (p.song[row][t]!=EMPTY_VALUE_16 || p.songHighlight[row][t]) return true;
  return false;
}
inline int rowDestination(int row,RowAction op) {
  return row + (op==RowAction::repeat || op==RowAction::duplicate);
}

inline RowResult editSongRow(Project& p,int row,RowAction op,SongRowCopy& clipboard) {
  if (row<0 || row>=PROJECT_MAX_LENGTH || op>RowAction::erase) return RowResult::failed;
  if (op==RowAction::copy)
    return clipboard.capture(p,row) ? RowResult::copied:RowResult::empty;
  if (op==RowAction::paste && (!clipboard.ready || clipboard.mode!=p.viewMode))
    return RowResult::noCopy;
  const int dest=rowDestination(row,op);
  constexpr int last=PROJECT_MAX_LENGTH-1;
  if (dest>last) return RowResult::full;
  const bool shift=op!=RowAction::erase && (op!=RowAction::paste || rowOccupied(p,dest));
  if (shift && rowOccupied(p,last)) return RowResult::full;
  SongRowCopy source;
  if ((op==RowAction::duplicate || op==RowAction::repeat) && !source.capture(p,row))
    return RowResult::empty;
  const auto& data=op==RowAction::paste ? clipboard:source;
  const bool clone=op==RowAction::duplicate || op==RowAction::paste;
  const bool simple=p.viewMode==ViewMode::simplified;
  int slots[PROJECT_MAX_TRACKS];
  std::fill_n(slots,PROJECT_MAX_TRACKS,-1);
  // Reserve the entire row locally before touching history or the project.
  // Two tracks sharing a source must never receive the same destination.
  if (clone) {
    static_assert(PROJECT_MAX_CHAINS==PROJECT_MAX_PATTERNS);
    bool available[PROJECT_MAX_CHAINS];
    if (simple) collectFreePatternSlots(&p,available);
    else collectFreeChainSlots(&p,available);
    for (int t=0;t<PROJECT_MAX_TRACKS;++t) if (data.tracks[t].ready) {
      slots[t]=allocateTrackSlot(available,PROJECT_MAX_CHAINS,t);
      if (slots[t]<0) return RowResult::noSlots;
    }
  }
  static const char* labels[]={"Repeat row","Duplicate row","Insert row","Copy row","Paste row","Delete row"};
  EditHistoryScope edit(labels[int(op)]);
  if (!editHistoryCapture(&p,EditObject::song)) return RowResult::failed;
  for (int id:slots)
    if (id>=0 && !editHistoryCapture(&p,simple ? EditObject::pattern:EditObject::chain,id))
      return RowResult::failed;

  auto moveRow=[&](int to,int from) {
    std::copy_n(p.song[from],PROJECT_MAX_TRACKS,p.song[to]);
    std::copy_n(p.songHighlight[from],PROJECT_MAX_TRACKS,p.songHighlight[to]);
  };
  if (op==RowAction::erase) {
    for (int i=row;i<last;++i) moveRow(i,i+1);
    std::fill_n(p.song[last],PROJECT_MAX_TRACKS,EMPTY_VALUE_16);
    std::fill_n(p.songHighlight[last],PROJECT_MAX_TRACKS,0);
  } else {
    if (shift) for (int i=last;i>dest;--i) moveRow(i,i-1);
    for (int t=0;t<PROJECT_MAX_TRACKS;++t) {
      int id=slots[t];
      if (id>=0) {
        if (simple) p.patterns[id]=data.tracks[t].pattern;
        else p.chains[id]=data.tracks[t].chain;
      }
      p.song[dest][t]=op==RowAction::repeat ? p.song[row][t]:(id<0 ? EMPTY_VALUE_16:id);
      p.songHighlight[dest][t]=data.marks[t];
    }
  }
  return RowResult::changed;
}
}
