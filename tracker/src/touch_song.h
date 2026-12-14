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

namespace touch {
// A chain cell is a reference. Editing it never clears the referenced phrase.
inline int barValue(const Project& p,int ref,int bar,bool transpose=false) {
  if (ref<0 || ref>=PROJECT_MAX_CHAINS || bar<0 || bar>=16) return EMPTY_VALUE_16;
  if (p.viewMode==ViewMode::simplified) {
    auto& b=p.patterns[ref].bars[bar];
    return transpose ? int(int8_t(b.transpose)):int(b.phrase);
  }
  auto& b=p.chains[ref].rows[bar];
  return transpose ? int(int8_t(b.transpose)):int(b.phrase);
}

inline bool writeBar(Project& p,int ref,int bar,bool transpose,int value) {
  if (ref<0 || ref>=PROJECT_MAX_CHAINS || bar<0 || bar>=16) return false;
  if (transpose ? (value< -128 || value>127) :
      (value!=EMPTY_VALUE_16 && (value<0 || value>=PROJECT_MAX_PHRASES))) return false;
  bool pattern=p.viewMode==ViewMode::simplified;
  EditHistoryScope edit("Chain cell");
  if (!editHistoryCapture(&p,pattern ? EditObject::pattern:EditObject::chain,ref)) return false;
  if (pattern) {
    auto& pat=p.patterns[ref];
    if (bar>=pat.length) return false;
    if (transpose) pat.bars[bar].transpose=uint8_t(value);
    else pat.bars[bar].phrase=value;
  } else {
    auto& row=p.chains[ref].rows[bar];
    if (transpose) row.transpose=uint8_t(value);
    else row.phrase=value;
  }
  return true;
}
}

namespace touch {
// Snapshot all 16 steps. Instruments remain ordinary project references.
struct PhraseCopy {
  Phrase data{};
  int transpose=0;
  bool ready=false;

  bool capture(const Project& p,int ref,int row) {
    int id=barValue(p,ref,row);
    if (id>=PROJECT_MAX_PHRASES) return false;
    data=p.phrases[id];
    transpose=barValue(p,ref,row,true);
    ready=true;
    return true;
  }

  int paste(Project& p,int ref,int row,int track,bool duplicate) const {
    if (!ready || ref<0 || ref>=PROJECT_MAX_CHAINS || track<0 || track>=p.tracksCount ||
        row<0 || row>=16) return -1;
    bool simple=p.viewMode==ViewMode::simplified;
    int count=simple ? p.patterns[ref].length:16;
    if (duplicate) {
      ++row;
      while (row<count && row<16 && barValue(p,ref,row)!=EMPTY_VALUE_16) ++row;
    }
    // Append at most one bar. Never overwrite hidden pattern data.
    if (row>=16 || row>count || barValue(p,ref,row)!=EMPTY_VALUE_16 ||
        (row==count && barValue(p,ref,row,true)!=0)) return -1;
    EditHistoryScope edit(duplicate ? "Duplicate phrase":"Paste phrase");
    if (!editHistoryCapture(&p,simple ? EditObject::pattern:EditObject::chain,ref)) return -1;
    int id=findEmptyPhraseForTrack(&p,track);
    if (id==EMPTY_VALUE_16) return -1;
    p.phrases[id]=data;
    if (simple) {
      if (row==count) ++p.patterns[ref].length;
      p.patterns[ref].bars[row]={uint16_t(id),uint8_t(transpose)};
    } else p.chains[ref].rows[row]={uint16_t(id),uint8_t(transpose)};
    return row;
  }
};
}
