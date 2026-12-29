#pragma once
#include "project.h"
#include "phrase_pitch.h"
#include "synth/sample_voice.h"
#include <algorithm>
#include <cmath>
#include <vector>

struct PlaybackTrackState;
StepMask playbackRequiredHits(Project& p,int id,int track,int song,int bar,
                              const PlaybackTrackState* live=nullptr,bool printing=false);

// Match the selection preview to the initial set of playable sample rows.
// Rows that inherit a volume/instrument, or drive other events, stay untouched.
inline bool evolveEligible(Project& project,const PhraseRow& row) {
  if (row.dynamics.rest || row.note>=project.pitchTable.length || row.instrument>=PROJECT_MAX_INSTRUMENTS ||
      !row.volume || row.volume>PHRASE_VOLUME_MAX) return false;
  const auto& inst=project.instruments[row.instrument];
  if (inst.type!=InstrumentType::Sample) return false;
  const auto& s=inst.chip.sample;
  if (!s.data || !s.frameCount || s.loopMode || s.stretchMode || s.speedAlgorithm) return false;
  // A send changes only the destination of this hit, never its source or clock.
  for (const auto& cell:row.fx)
    if (cell.command!=FX_ID_EMPTY && cell.command!=fxRSN && cell.command!=fxDSN) return false;
  for (const auto& mod:inst.modulation) if (mod.amount) return false;
  return tableIsEmpty(&project,row.instrument);
}

// Sample controls and new Velocity modes accept a single valid slice selector. High chops need SLI
// above the pitch table, and returning to a lower chop may leave SLI 0.
// Keep these rows out of the legacy velocity, timing and rest ordinals.
inline bool evolveVelocityEligible(Project& project,const PhraseRow& row) {
  if (row.instrument>=PROJECT_MAX_INSTRUMENTS) return false;
  const auto& inst=project.instruments[row.instrument];
  if (inst.type!=InstrumentType::Sample) return false;
  const auto& s=inst.chip.sample;
  auto plain=row;
  bool seen=false;
  for (auto& fx:plain.fx) if (fx.command==fxSLI) {
    const auto count=sampleDecodeSliceCount(s.slice);
    if (!count || fx.value>count || seen) return false;
    seen=true;
    fx={FX_ID_EMPTY,0};
  }
  return evolveEligible(project,plain);
}

inline bool evolveStartEligible(Project& project,const PhraseRow& row) {
  if (row.instrument>=PROJECT_MAX_INSTRUMENTS) return false;
  const auto& inst=project.instruments[row.instrument];
  if (inst.type!=InstrumentType::Sample) return false;
  const auto& s=inst.chip.sample;
  return s.sampleRate && s.speedPercent==100 && s.start<s.end && evolveVelocityEligible(project,row);
}

inline bool startSupports(const Project& project,const PhraseRow& row,const StartPattern& pattern) {
  if (pattern.scope!=StartPattern::Chops) return true;
  if (row.instrument>=PROJECT_MAX_INSTRUMENTS) return false;
  const auto& inst=project.instruments[row.instrument];
  return inst.type==InstrumentType::Sample && pattern.low<=sampleDecodeSliceCount(inst.chip.sample.slice);
}

// A row Pitch FX supplies the base tuning. Only remove it from this
// eligibility check, never from playback or the existing Start ranking.
inline bool evolvePitchEligible(Project& project,const PhraseRow& row) {
  auto plain=row;
  bool seen=false;
  for (auto& fx:plain.fx) if (fx.command==fxSPT) {
    if (seen) return false;
    seen=true;
    fx={FX_ID_EMPTY,0};
  }
  return evolveStartEligible(project,plain);
}

