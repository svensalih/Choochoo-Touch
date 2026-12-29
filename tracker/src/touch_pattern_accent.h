#pragma once
#include "touch_reference.h"
#include "phrase_evolve.h"

namespace touch {
// Editor state only. The project receives ordinary per-row levels, never a
// generator or an extra gain stage. Bit 0 denotes the first step of the bar.
struct PatternAccent {
  enum Mode { Flat, Beat, Offbeat, Groups, Spread, Random, Count };
  static constexpr const char* names[]={"Flat","Beat","Offbeat","3+3+2","Spread","Random"};
  Mode mode=Flat;
  int amount=50;
  uint32_t seed=47;
  bool bypass=false;

  struct Result {
    uint16_t soft=0,kept=0;
    int low=0;
    int level(int i,int base) const { return i>=0 && i<16 && (soft&(1u<<i)) ? low:base; }
  };
  static uint32_t next(uint32_t x) {
    x^=x<<13;x^=x>>17;x^=x<<5;
    return x;
  }
  static int lower(int base,int percent) {
    if (base<=0) return 0;
    return std::max(1,int(std::lround(base*std::pow(10.,-.006*std::clamp(percent,0,100)))));
  }
  uint16_t strong(uint16_t target,int shift) const {
    if (mode==Flat) return target;
    uint16_t out=0;
    if (mode<=Groups) {
      const auto m=mode==Beat ? EvolveSettings::AccentBeat:
          mode==Offbeat ? EvolveSettings::AccentOffbeat:EvolveSettings::AccentGroups;
      for (int i=0;i<16;++i) if (EvolveAccent::marked(m,i)) out|=1u<<i;
      return out;
    }
    // Rotate the accents with the full figure. An X, an existing note or
    // a partial selection must not renumber the other hits.
    int rows[16],n=0;
    for (int i=0;i<16;++i) {
      int pos=(i+shift+16)%16;
      if (target&(1u<<pos)) rows[n++]=pos;
    }
    const int k=(n+2)/3;
    if (mode==Random) {
      auto x=seed;
      for (int i=n-1;i>0;--i) {
        x=next(x);
        std::swap(rows[i],rows[x%(i+1)]);
      }
    }
    for (int j=0;j<n;++j)
      if (mode==Random ? j<k:evolveFill::Euclid::pulse(n,k,0,j)) out|=1u<<rows[j];
    return out;
  }

  // An empty Volume inherits the track's last level. Cache only the facts
  // about existing rows. The last *new* hit can change while dragging Shift.
  uint16_t reset=0,inherits=0;
  bool protectEnd=false,variableEnd=false;
  static bool explicitLevel(const Phrase& ph,int i) {
    const auto& row=ph.rows[i];
    return row.volume!=EMPTY_VALUE_16 && !row.dynamics.rest &&
           !(ph.evolve.enabled() && ph.evolve.selected(i));
  }
  static bool usesLevel(const PhraseRow& row) {
    return (row.note!=EMPTY_VALUE_8 && row.note!=NOTE_OFF && row.volume==EMPTY_VALUE_16) ||
           RhythmReference::changesGrid(row);
  }
  static bool following(Project& p,int id,int t,int song,int bar,PlaybackMode mode,int& remaining) {
    // Loop on covers both the natural successor and wrap at the end of
    // the sequence. A repeat of the target itself is handled by the local scan.
    const int firstSong=song,firstBar=bar;
    CyclePhase phase{};
    while (playbackNextChainPosition(&p,t,mode,true,song,bar)) {
      const int dest=playbackResolvePhraseAt(&p,song,t,bar);
      if (dest>=PROJECT_MAX_PHRASES || dest==id || (song==firstSong && bar==firstBar)) return false;
      const auto& ph=p.phrases[dest];
      for (int j=0;j<ph.steps();++j) {
        if (--remaining<0) return true;
        const int i=ph.sourceStep(j,phase);
        if (usesLevel(ph.rows[i])) return true;
        if (explicitLevel(ph,i)) return false;
      }
      phase=ph.nextPhase(phase);
    }
    return false;
  }
  void scan(Project& p,int id,int song,int track,int bar) {
    reset=inherits=0;
    protectEnd=variableEnd=false;
    if (id<0 && (unsigned(song)>=PROJECT_MAX_LENGTH || unsigned(track)>=PROJECT_MAX_TRACKS ||
                 unsigned(bar)>=16)) { protectEnd=true;return; }
    const auto& ph=readPhrase(p,id);
    // With Cycle Continue a shorter preceding bar can rotate this bar.
    // If a successor depends on its level, the last source step is ambiguous.
    variableEnd=ph.cycle==16 && ph.continueCycle;
    for (int i=0;i<16;++i) {
      if (usesLevel(ph.rows[i])) inherits|=1u<<i;
      if (explicitLevel(ph,i)) reset|=1u<<i;
    }
    // The local loop can return to an existing note before the next addition.
    // begin() already excludes writes before a first inherited note.
    for (int i=0;i<16;++i) {
      if (inherits&(1u<<i)) { protectEnd=true;return; }
      if (reset&(1u<<i)) break;
    }
    int remaining=65536;
    auto unsafe=[&](int t,int s,int b) {
      return following(p,id,t,s,b,PlaybackMode::song,remaining) ||
             following(p,id,t,s,b,PlaybackMode::chain,remaining);
    };
    // A provisional bar has no ID yet. Include other uses of its parent chain.
    if (id<0 && unsafe(track,song,bar)) { protectEnd=true;return; }
    for (int s=0;s<PROJECT_MAX_LENGTH;++s) for (int t=0;t<PROJECT_MAX_TRACKS;++t) {
      if (p.song[s][t]==EMPTY_VALUE_16) continue;
      if (id<0) {
        if (p.song[s][t]==p.song[song][track] && unsafe(t,s,bar)) { protectEnd=true;return; }
        continue;
      }
      for (int b=0;b<playbackResolveLengthAt(&p,s,t);++b)
        if (playbackResolvePhraseAt(&p,s,t,b)==id && unsafe(t,s,b)) { protectEnd=true;return; }
    }
  }
  // Human varies strong and Flat hits too. Protect the last new level
  // feeding an inherited note independently of the selected accent mode.
  uint16_t protectedLevels(uint16_t added) const {
    if (variableEnd && protectEnd) return added;
    uint16_t keep=0;
    bool protect=protectEnd;
    for (int i=15;i>=0;--i) {
      const unsigned bit=1u<<i;
      if (added&bit) {
        if (protect) keep|=bit;
        protect=false;
      } else if (inherits&bit) protect=true;
      else if (reset&bit) protect=false;
    }
    return keep;
  }
  Result render(uint16_t target,int shift,uint16_t added,int base) const {
    Result out{0,0,base};
    if (mode==Flat || bypass || !added || amount<=0) return out;
    const uint16_t loud=strong(target,shift)&added;
    if (!loud || loud==added) return out;
    const int low=lower(base,amount);
    if (low==base) return out;
    const uint16_t weak=added&~loud;
    out.kept=protectedLevels(added)&weak;
    out.soft=weak&~out.kept;
    if (out.soft) out.low=low;
    return out;
  }
};
} // namespace touch
