#pragma once
#include "touch_pattern_accent.h"
#include "touch_pattern_groove.h"
#include "touch_pattern_human.h"

namespace touch {
// Editor-side only. Generate placements once per gesture, always relative to
// the original selection. No random decisions, pointers or work in playback.
struct RhythmSuggestions {
  enum Style { Even, Push, Answer, Between, With, Offbeat, Backbeat, Tresillo, Cinquillo, DoubleTresillo, Euclidean, Total };
  // One-based steps, always anchored at the start of the bar. A selection
  // restricts where we can write, never where the pattern starts.
  struct Figure {
    const char* name;
    int rows[6];
  };
  static constexpr Figure figures[]={
    {"Offbeat",{3,7,11,15}}, {"Backbeat",{5,13}},
    {"Tresillo",{1,7,13}}, {"Cinquillo",{1,5,7,11,13}},
    {"Double tresillo",{1,4,7,10,13,15}}
  };
  static_assert(sizeof(figures)/sizeof(*figures)==Euclidean-Offbeat);
  static bool supportsPatterns(const Phrase& ph) {
    return ph.steps()==16 && (!ph.cycle || ph.cycle==16);
  }
  bool fixed=false,compare=false;
  int shift=0,grid=16,hits=3;
  PatternAccent accent;
  PatternGroove groove;
  PatternHuman human;
  // Flat A/B changes only the levels. Derive Soft only from the actual
  // protected accent pattern before the temporary comparison.
  StepMask softHits() const {
    if (!accent.bypass) return StepMask(levels().soft);
    auto active=accent;
    active.bypass=false;
    return StepMask(active.render(target(style).bits[0],shift,added().bits[0],sounds[sound].level).soft);
  }
  StepMask candidates() const { return groove.softOnly ? softHits():added(); }
  // A hint only. Shift, X and changes in Accent must never switch divisions.
  int suggestedDivision() const {
    const auto mask=candidates();
    const auto a=PatternGroove::affected(PatternGroove::Swing8,mask);
    const auto b=PatternGroove::affected(PatternGroove::Swing16,mask);
    if (!a && !b) return 0;
    return __builtin_popcount(a.bits[0])>__builtin_popcount(b.bits[0]) ? 8:16;
  }
  StepMask timed() const {
    if (!fixed || !groove.active() || groove.status!=PatternGroove::Ready || !added()) return {};
    if (!groove.swing()) return candidates();
    if (groove.inherited!=PatternGroove::NoSwing) return {};
    return PatternGroove::affected(groove.mode,candidates());
  }
  bool humanActive() const {
    return fixed && human.amount>0 && !human.bypass && !groove.bypass;
  }
  bool needsClock() const { return groove.active() || humanActive(); }
  StepMask humanHits() const {
    if (!humanActive() || groove.status!=PatternGroove::Ready) return {};
    return human.softOnly ? softHits():added();
  }
  bool grooveMissing() const { return fixed && groove.active() && added() && !timed(); }
  bool humanMissing() const { return humanActive() && added() && !humanHits(); }
  bool blocked() const {
    return grooveMissing() || humanMissing() ||
        (added() && needsClock() && groove.collision);
  }
  bool comparing() const { return compare || accent.bypass || groove.bypass || human.bypass; }
  void hearDraft() { compare=accent.bypass=groove.bypass=human.bypass=false; }