inline unsigned evolveRise(const EvolveSettings& e) { return 96u<<std::min<int>(8,e.duration); }
inline unsigned evolveFall(const EvolveSettings& e) {
  return e.recovery ? 96u<<std::min<int>(8,e.recovery-1):0u;
}
inline float evolveProgress(const EvolveSettings& e,unsigned ticks,bool& returning) {
  ticks=e.timeAt(ticks);
  const unsigned up=evolveRise(e),down=evolveFall(e);
  const unsigned pos=down ? ticks%(up+down):std::min(ticks,up);
  returning=pos>up;
  return returning ? float(up+down-pos)/down : float(pos)/up;
}

// The floor is relative to each hit's original amplitude, even at Volume 1
// and 127. Interpolate the five anchors without quantizing back to row units.
inline float evolveFloor(int velocity) {
  constexpr int levels[]={100,70,35,10,1};
  const int amount=std::clamp(velocity,0,100);
  const int i=std::min(amount/25,3), part=amount-i*25;
  return (levels[i]*(25-part)+levels[i+1]*part)/2500.f;
}

// Activity is the target reduction. Always retain a pulse, even at 100%.
inline int evolveRestCount(int count,int activity,int protectedCount=0) {
  return count<2 ? 0:std::min(count-std::max(1,protectedCount),(count*activity+50)/100);
}

// Keep the panel and the per-hit decision on the same side of each
// rounding boundary, even when the displayed percentage hasn't changed.
inline int evolveRestingAt(int count,const EvolveSettings& e,unsigned ticks,int protectedCount=0) {
  if (!e.activity || e.filling() || e.bypass || count<2) return 0;
  bool returning;
  const float progress=evolveProgress(e,ticks,returning);
  return int(evolveRestCount(count,e.activity,protectedCount)*(e.buildActivity ? 1.f-progress:progress)+.5f);
}

// Equal volumes keep the first hit, then every other subdivision in turn.
// Reverse the ordinal's bits so a regular pattern thins across the whole
// selection instead of losing one continuous block at the end.
inline unsigned evolveBeatPriority(unsigned ordinal) {
  unsigned key=0;
  for (int bit=1;bit<PHRASE_STEPS;bit*=2) {
    key=(key<<1) | (ordinal&1u);
    ordinal>>=1;
  }
  return key;
}

inline unsigned evolveCycle(const EvolveSettings& e,unsigned ticks) {
  return e.recovery ? e.timeAt(ticks)/(evolveRise(e)+evolveFall(e)):0;
}

inline uint32_t evolveHash(uint32_t x) {
  x=(x^(x>>16))*0x7feb352du;
  x=(x^(x>>15))*0x846ca68bu;
  return x^(x>>16);
}

#include "phrase_accent.inc"
#include "phrase_fill.inc"
#include "phrase_fill_scale.inc"

// A shallow first tenth keeps small edits subtle. From there the new
// modes use more of the available range without raising any attack.
inline float velocityFloor(int amount,int mode) {
  if (mode==EvolveSettings::Classic) return evolveFloor(amount);
  constexpr int points[]={0,10,25,50,75,100};
  constexpr float levels[]={1.f,.95f,.68f,.22f,.06f,.01f};
  amount=std::clamp(amount,0,100);
  int i=0;
  while (amount>points[i+1]) ++i;
  const float t=float(amount-points[i])/(points[i+1]-points[i]);
  return levels[i]+t*(levels[i+1]-levels[i]);
}

// A smooth bounded trajectory through independent targets for each note.
// Evaluate from transport time, never from a mutable RNG or a callback count.
// A held tick, a seek and the peak prediction all access the same path.
inline float wanderDepth(uint32_t key,float time) {
  const auto profile=evolveHash(key);
  const float rate=1.5f+(profile&65535u)*(1.75f/65535.f);
  const float pos=time*rate+(profile>>16)*(1.f/65536.f);
  const unsigned knot=unsigned(pos);
  const float f=pos-knot;
  auto level=[&](unsigned i) {
    const auto value=evolveHash(key+0xa511e9b3u+i*0x9e3779b9u);
    const float t=(value&65535u)*(1.f/65535.f);
    return t*t*(3.f-2.f*t);
  };
  const float a=level(knot),b=level(knot+1);
  return a+(b-a)*f*f*(3.f-2.f*f);
}

