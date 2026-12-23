#pragma once
#include "touch_song.h"
#include <cstdio>
#include <cstring>

namespace touch {
inline bool validArrangementName(const char* text) {
  return text && std::strlen(text)<ARRANGEMENT_NAME_SIZE &&
         !text[std::strspn(text," ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789_-")];
}

struct TrackNameEdit {
  int track=-1;
  uint64_t revision=0;

  bool apply(Project& p,const char* text) {
    int t=track;
    track=-1;
    if (t<0 || t>=PROJECT_MAX_TRACKS || t>=p.tracksCount || revision!=editHistoryRevision() ||
        !validArrangementName(text) || !std::strcmp(p.trackNames[t],text)) return false;
    EditHistoryScope edit("Name track");
    if (!editHistoryCapture(&p,EditObject::trackName,t)) return false;
    std::memset(p.trackNames[t],0,sizeof(p.trackNames[t]));
    std::memcpy(p.trackNames[t],text,std::strlen(text));
    return true;
  }
};

// This list is a set of references, not a clipboard. Keep the first playable
// location for editing, preferring the destination track over other tracks.
struct Arrangement {
  struct Source {
    int song=-1,track=-1,bar=-1;
  };
  struct Item {
    int id=-1;
    Source source;
  };
  static constexpr int visible=10;
  Item items[PROJECT_MAX_PHRASES];
  int count=0,top=0,selected=-1,unplaced=-1;
  bool active=false,phrase=false,listening=false,sharedParent=false;
  bool choosingRest=false;
  int suggestedRest=0; // whole bars for the original quick choices
  int suggestedSteps=0;
  int song=0,track=0,bar=0,parent=-1,original=-1;
  uint64_t revision=0;

  static int bars(const Project& p,int ref) {
    if (ref<0 || ref>=PROJECT_MAX_CHAINS) return 0;
    int limit=p.viewMode==ViewMode::simplified ? std::min(16,int(p.patterns[ref].length)):16;
    int n=0;
    while (n<limit && barValue(p,ref,n)<PROJECT_MAX_PHRASES) ++n;
    return n;
  }

  bool canRest() const { return active && !phrase && original==EMPTY_VALUE_16; }

  // Only infer a duration when all populated tracks agree. A blank row
  // and a row with an unplayable reference both need an explicit choice.
  static int chainSteps(const Project& p,int ref,bool predictable=false) {
    int total=0;
    const int count=bars(p,ref);
    for (int i=0;i<count;++i) {
      auto& ph=p.phrases[barValue(p,ref,i)];
      if (predictable) for (int r=0;r<(ph.cycle ? ph.cycle:ph.steps());++r)
        for (auto fx:ph.rows[r].fx) if (fx.command==fxHOP) return 0;
      total+=ph.steps();
    }
    return total;
  }
  static int restSteps(const Project& p,int row) {
    int length=0;
    for (int t=0;t<p.tracksCount && t<PROJECT_MAX_TRACKS;++t) {
      int ref=p.song[row][t];
      if (ref==EMPTY_VALUE_16) continue;
      int n=chainSteps(p,ref,true);
      if (!n || (length && n!=length)) return 0;
      length=n;
    }
    return length;
  }

  static int restSuggestion(const Project& p,int row) {
    int steps=restSteps(p,row);
    return steps%16 ? 0:steps/16;
  }

  // A Rest is ordinary editable music. Never hide a newly entered note,
  // instrument or effect behind a stale Rest label in the Song grid.
  static int restDuration(const Project& p,int ref) {
    if (ref<0 || ref>=PROJECT_MAX_CHAINS) return 0;
    auto name=p.viewMode==ViewMode::simplified ? p.patterns[ref].name:p.chains[ref].name;
    if (std::strcmp(name,"Rest")) return 0;
    const int n=bars(p,ref);
    for (int i=0;i<n;++i) {
      const auto& ph=p.phrases[barValue(p,ref,i)];
      for (int j=0;j<ph.steps();++j) {
        const auto& step=ph.rows[j];
        if (step.note!=(!i && !j ? NOTE_OFF:EMPTY_VALUE_8) ||
            step.instrument!=EMPTY_VALUE_8 || step.volume!=EMPTY_VALUE_16 ||
            step.timing || step.swing) return 0;
        for (auto fx:step.fx) if (fx.command!=FX_ID_EMPTY) return 0;
      }
    }
    return chainSteps(p,ref);
  }
  static int restLength(const Project& p,int ref) {
    const int steps=restDuration(p,ref);
    return steps%16 ? 0:steps/16;
  }

