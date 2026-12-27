#pragma once
#include "edit_history.h"
#include "pattern_utils.h"
#include "project_utils.h"
#include "touch_instrument_return.h"
#include <algorithm>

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
// Read-only track navigation. Follow the source step on a first visit, or
// return to a saved bar if its arrangement identity is still valid.
inline TrackCursor trackDestination(const Project& p,int song,int track,int bar,
                                    int step,int top,int field,const TrackCursor& saved) {
  int ref=p.song[song][track];
  int count=ref>=PROJECT_MAX_CHAINS ? 0:p.viewMode==ViewMode::simplified ?
    std::min(16,int(p.patterns[ref].length)):16;
  auto phraseAt=[&](int i) {
    if (i<0 || i>=count) return -1;
    int id=barValue(p,ref,i);
    return id<PROJECT_MAX_PHRASES ? id:-1;
  };
  if ((saved.bar<count || (!count && !saved.bar)) &&
      saved.matches(song,ref,phraseAt(saved.bar))) return saved;
  if (phraseAt(bar)<0) {
    bar=0;
    for (int i=0;i<count;++i)
      if (phraseAt(i)>=0) { bar=i; break; }
  }
  return {song,ref,bar,phraseAt(bar),step,top,field};
}

// Called only inside the first real edit, never while browsing. An existing
// chain can also be empty (for example after clearing its last reference).
inline bool createAtCursor(Project& p,int song,int track,int bar) {
  if (song<0 || song>=PROJECT_MAX_LENGTH || track<0 || track>=p.tracksCount ||
      track>=PROJECT_MAX_TRACKS || bar<0 || bar>=16) return false;
  int ref=p.song[song][track];
  if (ref==EMPTY_VALUE_16) return bar==0 && openCell(&p,song,track).created;
  bool simple=p.viewMode==ViewMode::simplified;
  if (ref>=(simple ? PROJECT_MAX_PATTERNS:PROJECT_MAX_CHAINS) ||
      (simple && bar>=p.patterns[ref].length) || barValue(p,ref,bar)!=EMPTY_VALUE_16) return false;
  int id=findEmptyPhraseForTrack(&p,track);
  if (id==EMPTY_VALUE_16 || !writeBar(p,ref,bar,false,id)) return false;
  phraseClear(&p.phrases[id]);
  return true;
}

// A single bar may be heard in multiple Song cells through a shared parent.
// Count stored references, including hidden bars, just like the slot allocator.
struct PhraseUsage {
  uint16_t parents[PROJECT_MAX_CHAINS]{};
  uint16_t phrases[PROJECT_MAX_PHRASES]{};

  explicit PhraseUsage(const Project& p) {
    for (const auto& row:p.song)
      for (auto ref:row)
        if (ref<PROJECT_MAX_CHAINS) ++parents[ref];
    for (const auto& chain:p.chains)
      for (auto row:chain.rows)
        if (row.phrase<PROJECT_MAX_PHRASES) ++phrases[row.phrase];
    for (const auto& pattern:p.patterns)
      for (auto bar:pattern.bars)
        if (bar.phrase<PROJECT_MAX_PHRASES) ++phrases[bar.phrase];
  }

  bool shared(int ref,int phrase) const {
    return ref>=0 && ref<PROJECT_MAX_CHAINS && phrase>=0 && phrase<PROJECT_MAX_PHRASES &&
           (parents[ref]>1 || phrases[phrase]>1);
  }
};

enum class UniqueResult { changed, unchanged, noChain, noPhrase, historyFailed };

// Detach exactly one Song -> Chain -> Phrase path. Reserve and capture every
// destination first so exhausting either pool leaves the whole song intact.
inline UniqueResult makeUnique(Project& p,int song,int track,int bar,const Phrase* replacement=nullptr,
                               const char* copyLabel="Save as Phrase") {
  if (song<0 || song>=PROJECT_MAX_LENGTH || track<0 || track>=p.tracksCount ||
      track>=PROJECT_MAX_TRACKS || bar<0 || bar>=16) return UniqueResult::unchanged;
  const bool simple=p.viewMode==ViewMode::simplified;
  int ref=p.song[song][track];
  if (ref>=PROJECT_MAX_CHAINS || (simple && bar>=p.patterns[ref].length))
    return UniqueResult::unchanged;
  int source=barValue(p,ref,bar);
  if (source>=PROJECT_MAX_PHRASES) return UniqueResult::unchanged;
  const PhraseUsage usage(p);
  if (!replacement && !usage.shared(ref,source)) return UniqueResult::unchanged;

  EditHistoryScope edit(replacement ? copyLabel:"Make unique");
  int dest=ref;
  if (usage.parents[ref]>1) {
    dest=simple ? findEmptyPatternForTrack(&p,track):findEmptyChainForTrack(&p,track);
    if (dest==EMPTY_VALUE_16) return UniqueResult::noChain;
    if (!editHistoryCapture(&p,EditObject::song)) return UniqueResult::historyFailed;
  }
  if (!editHistoryCapture(&p,simple ? EditObject::pattern:EditObject::chain,dest))
    return UniqueResult::historyFailed;
  int id=findEmptyPhraseForTrack(&p,track);
  if (id==EMPTY_VALUE_16) return UniqueResult::noPhrase;

  p.phrases[id]=replacement ? *replacement:p.phrases[source];
  if (simple) {
    if (dest!=ref) p.patterns[dest]=p.patterns[ref];
    p.patterns[dest].bars[bar].phrase=id;
  } else {
    if (dest!=ref) p.chains[dest]=p.chains[ref];
    p.chains[dest].rows[bar].phrase=id;
  }
  if (dest!=ref) p.song[song][track]=dest;
  return UniqueResult::changed;
}

// Snapshot the whole phrase including length. Instruments remain ordinary project references.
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