// Use the very same curve for playback and for Activity's peak prediction.
// The ordinal is one-based, and includes the hits that are currently resting.
inline float evolveVelocityAt(const EvolveSettings& e,int row,unsigned ordinal,
                              unsigned n,unsigned cycle,float p,bool returning=false,
                              const EvolveAccent* accent=nullptr) {
  if (!n || !ordinal || !e.velocity || p<=0.f) return 1.f;
  if (e.accent()) return accent ? accent->gainAt(e,row,p):1.f;
  const unsigned slot=(ordinal-1u+n-cycle%n)%n;
  const uint32_t key=uint32_t(row+1)*0x9e3779b9u+e.seed+cycle*0x85ebca6bu;
  const uint32_t hash=evolveHash(key);
  if (e.velocityMode!=EvolveSettings::Classic) {
    float depth;
    if (e.velocityMode==EvolveSettings::Wander) {
      depth=wanderDepth(key,returning ? 2.f-p:p);
    } else if (e.velocityMode==EvolveSettings::Random) {
      // One goal per row and cycle, unchanged across the return.
      depth=(hash&65535u)*(1.f/65535.f);
    } else {
      // Rotate a complete accent pattern by one slot per cycle.
      const float color=(evolveHash(slot+e.seed)&65535u)*(.16f/65535.f);
      depth=slot==0 ? 1.f:slot==1 ? 0.f:slot%2 ? color:1.f-color;
    }
    const float floor=velocityFloor(e.velocity,e.velocityMode);
    // Ease toward the target in dB. The amplitude stays in [floor, 1].
    return std::clamp(std::pow(floor,depth*p*(2.f-p)),floor,1.f);
  }
  if (slot==1) return 1.f;
  const float spread=.06f+(hash&0xffffu)*(.30f/65535.f);
  const float depth=slot==0 ? 1.f : (slot&1) ? spread:1.f-spread;
  const float speed=(hash>>16)*(1.7f/65535.f)-.85f;
  const float phase=p+speed*p*(1.f-p);
  const float floor=evolveFloor(e.velocity);
  return std::max(floor,1.f-(1.f-floor)*depth*phase);
}

// A larger score rests first. Use source ordinals even when Protect skips a
// hit, so locking one accent never shifts the pattern underneath the others.
inline uint32_t activityPriority(const EvolveSettings& e,unsigned row,unsigned index,
                                 unsigned count,unsigned cycle) {
  const uint32_t key=0x9e3779b9u*(row+1)+e.seed;
  if (e.activityMode==EvolveSettings::RestRandom) return evolveHash(key+0x85ebca6bu*cycle);
  if (e.activityMode==EvolveSettings::RestWander)
    return uint32_t(wanderDepth(key,float(cycle)/12)*16777215.f+.5f);
  const unsigned relative=(index+count-cycle%count)%count;
  if (e.activityMode==EvolveSettings::RestRotate) return evolveBeatPriority(relative);
  // Wave expands around a moving centre in circular hit order.
  return 2*count-2*std::min(relative,count-relative)+unsigned(relative<=count/2);
}