  bool placeRest(Project& p,int n) {
    return n>=1 && n<=16 && placeRestSteps(p,16*n);
  }
  bool placeRestSteps(Project& p,int steps) {
    if (!canRest() || !matches(p,song,track,bar) || steps<1 || steps>16*PHRASE_STEPS) return false;
    // Keep the 7h representation for ordinary whole-bar rests. The first
    // phrase holds any remainder, followed by identical full blank phrases.
    const int block=steps%16 || steps>256 ? PHRASE_STEPS:16;
    const int n=(steps+block-1)/block;
    const bool simple=p.viewMode==ViewMode::simplified;
    // Reserve all destinations before writing. Release once on the first
    // step, then share a blank phrase only within this rest.
    bool freePhrases[PROJECT_MAX_PHRASES];
    collectFreePhraseSlots(&p,freePhrases);
    int first=allocateTrackSlot(freePhrases,PROJECT_MAX_PHRASES,track);
    int blank=n>1 ? allocateTrackSlot(freePhrases,PROJECT_MAX_PHRASES,track):first;
    if (first<0 || blank<0) return false;
    EditHistoryScope edit("Insert rest");
    int ref=simple ? findEmptyPatternForTrack(&p,track):findEmptyChainForTrack(&p,track);
    if (ref==EMPTY_VALUE_16 || !editHistoryCapture(&p,EditObject::song) ||
        (simple && !editHistoryCapture(&p,EditObject::pattern,ref)) ||
        !editHistoryCapture(&p,EditObject::phrase,first) ||
        (n>1 && !editHistoryCapture(&p,EditObject::phrase,blank))) return false;
    phraseClear(&p.phrases[first]);
    p.phrases[first].rows[0].note=NOTE_OFF;
    p.phrases[first].length=steps-(n-1)*block;
    if (n>1) {
      phraseClear(&p.phrases[blank]);
      p.phrases[blank].length=block;
    }
    if (simple) {
      auto& pat=p.patterns[ref];
      patternClear(&pat);
      std::strcpy(pat.name,"Rest");
      pat.length=n;
      for (int i=0;i<n;++i) pat.bars[i].phrase=i ? blank:first;
    } else {
      auto& chain=p.chains[ref];
      chainClear(&chain);
      std::strcpy(chain.name,"Rest");
      for (int i=0;i<n;++i) chain.rows[i].phrase=i ? blank:first;
    }
    p.song[song][track]=ref;
    return true;
  }