  // Use identical offsets for the guard, preview grid and committed pattern.
  // Swing itself stays tempo-relative in row.swing.
  struct Changes {
    StepMask groove,human,keep;
    PatternAccent::Result mix;
  };
  Changes changes() const {
    Changes out{timed(),{},{},levels()};
    if (!groove.active() || out.groove) out.human=humanHits();
    if (out.human) out.keep=StepMask(accent.protectedLevels(added().bits[0]));
    return out;
  }
  int hitLevel(int i,const Changes& edit) const {
    const int base=sounds[sound].level;
    const int level=edit.mix.level(i,base);
    if (!edit.human.has(i) || edit.keep.has(i)) return level;
    return human.level(i,level,base,edit.mix.soft ? edit.mix.low:base);
  }
  int newOffset(int i,const Changes& edit,bool includeSwing=true) const {
    const bool shift=edit.groove.has(i) && (includeSwing || !groove.swing());
    return (shift ? groove.micros():0)+(edit.human.has(i) ? human.micros(i):0);
  }
  Changes audibleChanges() const {
    auto edit=changes();
    if (groove.collision) edit.groove=edit.human={};
    return edit;
  }
  PatternAccent::Result levels() const {
    if (!fixed || !soundCount) return {};
    return accent.render(target(style).bits[0],shift,added().bits[0],sounds[sound].level);
  }
  bool shuffleAccent() {
    const auto before=levels().soft;
    const auto saved=accent.seed;
    for (int n=0;n<64;++n) {
      accent.seed=PatternAccent::next(accent.seed);
      const auto after=levels().soft;
      if (after && after!=before) return true;
    }
    accent.seed=saved;
    return false;
  }
  // Grid defines the available pulse positions before rotation. Shift is
  // always in Phrase steps, even on a quarter-note grid.
  StepMask target(int figure) const {
    StepMask out;
    auto mark=[&](int i) { out|=StepMask::single((i+shift+16)%16); };
    if (figure==Euclidean) {
      if ((grid!=4 && grid!=8 && grid!=16) || hits<1 || hits>grid) return {};
      for (int i=0;i<grid;++i)
        if (evolveFill::Euclid::pulse(grid,hits,0,i)) mark(i*(16/grid));
    } else if (figure>=Offbeat && figure<Euclidean) {
      for (int r:figures[figure-Offbeat].rows) if (r) mark(r-1);
    }
    return out;
  }
  struct Sound {
    int note=-1,instrument=-1,level=100,slice=-1;
    float tail=1;
    PhraseRow asRow() const {
      PhraseRow row{};
      row.note=note;row.instrument=instrument;row.volume=level;
      for (auto& fx:row.fx) fx={FX_ID_EMPTY,0};
      if (slice>=0) row.fx[0]={fxSLI,uint8_t(slice)};
      return row;
    }
    bool operator==(const Sound& b) const {
      return note==b.note && instrument==b.instrument && level==b.level && slice==b.slice;
    }
  };
  Sound sounds[PHRASE_STEPS+1];
  int soundCount=0,sound=0;
  int start=0,end=0,limit=0,capacity=0,amount=0,style=Even;
  StepMask written,available,excluded,patterns[Total];
  RhythmReference reference;
  bool linked() const { return reference.state==RhythmReference::Ready; }
  bool relative() const { return style==Between || style==With; }
  int addedCount() const {
    const auto mask=added();
    int n=0;
    for (int i=start;i<end;++i) n+=mask.has(i);
    return n;
  }
  void setReference(const RhythmReference& ref) {
    reference=ref;
    // Keep an explicit choice across track changes. Never substitute an
    // unrelated rhythm when the selected relationship has no legal steps.
    if (!linked() && relative()) style=-1;
    rebuild();
    if (linked() && !relative()) {
      style=has(Between) || !has(With) ? Between:With;
      checkTails();
    }
  }