// Only eligible source rows that Cycle can reach. Each track keeps its own
// snapshot, including the original volumes needed when the targets rotate.
struct EvolveGroup {
  EvolveAccent accent;
  int phrase=-1;
  PitchPlan pitch;
  int count=0,startCount=0,pitchCount=0,memoryCount=0;
  // Separate ordinals keep SLI from shifting Timing and Activity.
  int velocityCount=0,timingCount=0;
  uint8_t timingPosition[PHRASE_STEPS]{};
  uint8_t velocityPosition[PHRASE_STEPS]{};
  uint8_t memoryPosition[PHRASE_STEPS]{};
  uint8_t position[PHRASE_STEPS]{};
  uint8_t pitchPosition[PHRASE_STEPS]{};
  uint8_t startPosition[PHRASE_STEPS]{};
  uint8_t restOrder[PHRASE_STEPS]{};
  uint8_t volume[PHRASE_STEPS]{};
  unsigned rankedCycle=~0u;
  uint16_t rankedSeed=0;
  uint8_t rankedVelocity=0,rankedMode=0,rankedActivity=0;
  uint32_t rankedProtection[4]{};
  int protectedCount=0;
  void prepare(Project& project,int id,const EvolveSettings& settings,int transpose=0,
               const EvolveKey* projectKey=nullptr,int track=-1) {
    const auto& ph=project.phrases[id];
    const int limit=ph.cycle && ph.cycle<ph.steps() ? ph.cycle:ph.steps();
    phrase=id;
    accent={};
    count=0;
    startCount=pitchCount=memoryCount=velocityCount=timingCount=0;
    rankedCycle=~0u;
    for (int i=0;i<PHRASE_STEPS;++i) {
      const bool selected=i<limit && settings.selected(i);
      position[i]=selected && evolveEligible(project,ph.rows[i]) ? ++count:0;
      const bool slice=selected && !position[i] && (settings.velocityMode || settings.timingMode)
          && evolveVelocityEligible(project,ph.rows[i]);
      velocityPosition[i]=position[i] || (slice && settings.velocityMode) ? ++velocityCount:0;
      if (settings.accent() && velocityPosition[i]) accent.include(settings.velocityMode,i);
      timingPosition[i]=position[i] || (slice && settings.timingMode) ? ++timingCount:0;
      pitchPosition[i]=settings.pitchCents && selected && evolvePitchEligible(project,ph.rows[i])
          ? ++pitchCount:0;
      const bool sample=(settings.starts() || settings.memory) && selected && evolveStartEligible(project,ph.rows[i]);
      startPosition[i]=settings.starts() && sample && startSupports(project,ph.rows[i],settings.range) ? ++startCount:0;
      memoryPosition[i]=settings.memory && sample ? ++memoryCount:0;
      if (position[i]) volume[i]=uint8_t(ph.rows[i].volume);
    }
    if (pitchCount && settings.pitchMode) {
      const bool quantize=track>=0 && track<PROJECT_MAX_TRACKS && project.scaleApply &&
        !project.scaleMode && (project.scaleTracksMask&(1u<<track)) && project.pitchTable.octaveSize==12;
      pitch.build(project,id,settings,pitchPosition,transpose,projectKey ? *projectKey:project.grooveSettings.pitchKey,
          quantize ? project.scaleRoot:0,quantize ? (project.scalePreset==scaleCustom ?
          project.scaleCustomMask:scalePresetMask(project.scalePreset)):0);
    }
  }
  void prepare(Project& project,int id) { prepare(project,id,project.phrases[id].evolve); }
  void rank(const EvolveSettings& e,unsigned ticks) {
    const uint8_t velocity=e.followsVelocity() ? e.velocity:0;
    const bool motion=e.activityMode>=EvolveSettings::RestRandom;
    const unsigned cycle=velocity || motion ? evolveCycle(e,ticks):0;
    if (rankedCycle==cycle && rankedVelocity==velocity && rankedSeed==e.seed &&
        rankedMode==e.velocityMode && rankedActivity==e.activityMode &&
        std::equal(e.protectedRows,e.protectedRows+4,rankedProtection)) return;
    rankedCycle=cycle;
    rankedVelocity=velocity;
    rankedSeed=e.seed;
    rankedMode=e.velocityMode;
    rankedActivity=e.activityMode;
    std::copy_n(e.protectedRows,4,rankedProtection);
    // Interaction calls rank with neutral settings and its own group. Keep
    // the original strongest-last ordering and tie break for legacy voices.
    struct Key { float level; unsigned priority; int row; };
    Key keys[PHRASE_STEPS];
    int freeCount=0;
    for (int i=0;i<PHRASE_STEPS;++i) if (position[i]) {
      if (e.protectedHit(i)) { restOrder[i]=0; continue; }
      const auto gain=velocity ? evolveVelocityAt(e,i,velocityPosition[i],velocityCount,cycle,1.f,false,&accent):1.f;
      const unsigned order=motion ? activityPriority(e,i,position[i]-1,count,cycle)
                                  : evolveBeatPriority(position[i]-1);
      keys[freeCount++]={motion ? 0.f:volume[i]*gain,order,i};
    }
    protectedCount=count-freeCount;
    std::sort(keys,keys+freeCount,[](const Key& a,const Key& b) {
      if (a.level!=b.level) return a.level<b.level;
      return a.priority==b.priority ? a.row<b.row:a.priority>b.priority;
    });
    for (int i=0;i<freeCount;++i) restOrder[keys[i].row]=uint8_t(i+1);
  }
  bool rests(const EvolveSettings& e,int row,unsigned ticks) {
    if (!e.activity || e.filling() || e.bypass || !e.selected(row) || !position[row] || e.protectedHit(row)) return false;
    rank(e,ticks);
    return restOrder[row]<=evolveRestingAt(count,e,ticks,protectedCount);
  }
};