  int limit() const { return phrase ? PROJECT_MAX_PHRASES:PROJECT_MAX_CHAINS; }
  int idAt(int row) const {
    if (choosingRest) return -1;
    int index=top+row-3;
    return row>=3 && row<3+visible && index>=0 && index<count ? items[index].id:-1;
  }
  int maxTop() const { return std::max(0,count-visible); }
  bool matches(const Project& p,int row,int t,int b) const {
    return active && revision==editHistoryRevision() && song==row && track==t &&
           track<p.tracksCount && (!phrase || bar==b) && p.song[song][track]==parent &&
           (!phrase || barValue(p,parent,bar)==original);
  }
  const char* name(const Project& p,int id) const {
    if (id<0 || id>=limit()) return "";
    if (phrase) return p.phrases[id].name;
    return p.viewMode==ViewMode::simplified ? p.patterns[id].name:p.chains[id].name;
  }
  bool rename(Project& p,int id,const char* text) {
    if (!active || id<0 || id>=limit() || !validArrangementName(text)) return false;
    bool simple=p.viewMode==ViewMode::simplified;
    auto* label=phrase ? p.phrases[id].name:simple ? p.patterns[id].name:p.chains[id].name;
    if (!std::strcmp(text,label)) return true;
    {
      EditHistoryScope edit(phrase ? "Name phrase":"Name chain");
      if (!editHistoryCapture(&p,phrase ? EditObject::phrase:
                              simple ? EditObject::pattern:EditObject::chain,id)) return false;
      std::memset(label,0,ARRANGEMENT_NAME_SIZE);
      std::memcpy(label,text,std::strlen(text));
    }
    revision=editHistoryRevision();
    return true;
  }
  bool open(Project& p,bool pickPhrase,int row,int t,int b) {
    active=false;
    if (row<0 || row>=PROJECT_MAX_LENGTH || t<0 || t>=PROJECT_MAX_TRACKS ||
        t>=p.tracksCount || (pickPhrase && (b<0 || b>=16))) return false;
    song=row; track=t; bar=pickPhrase ? b:0; phrase=pickPhrase;
    parent=p.song[row][t];
    if (parent!=EMPTY_VALUE_16 && parent>=PROJECT_MAX_CHAINS) return false;
    if (phrase && parent==EMPTY_VALUE_16 && bar!=0) return false;
    if (phrase && parent!=EMPTY_VALUE_16 && p.viewMode==ViewMode::simplified &&
        bar>=p.patterns[parent].length &&
        (bar!=p.patterns[parent].length || barValue(p,parent,bar)!=EMPTY_VALUE_16 ||
         barValue(p,parent,bar,true)!=0)) return false;
    original=phrase ? barValue(p,parent,bar):parent;
    selected=original<limit() ? original:-1;
    sharedParent=phrase && parent!=EMPTY_VALUE_16 && viewModeIsUsedElsewhere(&p,parent,t,row);
    count=top=0;
    unplaced=-1;
    listening=false;
    revision=editHistoryRevision();
    bool seen[PROJECT_MAX_PHRASES]{},visited[PROJECT_MAX_CHAINS]{};
    auto add=[&](int id,Source source) {
      if (id<0 || id>=limit() || seen[id]) return;
      seen[id]=true;
      items[count++]={id,source};
    };
    auto visit=[&](int r,int tr) {
      int ref=p.song[r][tr];
      if (ref>=PROJECT_MAX_CHAINS || visited[ref]) return;
      visited[ref]=true;
      if (!phrase) { add(ref,{r,tr,0}); return; }
      int length=p.viewMode==ViewMode::simplified ? std::min(16,int(p.patterns[ref].length)):16;
      for (int i=0;i<length;++i) add(barValue(p,ref,i),{r,tr,i});
    };
    if (selected>=0) add(selected,{row,t,bar});
    visit(row,t);
    for (int r=0;r<PROJECT_MAX_LENGTH;++r) visit(r,t);
    for (int tr=0;tr<std::min(PROJECT_MAX_TRACKS,p.tracksCount);++tr)
      if (tr!=t) for (int r=0;r<PROJECT_MAX_LENGTH;++r) visit(r,tr);
    // Keep unplaced music recoverable after Clear, without listing every
    // unused slot. A gap at the start of a chain does not erase later bars.
    for (int id=0;id<limit();++id) {
      if (seen[id]) continue;
      if (phrase ? !phraseIsEmpty(&p,id) : p.viewMode==ViewMode::simplified ?
          !patternIsEmpty(&p,id):!chainIsEmpty(&p,id)) add(id,{});
    }
    active=true;
    choosingRest=false;
    suggestedSteps=canRest() ? restSteps(p,row):0;
    suggestedRest=suggestedSteps%16 ? 0:suggestedSteps/16;
    return true;
  }

  // Place by reference. A missing parent and a new Phrase must be undone
  // together. Preserve transposition and never overwrite a hidden bar.
  bool placePhrase(Project& p,int id,bool create=false) {
    if (!phrase || !matches(p,song,track,bar) ||
        (!create && (id<0 || id>=PROJECT_MAX_PHRASES))) return false;
    const bool simple=p.viewMode==ViewMode::simplified;
    EditHistoryScope edit("Place phrase");
    int ref=parent;
    if (parent==EMPTY_VALUE_16) {
      ref=simple ? findEmptyPatternForTrack(&p,track):findEmptyChainForTrack(&p,track);
      if (ref==EMPTY_VALUE_16 || !editHistoryCapture(&p,EditObject::song)) return false;
    }
    if (!editHistoryCapture(&p,simple ? EditObject::pattern:EditObject::chain,ref)) return false;
    if (create) {
      id=findEmptyPhraseForTrack(&p,track);
      if (id==EMPTY_VALUE_16) return false;
      phraseClear(&p.phrases[id]);
    }
    if (simple) {
      auto& pat=p.patterns[ref];
      if (parent==EMPTY_VALUE_16) { patternClear(&pat); pat.length=1; }
      if (bar==pat.length) ++pat.length;
      pat.bars[bar].phrase=id;
    } else p.chains[ref].rows[bar].phrase=id;
    p.song[song][track]=ref;
    return true;
  }
};
}