  void remember(Sound v) {
    for (int i=0;i<soundCount;i++) if (sounds[i]==v) return;
    if (soundCount<=PHRASE_STEPS) sounds[soundCount++]=v;
  }
  // An explicit Slice command can address a chop above the pitch table.
  // Never clone a source row's timing, automation, EQ, cut, or effects.
  void capture(const Project& p,const PhraseRow& row) {
    if (!RhythmReference::playable(p,row.instrument) || !row.volume || row.volume>PHRASE_VOLUME_MAX ||
        row.dynamics.cut.valid() || row.dynamics.held.valid()) return;
    Sound v{row.note,row.instrument,row.volume};
    for (auto fx:row.fx) if (fx.command==fxSLI) {
      const auto& inst=p.instruments[v.instrument];
      if (v.slice>=0 || inst.type!=InstrumentType::Sample ||
          fx.value>sampleDecodeSliceCount(inst.chip.sample.slice)) return;
      v.slice=fx.value;
    }
    remember(v);
  }
  // Approximate straight steps at the source rate. Pitch, envelopes and
  // row effects can change what is actually audible. Cache outside drags.
  static float nominalSteps(const Project& p,const PhraseRow& row,int transpose) {
    if (row.note>=p.pitchTable.length || !RhythmReference::playable(p,row.instrument)) return 1;
    const auto& inst=p.instruments[row.instrument];
    if (inst.type!=InstrumentType::Sample || !inst.chip.sample.sampleRate) return 1;
    const auto& sample=inst.chip.sample;
    const int slices=sampleActsAsSliced(&sample) ? sampleDecodeSliceCount(sample.slice):0;
    const int chop=slices ? sampleMotion::originalIndex(sample,inst,row,p.pitchTable.length,transpose):0;
    const auto w=samplePlaybackWindow(sample,sample.start,sample.end,slices,chop);
    return w.last>w.first ? (w.last-w.first)*p.tickRate/(6.f*sample.sampleRate):1;
  }
  float tails[PHRASE_STEPS]{};
  bool tailRisk=false,wrapTails=true;
  int tailFrom=0,tailTo=0;
  PatternGroove::Availability clockStatus(Project& p,const PlaybackTrackState* live) const {
    return soundCount ? groove.available(p,sounds[sound].asRow(),live):PatternGroove::Sound;
  }
  void checkTails() {
    tailRisk=groove.collision=false;
    const auto add=added();
    if (!add) return;
    const auto edit=changes();
    auto offset=[&](int i) {
      return !fixed ? 0.f:groove.baseUs[i]+newOffset(i,edit);
    };
    for (int i=0;i<limit;++i) {
      const bool proposed=add.has(i);
      const float length=proposed ? sounds[sound].tail:tails[i];
      if (length<=0) continue;
      // Only the next retrigger on this track can interrupt this sound.
      // Compare both endpoints, including the final step across the seam.
      for (int j=i+1;j<=i+limit;++j) {
        const bool outside=j>=limit && !wrapTails;
        const int to=outside ? groove.nextStep:j%limit;
        if (to<0) break;
        if (!outside && !tails[to] && !add.has(to)) continue;
        if (!proposed && (outside || !add.has(to))) break;
        const int steps=outside ? limit-i+to:j-i;
        const float delta=(outside ? groove.nextUs:offset(to))-offset(i);
        const float gap=steps+(groove.stepUs>0 ? delta/groove.stepUs:0);
        const bool conflict=gap<=0 && (newOffset(i,edit) || (!outside && newOffset(to,edit)));
        if (conflict || (!tailRisk && gap<length)) {
          tailFrom=i+1;tailTo=to+1;tailRisk=true;
          if (conflict) { groove.collision=true;return; }
        }
        break;
      }
    }
  }
  void begin(const Project& p,const Phrase& ph,StepMask selection,int current,int transpose=0,bool barPatterns=false) {
    *this={};
    fixed=barPatterns;
    if (fixed) {
      style=-1; // Hear the original until a figure is chosen.
      if (!supportsPatterns(ph)) return;
    }
    limit=ph.cycle ? std::min(int(ph.cycle),ph.steps()):ph.steps();
    start=limit;
    // Do not insert before a note that would inherit a different level or
    // instrument. Include the transition back to the first note in the loop.
    bool inherited=false;
    for (int i=0;i<limit;++i) {
      const auto& r=ph.rows[i];
      if (r.note!=EMPTY_VALUE_8) {
        inherited=r.instrument==EMPTY_VALUE_8 || r.volume==EMPTY_VALUE_16;
        break;
      }
    }
    for (int i=limit-1;i>=0;--i) {
      const auto& r=ph.rows[i];
      if (r.note!=EMPTY_VALUE_8)
        inherited=r.instrument==EMPTY_VALUE_8 || r.volume==EMPTY_VALUE_16;
      if (r.note!=EMPTY_VALUE_8 && !r.dynamics.rest)
        tails[i]=nominalSteps(p,r,transpose);
      if (!selection.has(i)) continue;
      start=i;end=std::max(end,i+1);
      if (r.note<p.pitchTable.length && !r.dynamics.rest && r.volume)
        written|=StepMask::single(i);
      if (!inherited && evolveFill::blank(r) && !ph.evolve.protectedHit(i) &&
          !(ph.evolve.enabled() && (ph.evolve.selected(i) || ph.evolve.fill.range.has(i)))) {
        available|=StepMask::single(i); ++capacity;
      }
    }
    int own=0;
    for (int i=start;i<end;++i) if (written.has(i)) { ++own;capture(p,ph.rows[i]); }
    if (RhythmReference::playable(p,current)) {
      const auto& inst=p.instruments[current];
      const bool sliced=inst.type==InstrumentType::Sample && sampleActsAsSliced(&inst.chip.sample);
      remember({sliced ? 0:sampleRoot(p.pitchTable),current,100});
    }
    for (int i=0;i<soundCount;++i)
      sounds[i].tail=nominalSteps(p,sounds[i].asRow(),transpose);
    amount=std::min(capacity,std::max(1,(end-start+3)/4-own/2));
    rebuild();
  }