inline float evolveMultiplier(const EvolveSettings& e,const EvolveGroup& group,int row,unsigned ticks,
                              const EvolveAccent* fillAccent=nullptr) {
  if (!e.velocity || e.bypass || !e.selected(row) || !group.velocityPosition[row]) return 1.f;
  bool returning;
  const float p=evolveProgress(e,ticks,returning);
  if (!p) return 1.f;
  return evolveVelocityAt(e,row,group.velocityPosition[row],group.velocityCount,evolveCycle(e,ticks),p,returning,
                          fillAccent ? fillAccent:&group.accent);
}

// Hit targets are stable for a whole rise and return. Give the first pair
// opposite extremes so even a small selection has an audible reference.
// The signed targets are independent of the velocity ranking and amount.
inline float evolveTimingMs(const EvolveSettings& e,const EvolveGroup& group,int row,unsigned ticks,
                            float tickRate=32.f) {
  if (!e.timing || e.bypass || !e.selected(row) || !group.timingPosition[row]) return 0.f;
  bool returning;
  const float p=evolveProgress(e,ticks,returning);
  const unsigned cycle=evolveCycle(e,ticks);
  const unsigned slot=group.timingPosition[row]-1u;
  const uint32_t key=(uint32_t(row)+1u)*0x27d4eb2du+e.seed+cycle*0x85ebca6bu;
  const uint32_t hash=evolveHash(key);
  if (e.timingMode) {
    using E=EvolveSettings;
    const unsigned n=group.timingCount;
    const float path=returning ? 2.f-p:p;
    // Signed shape in [-1,1]. Folding to one side keeps the original
    // motion audible, including separate levels for two alternating hits.
    float shape=1.f;
    switch (e.timingMode) {
      case E::Turn: {
        const auto place=(slot+n-cycle%n)%n;
        shape=n==1 ? (cycle&1 ? -1.f:1.f):1.f-2.f*place/(n-1.f);
        break;
      }
      case E::Scatter: shape=(hash&65535u)*(2.f/65535.f)-1.f; break;
      case E::Roam: shape=2.f*wanderDepth(key,path)-1.f; break;
      case E::Wave: shape=std::cos(6.28318530718f*(path-float(slot)/n)); break;
      case E::Together: shape=(cycle&1) ? -1.f:1.f; break;
    }
    if (e.timingDirection!=E::Either) {
      const bool full=e.timingMode==E::Together || (e.timingMode==E::Turn && n==1);
      const float magnitude=full ? 1.f:.5f+.5f*shape;
      shape=e.timingDirection==E::Ahead ? -magnitude:magnitude;
    }
    return shape*e.timingLimitMs(tickRate)*p;
  }
  const bool early=slot<2 ? ((slot+cycle)&1u) : (hash&1u);
  const float size=slot<2 ? 1.f : .25f+((hash>>1)&0x7fffu)*(.75f/32767.f);
  const float rate=(hash>>16)*(1.5f/65535.f)-.75f;
  return (early ? -size:size)*e.timing*(p+rate*p*(1.f-p));
}

