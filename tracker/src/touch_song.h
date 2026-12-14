#pragma once
#include "edit_history.h"
#include "pattern_utils.h"
#include "project_utils.h"

namespace touch {
struct Destination { int bar; bool created; };

// Resolve first, publish last. In particular, failure to reserve a phrase
// must never leave a song reference pointing at an empty chain.
inline Destination openCell(Project* p, int row, int track) {
  if (!p || row < 0 || row >= PROJECT_MAX_LENGTH || track < 0 ||
      track >= p->tracksCount || track >= PROJECT_MAX_TRACKS) return {-1,false};
  const bool pattern = p->viewMode == ViewMode::simplified;
  auto& ref = p->song[row][track];
  if (ref != EMPTY_VALUE_16) {
    if (ref >= (pattern ? PROJECT_MAX_PATTERNS : PROJECT_MAX_CHAINS)) return {-1,false};
    const int count = pattern ? p->patterns[ref].length : 16;
    if (pattern && count > PROJECT_MAX_PATTERN_LENGTH) return {-1,false};
    for (int i=0; i<count; ++i) {
      auto id = pattern ? p->patterns[ref].bars[i].phrase : p->chains[ref].rows[i].phrase;
      if (id < PROJECT_MAX_PHRASES) return {i,false};
    }
    return {-1,false};
  }
  EditHistoryScope history("New song phrase");
  int slot = pattern ? findEmptyPatternForTrack(p,track) : findEmptyChainForTrack(p,track);
  if (slot == EMPTY_VALUE_16 || !editHistoryCapture(p,EditObject::song) ||
      (pattern && !editHistoryCapture(p,EditObject::pattern,slot))) return {-1,false};
  int phrase = findEmptyPhraseForTrack(p,track);
  if (phrase == EMPTY_VALUE_16) return {-1,false};
  phraseClear(&p->phrases[phrase]);
  if (pattern) {
    patternClear(&p->patterns[slot]);
    p->patterns[slot].length = 1;
    p->patterns[slot].bars[0].phrase = phrase;
  } else {
    chainClear(&p->chains[slot]);
    p->chains[slot].rows[0].phrase = phrase;
  }
  ref = slot;
  return {0,true};
}
}