  bool freeAt(int i) const { return available.has(i) && !excluded.has(i); }
  bool has(int s) const { return s>=0 && s<Total && bool(patterns[s]); }
  StepMask added() const { return !compare && has(style) ? patterns[style]:StepMask{}; }
  // Match a rotation of the existing Euclid generator to fixed hits first.
  // Missing beats due to protected steps are filled from the largest gaps.
  StepMask evenTarget(int hits) const {
    int n=end-start,best=-1;
    StepMask target;
    for (int r=0;r<n;r++) {
      int score=0;
      StepMask m;
      for (int i=start;i<end;i++) if (evolveFill::Euclid::pulse(n,hits,r,i-start)) {
        if (written.has(i)) score+=n+1;
        if (freeAt(i)) { ++score;m|=StepMask::single(i); }
      }
      if (score>best) { target=m;best=score; }
    }
    return target;
  }
  void rebuild() {
    for (auto& m:patterns) m={};
    tailRisk=false;
    if (!capacity || !soundCount) return;
    if (fixed) {
      // Intersect, never refill a missing hit elsewhere. Keep a pattern
      // selected even if all its positions are protected or already played.
      const auto free=available.bits[0] & ~excluded.bits[0];
      for (int s=Offbeat;s<Total;++s) patterns[s]=StepMask(target(s).bits[0] & free);
      checkTails();
      return;
    }
    amount=std::clamp(amount,1,capacity);
    const int n=end-start;
    int hits=amount;
    for (int i=start;i<end;++i) hits+=written.has(i);
    const auto target=evenTarget(hits);
    for (int s=0;s<(linked() ? Offbeat:Between);s++) {
      int distance[PHRASE_STEPS]{};
      for (int i=start;i<end;++i) distance[i]=n;
      auto occupy=[&](int pos) {
        for (int i=start;i<end;++i) {
          const int d=std::abs(i-pos);
          distance[i]=std::min(distance[i],std::min(d,n-d));
        }
      };
      for (int i=start;i<end;++i) if (written.has(i)) occupy(i);
      StepMask out;
      for (int k=0;k<amount;k++) {
        int pick=-1,best=-100000;
        for (int i=start;i<end;++i) {
          if (!freeAt(i) || out.has(i)) continue;
          int score=distance[i]*4;
          if (s==Between || s==With) {
            if (!reference.allows(i,s==With)) continue;
            // Keep the experiment's gap, motif, pulse priority. An odd
            // span has no exact opposite, so omit the half-span bonus.
            const int opposite=start+(i-start+n/2)%n;
            const bool mirror=n%2==0 && (written.has(opposite) || out.has(opposite));
            constexpr int weights[2][4]={{1,0,3,2},{3,0,1,0}};
            score=8*distance[i]+4*mirror+weights[s==With][i%4];
          } else if (s==Even) {
            if (target.has(i)) score+=1024;
          } else if (s==Push) {
            // Prefer a sixteenth leading into a rest on the beat, then
            // eighth offbeats. Keep the actual quarter-note phase.
            int next=i+1<limit ? i+1:0;
            if (i%4==3 && !tails[next] && !out.has(next)) score+=24;
            if (i%4==2) score+=11;
            if (distance[i]==1 && n>3) score-=14;
          } else {
            // Answer a motif across the two halves, then vary its ending.
            int twin=start+(i-start+n/2)%n;
            if (written.has(twin)) score+=1024;
            else if (out.has(twin)) score+=32;
            if (i==end-2) score+=12;
            if (!k && hits==amount && i==start) score+=32;
          }
          if (score>best) { pick=i;best=score; }
        }
        if (pick<0) break;
        out|=StepMask::single(pick);occupy(pick);
      }
      bool unique=true;
      // Between and With name constraints that must stay selectable even
      // when a particular density happens to match an independent pattern.
      if (s<Between) for (int j=0;j<s;++j) if (patterns[j]==out) unique=false;
      if (unique) patterns[s]=out;
    }
    if (style>=0 && !relative() && !has(style)) style=Even;
    checkTails();
  }
  void toggleRest(int i) {
    if (!available.has(i)) return;
    excluded^=StepMask::single(i);
    capacity+=excluded.has(i) ? -1:1;
    amount=capacity ? std::clamp(amount,1,capacity):0;
    rebuild();
  }
  // A temporary loss of contrast or of the fine clock must not drop the
  // whole pattern mid-audition. Keep the notes audible with no new offset.
  bool apply(PhraseRow* rows,int steps,bool audition=false) const {
    auto add=added();
    if (!add || (!audition && blocked()) || !soundCount || steps<limit || (fixed && steps!=16)) return false;
    for (int i=start;i<end;i++)
      if (add.has(i) && (!freeAt(i) || !evolveFill::blank(rows[i]) ||
          (relative() && !reference.allows(i,style==With)))) return false;
    const auto& hit=sounds[sound];
    const auto edit=audibleChanges();
    for (int i=start;i<end;i++) if (add.has(i)) {
      auto& row=rows[i];
      row.note=hit.note;row.instrument=hit.instrument;row.setLevel(hitLevel(i,edit));
      if (hit.slice>=0) row.fx[0]={fxSLI,uint8_t(hit.slice)};
      if (edit.groove.has(i) && groove.swing()) row.swing=groove.ratio();
      if (edit.groove.has(i) || edit.human.has(i)) {
        row.dynamics.micros=newOffset(i,edit,false);
        row.dynamics.wideTiming=row.dynamics.micros!=0;
      }
    }
    return true;
  }
};
} // namespace touch