// Walk through adjacent allowed destinations. Reconstruct at most twelve
// moves from the seed so seeking, freezing and exporting agree exactly.
inline int pitchWalk(const PitchTargets& t,uint32_t seed,float progress) {
  int choices[25],n=0,at=0;
  for (int i=0;i<25;++i) if (t.bits&(1u<<i)) {
    choices[n]=t.interval(i);
    if (std::abs(choices[n])<std::abs(choices[at])) at=n;
    ++n;
  }
  if (n<2) return n ? choices[0]:0;
  const int steps=int(progress*(6+(seed%7))+.5f);
  for (int k=0;k<steps;++k) {
    const int move=evolveHash(seed+0x9e3779b9u*unsigned(k))&1 ? 1:-1;
    at+=at==0 ? 1:at==n-1 ? -1:move;
  }
  return choices[at];
}

inline int pitchMotion(const EvolveSettings& e,const EvolveGroup& group,int row,
                       float progress,bool returning,unsigned cycle) {
  using E=EvolveSettings;
  const auto& targets=group.pitch.targets(row);
  if (!targets.moves()) return 0;
  const unsigned n=group.pitchCount,slot=group.pitchPosition[row]-1u;
  const auto seed=evolveHash((uint32_t(row)+1)*0xb5297a4du+e.seed+cycle*0x85ebca6bu);
  const bool both=e.pitchDirection==E::Both;
  float shape=1.f;
  switch (e.pitchMode) {
    case E::Turn: {
      unsigned place=(slot+n-cycle%n)%n;
      shape=n==1 ? (both && (cycle&1) ? -1.f:1.f):
        both ? 1.f-2.f*place/(n-1.f):1.f-float(place)/n;
      break;
    }
    case E::Scatter: {
      const float depth=(seed&65535u)/65535.f;
      shape=both ? 2*depth-1.f:depth;
      break;
    }
    case E::Roam:
      if (targets.scaled) return pitchWalk(targets,seed,progress);
      shape=wanderDepth(seed,returning ? 2.f-progress:progress);
      if (both) shape=2*shape-1;
      break;
    case E::Wave:
      shape=std::cos(6.28318530718f*((returning ? 2.f-progress:progress)-float(slot)/n));
      if (!both) shape=(1.f+shape)*.5f;
      break;
    case E::Together: shape=both && (cycle&1) ? -1.f:1.f; break;
  }
  if (e.pitchDirection==E::Down) shape=-shape;
  int goal=targets.nearest(int(std::lround(e.pitchCents*shape)));
  // A sparse scale can have destinations on only one side of zero.
  if (!goal && (e.pitchMode==E::Together || e.pitchMode==E::Scatter || n==1) && shape) {
    goal=targets.nearest(shape<0 ? targets.low:targets.high);
    if (!goal && both) goal=targets.nearest(shape<0 ? targets.high:targets.low);
  }
  const int unit=e.semitones && !targets.scaled ? 100:1;
  return targets.nearest(unit*int(std::lround(goal*progress/unit)));
}

// Stable per source row, including Cycle repeats. No sequencer RNG draw or
// rotation on recovery. Give the first two hits distinct, predictable depths.
inline SampleStart evolveSampleStart(const EvolveSettings& e,const EvolveGroup& group,int row,unsigned ticks) {
  if (!e.startMs || e.bypass || !e.selected(row) || !group.startPosition[row]) return {};
  const unsigned n=group.startPosition[row];
  const auto key=evolveHash((uint32_t(row)+1u)*0x165667b1u+e.seed);
  const float weight=n==1 ? 1.f:n==2 ? .25f:.25f+(key&0xffffu)*(.75f/65535.f);
  bool returning;
  return {e.startMs,weight*evolveProgress(e,ticks,returning)};
}

