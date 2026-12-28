#pragma once
#include "project.h"
#include "touch_key_input.h"
#include "touch_suggest.h"
#include "touch_beat.h"
#include "touch_sample_music.h"
#include "phrase_evolve.h"
#include "swing_ticks.h"
#include "synth/instrument_eq.h"
#include <algorithm>
#include <cstdint>
#include <cmath>
#include <cstring>

namespace touch {
enum class BatchOp { timing, humanize, swing, fill, eq, drift, evolve, suggest };
struct Batch {
  BatchOp op=BatchOp::timing;
  StepMask mask;
  RhythmSuggestions suggestion;
  static constexpr int defaultVelocity=50,defaultDuration=2,defaultRecovery=3;
  uint8_t evolveMode=EvolveSettings::Rotate;
  int evolveVelocityHits=0;
  StepMask evolveVelocityRows;
  int evolveVelocity=0,evolveTiming=0,evolveActivity=0;
  uint8_t timingMode=EvolveSettings::Turn,timingSide=0,timingBeats=0;
  int timingAlternate=-1;
  int timingHits() const { return timingMode ? evolveVelocityHits:evolveReachable; }
  void timingUnit(bool beats,float rate) {
    if (timingBeats==beats || rate<=0) return;
    if (!timingMode) timingMode=EvolveSettings::Turn;
    int amount=timingAlternate;
    if (amount<0) {
      if (beats) {
        amount=1;
        while (amount<EvolveSettings::maxBeatIndex && evolveTiming*rate>1125.f*(1<<(amount-1))) ++amount;
      } else {
        const float ms=750.f*(1<<(std::max(1,evolveTiming)-1))/rate;
        amount=std::clamp(int(std::lround(ms)),1,EvolveSettings::maxTimingMs);
      }
    }
    timingAlternate=evolveTiming;
    timingBeats=beats;
    evolveTiming=amount;
  }
  int evolveDuration=defaultDuration,evolveRecovery=defaultRecovery;
  uint16_t evolveSeed=0;
  bool evolveBypass=false,evolveShared=false,evolveReplacing=false;
  bool buildActivity=false;
  bool fillMode=false,ghostNotes=true,fillExisting=false;
  int firstExisting=0; // earliest extra whose written source can safely change
  int fillExtra=0,ghostLow=15,ghostHigh=45;
  bool euclid=false;
  int rotation=-1,fillSpan=DEFAULT_STEPS;
  uint8_t fillRhythm() const {
    return euclid ? uint8_t(FillSettings::Manual+rotation):uint8_t(FillSettings::Current);
  }
  int mutationHits=0,mutationSpeed=1,mutationReturn=2; // log2 bars, 25% steps
  StepMask fillRange,fillSources;
  evolveFill::Plan fillPlan,repeatPlan;
  bool fillScale=false,scaleWide=false,scaleRelative=false,scaleConnect=false;
  uint8_t scaleRange=5;
  evolveFill::ScalePlan scalePlan;
  bool scaling() const { return filling() && fillScale; }
  bool canMutate() const { return fillExisting || (fillScale && !scaleConnect); }
  void prepareFill(Project& p,const Phrase& ph) {
    repeatPlan.prepare(p,ph,fillRange,fillExtra,fillRhythm());
    fillPlan=repeatPlan;
    // The editor inspects all alternatives. Playback restricts Mutation to
    // the requested prefix, as does the snapshot in Steps.
    firstExisting=fillPlan.chooseExisting(p,ph,fillRange,evolveSeed,fillPlan.count);
  }
  void refreshScale(Project& p,int id,int track,int shift) {
    if (!scaling()) return;
    scalePlan.build(p,id,evolveValues(true),repeatPlan,
        evolveFill::ScaleContext::at(p,track,shift,p.scaleRoot,p.scalePreset),projectKey);
  }
  bool filling() const { return evolveActivity && fillMode; }
  int fillGoal() const { return std::min(fillExtra,scaling() ? scalePlan.count:fillPlan.count); }
  // The editor prepares all ranks once, including gaps above the current
  // amount. A two-sound gap alternates and has no adjustable Return.
  int mutationCount(int minAlternatives=1) const {
    int available=0;
    if (scaling()) {
      for (const auto& s:scalePlan.slots)
        if (s.rank<=fillExtra && s.count>minAlternatives) ++available;
      return available;
    }
    for (size_t i=0;i<fillPlan.targets.size();++i)
      if (fillPlan.rank[i]<=fillExtra && fillPlan.targets[i].count>=minAlternatives) ++available;
    return available;
  }
  void startFill() {
    fillMode=true;
    if (!fillExtra) fillExtra=std::min(fillPlan.sources,fillPlan.count);
  }
  uint8_t activityMode=EvolveSettings::Weakest;
  StepMask activityRows,protectedRows;
  int protectedCount() const {
    int count=0;
    for (int i=0;i<PHRASE_STEPS;++i) count+=activityRows.has(i) && protectedRows.has(i);
    return count;
  }
  int sparseHits() const {
    return evolveReachable-evolveRestCount(evolveReachable,evolveActivity,protectedCount());
  }
  uint8_t activityOrder() const {
    if (!evolveActivity || (activityMode==EvolveSettings::FollowVelocity && !evolveVelocity))
      return EvolveSettings::Weakest;
    return activityMode;
  }
  int evolveMemory=0,evolveHealing=2;
  uint8_t evolveHeldLoad[PHRASE_STEPS]{};
  int evolveOutsideCycle=0;
  bool evolveFrozen=false;
  uint32_t evolveFrozenTick=0;
  int evolveCount=0,evolveTotal=0,evolveReachable=0;
  // Legacy uses milliseconds. In range mode the surface slider is Amount.
  int evolveStartMs=0,evolveStarts=0;
  StartPattern startPlan{};
  BeatSource beats[PROJECT_MAX_INSTRUMENTS]{};
  beat::Draft beatDraft[PROJECT_MAX_INSTRUMENTS]{};
  int sensitivity=65;
  SampleCut heard[PHRASE_STEPS]{};
  void setHeldCuts(Phrase& ph) const {
    for (int i=0;i<ph.steps();++i)
      ph.rows[i].dynamics.held=ph.evolve.frozen && ph.evolve.range.scope>=StartPattern::Chops &&
          ph.evolve.selected(i) ? heard[i]:SampleCut{};
  }
  int evolvePitch=0,evolvePitches=0,evolveDirection=0;
  bool evolveSemitones=false;
  uint8_t pitchMode=EvolveSettings::Turn;
  bool localKey=false;
  EvolveKey projectKey{},phraseKey{};
  EvolveKey& selectedKey() { return localKey ? phraseKey:projectKey; }
  bool updateKey() const { return (evolvePitch && pitchMode) || scaling(); }
  void setScope(bool local) {
    if (local && !localKey) phraseKey=projectKey;
    localKey=local;
    if (!pitchMode && !scaling()) pitchMode=EvolveSettings::Turn;
  }
  StepMask evolveRows,evolveStartRows,evolvePitchRows;
  void prepareEvolve(Project& p,int id,bool selection) {
    const auto& ph=p.phrases[id];
    const auto& e=ph.evolve;
    evolveBypass=false;
    evolveSeed=e.enabled() ? e.seed:uint16_t(id+1);
    evolveVelocity=e.velocity;
    evolveMode=e.velocity ? e.velocityMode:uint8_t(EvolveSettings::Rotate);
    evolveVelocityRows=0;
    evolveVelocityHits=0;
    evolveMemory=e.memory;
    evolveHealing=e.memory ? e.healing:2;
    std::memcpy(evolveHeldLoad,e.heldLoad,sizeof(evolveHeldLoad));
    evolveTiming=e.timing;
    timingMode=e.timing ? e.timingMode:uint8_t(EvolveSettings::Turn);
    timingSide=e.timingDirection;
    timingBeats=e.timingBeats;
    timingAlternate=-1;
    evolveActivity=e.activity;
    activityMode=e.activityMode;
    buildActivity=e.buildActivity;
    fillMode=e.filling();
    fillExisting=fillMode && e.fill.existing;
    fillExtra=e.fill.extra;
    euclid=fillMode && e.fill.rhythm!=FillSettings::Current;
    rotation=euclid ? int(e.fill.rhythm)-FillSettings::Manual:-1;
    fillSpan=ph.cycle ? std::min(int(ph.cycle),ph.steps()):ph.steps();
    fillScale=fillMode && e.fill.scaleRange;
    scaleRange=fillScale ? e.fill.scaleRange:5;
    scaleWide=fillScale && e.fill.scaleWide;
    scaleRelative=fillScale && e.fill.scaleRelative;
    scaleConnect=fillScale && e.fill.scaleConnect;
    mutationHits=canMutate() ? e.fill.mutation:0;
    mutationSpeed=mutationHits ? (e.fill.every==8 ? 3:e.fill.every==4 ? 2:e.fill.every==2 ? 1:0):1;
    mutationReturn=mutationHits ? e.fill.returnPercent/25:2;
    ghostNotes=!fillMode || e.fill.ghost;
    ghostLow=fillMode ? e.fill.low:15;
    ghostHigh=fillMode ? e.fill.high:45;
    fillRange=fillSources=0;
    for (int i=0;i<ph.steps();++i) {
      // Recover empty steps as well as notes. A saved Fill may include
      // temporarily unavailable rows beyond the current Cycle.
      if (selection ? mask.has(i):fillMode ? e.fill.range.has(i):
          !e.enabled() || e.selected(i) || evolveFill::blank(ph.rows[i])) {
        fillRange|=StepMask::single(i);
        if (evolveFill::usable(p,ph.rows[i])) fillSources|=StepMask::single(i);
      }
    }
    prepareFill(p,ph);
    activityRows=protectedRows=0;
    evolveFrozen=e.frozen;
    evolveFrozenTick=e.frozenTick;
    evolveDuration=e.enabled() ? e.duration:defaultDuration;
    evolveRecovery=e.enabled() ? e.recovery:defaultRecovery;
    evolvePitch=e.pitchCents;
    pitchMode=e.pitchCents ? e.pitchMode:uint8_t(EvolveSettings::Turn);
    projectKey=p.grooveSettings.pitchKey;
    phraseKey=e.pitchKey;
    localKey=e.ownKey;
    evolveDirection=e.pitchDirection;
    evolveSemitones=e.semitones;
    evolvePitches=0;
    evolvePitchRows=0;
    startPlan=e.range;
    std::memcpy(beats,e.beats,sizeof(beats));
    std::fill_n(beatDraft,PROJECT_MAX_INSTRUMENTS,beat::Draft{});
    sensitivity=startPlan.transient ? startPlan.transient-1:65;
    evolveStartMs=startPlan.active()?startPlan.amount:e.startMs;
    for (int i=0;i<PHRASE_STEPS;++i) heard[i]=ph.rows[i].dynamics.held;
    evolveStarts=0;
    evolveStartRows=0;
    evolveRows=0;
    evolveCount=evolveTotal=evolveReachable=evolveOutsideCycle=0;
    evolveReplacing=selection && fillMode && fillRange!=e.fill.range;
    for (int i=0;i<ph.steps();++i) {
      const auto& row=ph.rows[i];
      if (row.note>=p.pitchTable.length) continue;
      const bool use=selection ? mask.has(i):!e.enabled() || e.selected(i);
      if (selection && e.enabled() && e.selected(i)!=use) evolveReplacing=true;
      if (!use) continue;
      if (e.protectedHit(i)) protectedRows|=StepMask::single(i);
      ++evolveTotal;
      if (ph.cycle && i>=ph.cycle) ++evolveOutsideCycle;
      if ((!ph.cycle || i<ph.cycle) && evolveVelocityEligible(p,row)) {
        ++evolveVelocityHits;
        evolveVelocityRows|=StepMask::single(i);
      }
      if ((!ph.cycle || i<ph.cycle) && evolvePitchEligible(p,row)) {
        ++evolvePitches;
        evolvePitchRows|=StepMask::single(i);
      }
      if ((!ph.cycle || i<ph.cycle) && evolveStartEligible(p,row)) {
        ++evolveStarts;
        evolveStartRows|=StepMask::single(i);
      }
      if (!evolveEligible(p,row)) {
        // Preserve previously chosen temporarily ineligible rows when reopening.
        if (e.selected(i)) evolveRows|=StepMask::single(i);
        continue;
      }
      ++evolveCount;
      if (!ph.cycle || i<ph.cycle) {
        ++evolveReachable;
        activityRows|=StepMask::single(i);
      }
      evolveRows|=StepMask::single(i);
    }
  }
  int velocityHits() const {
    return evolveMode==EvolveSettings::Classic ? evolveReachable:evolveVelocityHits;
  }
  bool onlySampleControls() const { return !evolveCount && (evolveVelocityHits || evolveStarts || evolvePitches); }
  bool onlyMemory() const {
    return evolveMemory && !evolveVelocity && !evolveTiming && !evolveActivity && !evolveStartMs && !evolvePitch;
  }
  bool evolveOn() const { return evolveMemory || evolveVelocity || evolveTiming || evolveActivity || evolveStartMs || evolvePitch; }
  bool hasEvolveTarget() const {
    return (velocityHits() && evolveVelocity) || (timingHits() && evolveTiming) || (evolveActivity && (fillMode ? fillGoal()>0:evolveReachable>0)) ||
           ((evolveStartMs || evolveMemory) && evolveStarts) || (evolvePitch && evolvePitches);
  }
  bool canFollowVelocity() const { return evolveVelocity && evolveActivity && !filling(); }
  EvolveSettings evolveValues(bool preview) const {
    if (!preview && !evolveOn()) return {};
    StepMask rows=evolveRows;
    if (filling()) rows|=fillSources;
    if ((evolveVelocity && evolveMode!=EvolveSettings::Classic) || (evolveTiming && timingMode)) rows|=evolveVelocityRows;
    if (evolvePitch) rows|=evolvePitchRows;
    if (evolveStartMs || evolveMemory) rows|=evolveStartRows;
    if (!rows) return {};
    EvolveSettings e{};
    e.seed=evolveSeed;
    e.memory=uint8_t(evolveMemory);
    e.healing=uint8_t(evolveMemory ? evolveHealing:0);
    if (startPlan.scope && evolveStartMs) {
      e.range=startPlan;
      if (startPlan.grid) std::memcpy(e.beats,beats,sizeof(beats));
      e.range.amount=uint8_t(evolveStartMs);
    } else e.startMs=uint8_t(evolveStartMs);
    if (evolvePitch) {
      e.pitchCents=uint16_t(evolvePitch);
      e.pitchDirection=uint8_t(evolveDirection);
      e.semitones=evolveSemitones;
      e.pitchMode=pitchMode;
    }
    // Keep the preview clock alive while the controls pass through Off.
    e.velocity=uint8_t(evolveOn() ? evolveVelocity:1);
    if (evolveVelocity) e.velocityMode=evolveMode;
    e.timing=uint8_t(evolveTiming);
    if (evolveTiming) {
      e.timingMode=timingMode;
      e.timingDirection=timingSide;
      e.timingBeats=timingBeats;
    }
    e.activity=uint8_t(evolveActivity);
    if (filling()) {
      if (fillExtra) e.fill={fillRange,uint8_t(fillExtra),uint8_t(ghostNotes),uint8_t(ghostLow),uint8_t(ghostHigh),uint8_t(fillExisting)};
      else e.activity=0;
      if (fillExtra) e.fill.rhythm=fillRhythm();
      if (fillExtra && fillScale) {
        e.fill.scaleRange=scaleRange;
        e.fill.scaleWide=scaleWide;
        e.fill.scaleRelative=scaleRelative;
        e.fill.scaleConnect=scaleConnect;
      }
      if (fillExtra && canMutate() && mutationHits) {
        e.fill.mutation=uint8_t(std::min(mutationHits,fillExtra));
        e.fill.every=uint8_t(1u<<mutationSpeed);
        e.fill.returnPercent=uint8_t(mutationReturn*25);
      }
    }
    if ((e.pitchMode || e.fill.scaleRange) && localKey) {
      e.ownKey=1;
      e.pitchKey=phraseKey;
    }
    e.activityMode=e.activity ? activityOrder():uint8_t(EvolveSettings::Weakest);
    e.buildActivity=e.activity && buildActivity;
    e.frozen=evolveFrozen && evolveOn();
    e.frozenTick=e.frozen ? evolveFrozenTick:0;
    e.duration=uint8_t(evolveDuration);
    e.recovery=uint8_t(evolveRecovery);
    e.bypass=preview && (evolveBypass || !evolveOn());
    for (int i=0;i<PHRASE_STEPS;++i) if (rows.has(i)) {
      e.select(i,true);
      if (evolveActivity && protectedRows.has(i)) e.protect(i,true);
      if (e.frozen && e.memory) e.heldLoad[i]=evolveHeldLoad[i];
    }
    return e;
  }
  int driftAmount=0,driftSpeed=1,driftReturn=35;
  int driftDirection=0,driftBeats=0,driftLimit=0,driftAlternate=-1;
  int driftMode=0, rateEnd=DriftSettings::Milliseconds, cycleEnd=DriftSettings::Phrase;
  int endMs=100, endBeat=6, cyclePower=5;
  int followSource=0, followAmount=100;
  bool driftBypass=false;
  bool directed() const { return driftDirection==DriftSettings::Ahead || driftDirection==DriftSettings::Behind; }
  DriftSettings driftValues() const {
    const int mode=directed() ? driftMode:0;
    const int end=mode==DriftSettings::FullCycle ? cycleEnd:mode ? rateEnd:0;
    const int target=mode==DriftSettings::FullCycle ? 1<<cyclePower:
      !mode ? 0:end==DriftSettings::Milliseconds ? endMs:end==DriftSettings::Beats ? endBeat:1;
    return {uint16_t(std::clamp(driftAmount,0,driftBeats ? 8:500)),
            uint8_t(std::clamp(driftSpeed,0,6)),uint8_t(std::clamp(driftReturn,0,100)),
            uint8_t(driftDirection),uint8_t(driftBeats),uint8_t(directed() ? driftLimit:0),
            uint8_t(mode),uint8_t(end),uint16_t(target)};
  }
  void driftUnit(int unit,double rate) {
    if (unit==driftBeats || rate<=0.) return;
    int next=driftAlternate;
    if (next<0) {
      const double ticks=driftValues().ticks(rate);
      if (!driftAmount) next=0;
      else if (!unit) next=std::clamp(int(std::lround(1000.*ticks/rate)),1,500);
      else {
        next=1;
        while (next<8 && ticks>1.125*(1<<(next-1))) ++next;
      }
    }
    driftAlternate=driftAmount;
    driftAmount=next;
    driftBeats=unit;
  }
  int delta=0, jitter=1, velocity=8, amount=58, division=0,scope=0;
  int interval=4, pulses=1, fill=0,note=48,instrument=0,volume=100;
  FXCell fx{FX_ID_EMPTY,0};
  int feel=0,eager=0,duration=0;
  bool single=false;
  int band=0;
  bool bypass=false,bypassOnly=false;
  InstrumentEQ eq{};
  uint32_t seed=1;
  // Separate, reproducible draws by row and dimension. Changing timing must
  // never reroll velocity, even if an earlier note has no OFF or is muted.
  uint32_t draw(int row,int stream) const {
    uint32_t x=seed+0x9e3779b9u*uint32_t(1+row*8+stream);
    x=(x^(x>>16))*0x7feb352du;
    x=(x^(x>>15))*0x846ca68bu;
    return x^(x>>16);
  }
  int between(int row,int stream,int low,int high) const {
    return low+int((uint64_t(draw(row,stream))*unsigned(high-low+1))>>32);
  }
  bool rhythm() const {
    return op==BatchOp::suggest || op==BatchOp::timing || op==BatchOp::humanize || op==BatchOp::evolve || op==BatchOp::swing || op==BatchOp::drift;
  }
  // An absolute editor for one note and a relative shift for a selection.
  int timingAt(const PhraseRow* rows,int i,int steps=DEFAULT_STEPS) const {
    if (!single) return std::clamp(int(rows[i].timing)+delta,-5,5);
    int low=i ? -5+std::clamp(int(rows[i-1].timing),0,5):-5;
    int high=i+1<steps ? 5+std::clamp(int(rows[i+1].timing),-5,0):5;
    return std::clamp(delta,low,high);
  }
  void range(int a,int b) {
    mask=0;
    for (int i=std::min(a,b);i<=std::max(a,b);i++) mask|=StepMask::single(i);
  }
  int first() const { for (int i=0;i<PHRASE_STEPS;++i) if (mask.has(i)) return i; return 0; }
  int count() const { int n=0; for (int i=0;i<PHRASE_STEPS;i++) n+=mask.has(i); return n; }
  bool fillTarget(int row, const PhraseRow& dest) const {
    if (!(mask.has(row)) || (row-first())%interval>=pulses) return false;
    if (fill<5) return true;
    if (fill>7) return false;
    const auto command=dest.fx[fill-5].command;
    return fx.command<fxTotalCount && (command==FX_ID_EMPTY || command==fx.command);
  }
  uint8_t groove() const { return amount ? amount+100*division : 0; }
  bool editsGroove() const {
    return op==BatchOp::drift || (op==BatchOp::swing && scope);
  }
  void setGroove(GrooveSettings& g,int track) const {
    if (op==BatchOp::drift) {
      if (track<0 || track>=PROJECT_MAX_TRACKS) return;
      if (followSource && !driftBypass) {
        if (g.canFollow(track,followSource,PROJECT_MAX_TRACKS))
          g.links[track]={uint8_t(followSource),int8_t(std::clamp(followAmount,-100,100))};
        return;
      }
      g.links[track]={};
      g.drift[track]=!driftAmount || driftBypass ? DriftSettings{}:driftValues();
    } else if (scope==1) g.track[track]=groove();
    else if (scope==2) g.global=groove();
  }
  void apply(PhraseRow* rows,int length,int steps=DEFAULT_STEPS) const {
    if (op==BatchOp::suggest) { suggestion.apply(rows,steps);return; }
    int start=first(), firstShift=99;
    bool varied=false;
    for (int i=start;i<steps;++i) {
      if (!(mask.has(i))) continue;
      auto& row=rows[i];
      if (op==BatchOp::fill) {
        if (!fillTarget(i,row)) continue;
        if (fill==0 || fill==1) {
          row.note=std::clamp(note,0,length-1);
          row.dynamics.rest=0;
        }
        if (fill==0 || fill==2) row.instrument=instrument;
        if (fill==0 || fill==3) row.setLevel(volume);
        if (fill==4) { row.timing=delta; row.dynamics.micros=0; row.dynamics.wideTiming=0; }
        if (fill>=5 && fill<=7) row.fx[fill-5]=fx;
        continue;
      }
      if (op==BatchOp::swing) { if (!scope) row.swing=groove(); continue; }
      if (row.note>=length) continue;
      if (op==BatchOp::timing) {
        row.timing=timingAt(rows,i,steps);
        if (single) { row.dynamics.micros=0; row.dynamics.wideTiming=0; }
      }
      if (op==BatchOp::humanize) {
        const int v=row.volume==EMPTY_VALUE_16 ? 100:row.volume;
        const bool strong=i%4==0;
        if (jitter) {
          int lo=std::max(-jitter,-5-int(row.timing));
          int hi=std::min(jitter,5-int(row.timing));
          // Eager biases the sign without forcing a fixed shift at 100%.
          const bool biased=between(i,1,1,100)<=std::abs(eager);
          if (biased && eager<0) hi=0;
          if (biased && eager>0) lo=0;
          int shift=between(i,0,lo,hi);
          if (feel) {
            // Feel anchors strong beats, delays quieter notes and introduces
            // gradual drift. With Feel off every integer is equally eligible.
            float f=feel*.01f;
            float drift=(int(seed%201)-100)*.0015f*(i-(steps-1)*.5f)/(steps*.5f);
            shift=std::clamp(int(std::round(shift*(1-f*(strong?.8f:.25f))+
              jitter*f*(drift+std::max(0,100-v)*.004f))),lo,hi);
          }
          // Avoid a uniform shift when two or more steps can vary.
          if (!varied && shift==firstShift && lo<hi) {
            int other=between(i,2,lo,hi-1);
            shift=other>=shift ? other+1:other;
          }
          if (firstShift==99) firstShift=shift;
          else if (shift!=firstShift) varied=true;
          row.timing+=shift;
        }
        if (velocity && v) {
          const int span=v*velocity/100;
          const int accent=strong ? span*feel/200:0;
          int change=std::min(span,between(i,3,-span,span)+accent);
          if (change) row.setLevel(std::clamp(v+change,1,127));
        }
        if (duration) for (int lane=0;lane<3;++lane) {
          auto& fx=row.fx[lane];
          if (fx.command==fxOFF && fx.value) {
            const int span=fx.value*duration/100;
            fx.value=std::clamp(int(fx.value)+between(i,4+lane,-span,span),1,255);
          }
        }
      }
      if (op==BatchOp::eq) {
        row.noteEQ.bypass=bypass;
        if (bypassOnly) continue;
        for (int b=0;b<3;b++) {
          row.noteEQ.hz[b]=eq.bands[b].frequency;
          row.noteEQ.gain[b]=eq.bands[b].gain;
          row.noteEQ.q[b]=eq.bands[b].q;
        }
      }
    }
  }
};

// Rebuild both fields from the unedited project on each change of scope.
// The same operations are used by writeBatch when the user confirms.
struct RhythmPreview {
  Phrase phrase;
  GrooveSettings groove;
  RhythmPreview(const Project& p,int index,int track,const Batch& b,bool original=false)
    : phrase(p.phrases[index]),groove(p.grooveSettings) {
    if (original || !b.rhythm()) return;
    if (b.op==BatchOp::evolve) {
      phrase.evolve=b.evolveValues(true);
      b.setHeldCuts(phrase);
      if (b.updateKey() && !b.evolveBypass) groove.pitchKey=b.projectKey;
    }
    else if (b.op==BatchOp::suggest) b.suggestion.apply(phrase.rows,phrase.steps(),true);
    else if (b.editsGroove()) b.setGroove(groove,track);
    else b.apply(phrase.rows,p.pitchTable.length,phrase.steps());
  }
};

// Each variant has a stable seed. Only Apply writes to the editor project.
struct HumanChoices {
  Batch options[3];
  int current=0;
  uint32_t sequence=0x9e3779b9u;
  int count=0;
  void shuffle(Batch& b) {
    for (int i=2;i>0;--i) options[i]=options[i-1];
    sequence=sequence*1664525u+1013904223u;
    b.seed=sequence ? sequence:1;
    options[0]=b;
    count=std::min(3,count+1);
    current=0;
  }
  void open(Batch& b) { current=-1; count=0; (void)b; }
  void suggest(Batch& b) {
    open(b);
    for (int i=0;i<3;++i) shuffle(b);
  }
  // Parameter edits should affect the same take, without re-rolling its notes.
  void adjust(Batch& b) {
    if (current<0) shuffle(b);
    else options[current]=b;
  }
  void choose(Batch& b,int index) {
    if (index < -1 || index>=count) return;
    current=index;
    if (index>=0) b=options[index];
  }
  Phrase preview(const Phrase& source,int length) const {
    Phrase copy=source;
    if (current>=0) {
      options[current].apply(copy.rows,length,copy.steps());
    }
    return copy;
  }
};
}