// Evaluate once per hit. Stable targets over the entire rise and return.
// A full return rotates the two anchor hits. No shared random state.
inline int evolvePitch(const EvolveSettings& e,const EvolveGroup& group,int row,unsigned ticks) {
  const int position=group.pitchPosition[row];
  if (!position || !e.pitchCents || e.bypass || !e.selected(row)) return 0;
  bool returning;
  const float p=evolveProgress(e,ticks,returning);
  const auto cycle=evolveCycle(e,ticks);
  if (e.pitchMode) return pitchMotion(e,group,row,p,returning,cycle);
  const auto key=evolveHash((uint32_t(row)+1u)*0xb5297a4du+e.seed+cycle*0x85ebca6bu);
  const bool down=e.pitchDirection==EvolveSettings::Down ||
    (e.pitchDirection==EvolveSettings::Both && (position<=2 ? (position-1+cycle)%2 : key&1u));
  const bool anchor=position==1 || (position==2 && e.pitchDirection==EvolveSettings::Both);
  const float depth=anchor ? 1.f:position==2 ? .5f:.25f+.75f*((key>>1)&65535u)/65535.f;
  const int unit=e.semitones ? 100:1;
  const int amount=unit*int(std::lround((e.pitchCents/unit)*depth*p));
  return down ? -amount:amount;
}

inline int combinedPitch(int base,int movement) {
  return std::clamp(base+movement,-EvolveSettings::maxPitch,EvolveSettings::maxPitch);
}

inline float noteTimingMs(const PhraseRow& row,float offset,float rate) {
  const float limit=row.dynamics.wideTiming ? StepDynamics::maxMicros*.001f:30.f;
  return std::clamp(row.dynamics.timingUs(rate)*.001f+offset,-limit,limit);
}

inline float combinedTimingMs(const PhraseRow& row,const EvolveSettings& e,float offset,float rate) {
  if (!e.timingMode) return noteTimingMs(row,offset,rate);
  constexpr float limit=StepDynamics::maxMicros*.001f;
  return std::clamp(row.dynamics.timingUs(rate)*.001f+offset,-limit,limit);
}

#include "evolve_cut.h"

// Only plain sample hits or a single SLI reach this path. Resolve the
// source window for the selected Chain occurrence, using the same unsigned
// transpose, pitch clamp and explicit slice precedence as the player.
inline uint32_t evolveStartFrames(const Project& p,const PhraseRow& row,int transpose,SampleStart start) {
  const auto& inst=p.instruments[row.instrument];
  const auto& s=inst.chip.sample;
  const uint8_t count=sampleActsAsSliced(&s) ? sampleDecodeSliceCount(s.slice):0;
  uint8_t index=0;
  if (count) {
    const uint8_t pitch=row.note+(inst.transposeEnabled ? transpose:0);
    if (pitch!=EMPTY_VALUE_8) index=std::min<int>(pitch,p.pitchTable.length-1)%count;
    for (auto fx:row.fx) if (fx.command==fxSLI && fx.value) index=fx.value-1;
  }
  const auto w=samplePlaybackWindow(s,s.start,s.end,count,index);
  return w.last>w.first ? start.offset(w.last-w.first,s.sampleRate):0;
}

// Evaluate the editor draft, which may have a different selection and settings
// from the committed phrase. Only the reachable source rows are materialized.
inline bool renderFrozenPhrase(Project& p,int id,const EvolveSettings& e,Phrase& result,int transpose=0,
                               const EvolveKey* key=nullptr,int track=-1,const SampleCut* captured=nullptr,
                               int song=-1,int bar=-1) {
  if (id<0 || id>=PROJECT_MAX_PHRASES || !e.frozen || e.bypass || !e.enabled()) return false;
  EvolveGroup group;
  group.prepare(p,id,e,transpose,key,track);
  evolveFill::Plan fill;
  if (e.filling()) fill.prepareFor(p,p.phrases[id],e);
  evolveFill::ScalePlan scale;
  const bool scaled=e.filling() && e.fill.scaleRange;
  if (scaled) scale.build(p,id,e,fill,evolveFill::ScaleContext::at(p,track,transpose,p.scaleRoot,p.scalePreset),
                          key ? *key:p.grooveSettings.pitchKey);
  if (!(scaled ? scale.count:fill.count) && !group.memoryCount && !group.pitchCount && !group.startCount &&
      !(group.velocityCount && e.velocity) && !(group.timingCount && e.timing) && !(group.count && e.activity && !e.filling())) return false;
  const StepMask required=e.activity && !e.filling() ?
      playbackRequiredHits(p,id,track,song,bar,nullptr,true):StepMask{};
  result=p.phrases[id];
  result.evolve={};
  for (int i=0;i<result.steps();++i) {
    auto& row=result.rows[i];
    if (e.filling() && (scaled ? scale.resolve(p.phrases[id],e,fill,i,e.frozenTick,row):
                                 fill.resolve(p.phrases[id],e,i,e.frozenTick,row))) continue;
    auto& d=row.dynamics;
    if (group.pitchPosition[i])
      d.pitchCents=int16_t(combinedPitch(d.pitchCents,evolvePitch(e,group,i,e.frozenTick)));
    if (group.startPosition[i] && e.range.active()) {
      const auto& inst=p.instruments[row.instrument];
      const auto& s=inst.chip.sample;
      auto original=sampleMotion::originalIndex(s,inst,row,p.pitchTable.length,transpose);
      auto cut=sampleMotion::resolve(s,row,original,e,group.startPosition[i],group.startCount,i,
        e.frozenTick,0,p.tickRate,captured?captured+i:nullptr);
      if (cut.valid()) {d.cut=cut;d.startMicros=0;}
    } else if (group.startPosition[i] && !d.cut.valid()) {
      auto start=evolveSampleStart(e,group,i,e.frozenTick);
      start.baseMicros=d.startMicros;
      const auto frames=evolveStartFrames(p,row,transpose,start);
      d.startMicros=SampleStart::micros(frames,p.instruments[row.instrument].chip.sample.sampleRate);
    }
    d.held={};
    if (group.timingPosition[i] && e.timing) {
      const float timing=evolveTimingMs(e,group,i,e.frozenTick,p.tickRate);
      d.micros=int32_t(std::lround(1000.*combinedTimingMs(row,e,timing,p.tickRate)));
      d.wideTiming=d.micros && (d.wideTiming || e.timingMode);
    }
    if (!group.position[i] && !group.velocityPosition[i] && !group.memoryPosition[i]) continue;
    if (group.position[i]) d.rest=!required.has(i) && group.rests(e,i,e.frozenTick);
    const float memory=group.memoryPosition[i] ? e.memoryGain(e.heldLoad[i]/240.f):1.f;
    const float velocity=evolveMultiplier(e,group,i,e.frozenTick,
      e.filling() ? (scaled ? &scale.accent:&fill.accent):nullptr);
    const float amount=velocity*memory;
    if (amount<1.f) {
      const auto input=row.hasTrim() ? d.input:uint8_t(row.volume);
      const auto gain=std::clamp<long>(std::lround(row.trim()*amount*65535.f),1,65535);
      // Preserve the pre-Memory strength even when printing a previous copy.
      const auto source=std::clamp<long>(std::lround(row.sourceTrim()*velocity*65535.f),1,65535);
      d.input=input;
      d.gain=uint16_t(gain);
      d.sourceGain=source>gain ? uint16_t(source):0;
      row.volume=d.level();
    }
  }
  return true;
}
