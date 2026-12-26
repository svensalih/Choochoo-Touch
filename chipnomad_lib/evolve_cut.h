#pragma once
// Included by phrase_evolve.h after its shared clock and motion helpers.
namespace sampleMotion {
using U=uint32_t;
using Wide=uint64_t;
struct Window {
  U first,last; // half-open, in source frames
  bool valid() const { return first<last; }
  bool operator==(const Window& o) const { return first==o.first && last==o.last; }
  U length() const { return valid()?last-first:0; }
};
// Length in microseconds or 1/960 of a beat. BPM is represented in tenths.
// Round once, clamp before subtracting. A short allowed region stays playable.
inline U duration(U amount,bool beats,U bpm10,U rate,U available) {
  if (!rate || !available || !amount || (beats&&!bpm10)) return 0;
  const Wide denom=beats ? Wide(bpm10)*8:1000000;
  // 600/960 = 5/8. This trial supports up to 16 beats.
  if (beats && amount>16*960) return 0;
  const Wide num=Wide(rate)*amount*(beats?5:1);
  const Wide frames=num/denom+((num%denom)*2>=denom);
  return U(std::min<Wide>(available,std::max<Wide>(frames,(Wide(rate)+199)/200)));
}

inline U songTempo(float tickRate) {
  return tickRate>0 && tickRate<100000 ? U(std::lround(25.*tickRate)):0;
}
// Song-relative cuts depend on the project clock as well as the source.
// A frozen take, Grid, Natural and fixed milliseconds keep their source frames.
inline U readingStamp(const EvolveSettings& e,float tickRate) {
  const auto& cfg=e.range;
  const U map=e.beatStamp();
  if (e.frozen || cfg.scope!=StartPattern::Whole || !cfg.unit || cfg.natural) return map;
  return map^(songTempo(tickRate)*0x9e3779b9u);
}

struct Move {
  int mode; // EvolveSettings::Turn .. Together
  U row, slot, count, seed, cycle;
  Wide grid; // time of the source step, independent of Drift
  double progress; // 0..1 from evolveProgress
  bool returning,eachHit;
  int amount; // 0..100. Production must bypass this whole resolver at Off.
};
inline U key(const Move& m) {
  U k=(m.row+1)*0xb5297a4du+m.seed+m.cycle*0x85ebca6bu;
  if (m.eachHit) k+=U(m.grid)*0x9e3779b9u+U(m.grid>>32)*0x6a09e667u;
  return evolveHash(k);
}
inline U pick(U lo,U hi,U anchor,Move m) {
  if (lo>hi || !m.count || m.slot>=m.count) return lo;
  anchor=std::clamp(anchor,lo,hi);
  const double p=std::clamp(m.progress,0.,1.);
  const U radius=U(std::llround(double(hi-lo)*std::clamp(m.amount,0,100)*p/100.));
  const U a=anchor-std::min(anchor-lo,radius), b=anchor+std::min(hi-anchor,radius);
  if (a==b) return a;
  const double t=m.returning?2-p:p;
  using E=EvolveSettings;
  double q=0;
  switch(m.mode) {
    case E::Turn:{
      const U n=m.count>1?m.count:4;
      q=double((m.slot+m.cycle%n)%n)/(n-1);
      break;
    }
    case E::Scatter: // Equal-width bins, including the first and last chop.
      return a+U((Wide(key(m))*(Wide(b)-a+1))>>32);
    case E::Roam:
      m.eachHit=false;
      q=wanderDepth(key(m),float(t));
      break;
    case E::Wave:
      q=.5-.5*std::cos(6.283185307179586*(t*.5-double(m.slot)/m.count));
      break;
    case E::Together:return b;
    default:return anchor;
  }
  return a+U(std::llround((b-a)*std::clamp(q,0.,1.)));
}
inline Window freeChop(Window trim,Window range,U anchor,U length,Move m) {
  range={std::max(range.first,trim.first),std::min(range.last,trim.last)};
  if (!range.valid() || !length) return {};
  length=std::min(length,range.length());
  const U a=pick(range.first,range.last-length,anchor,m);
  return {a,a+length};
}
inline Window fromSample(const InstrumentSample& s,U count=0,U slice=0) {
  if (count>128 || (count&&slice>=count) || !s.sampleRate || !s.data || s.start>=s.end) return {};
  const auto w=samplePlaybackWindow(s,s.start,s.end,count,slice);
  if (w.reverse || w.first<sampleFirst(s) || w.last>sampleLast(s) || w.last<=w.first ||
      w.last>s.frameCount) return {};
  return {w.first,w.last};
}
struct Choice {
  Window w;
  U index;
};
inline Choice select(const InstrumentSample& s,U lo,U hi,U original,Move m) {
  const U count=sampleDecodeSliceCount(s.slice);
  if (!sampleActsAsSliced(&s) || !count || hi>=count || lo>hi || original>=count) return {};
  const U index=pick(lo,hi,original,m);
  return {fromSample(s,count,index),index};
}


// Guard snapshots against edited boundaries, remapped notes and replacement
// audio. Use a bounded set of source probes rather than scanning PCM at noteOn.
inline U signature(const InstrumentSample& s,const PhraseRow& row) {
  U id=SampleAgeFreeze::identify(s);
  auto add=[&](U x){id=(id^x)*16777619u;};
  add(row.note); add(row.instrument);
  for (auto fx:row.fx) if (fx.command==fxSLI) add(fx.value);
  if (s.data && s.frameCount && (s.channels==1 || s.channels==2)) {
    for (U j=0;j<16;++j) {
      size_t k=size_t(Wide(s.frameCount-1)*j/15)*s.channels;
      add(uint16_t(s.data[k]));
      if (s.channels==2) add(uint16_t(s.data[k+1]));
    }
  }
  return id?id:1;
}
inline bool matches(const InstrumentSample& s,const PhraseRow& row,SampleCut cut) {
  return cut.valid() && cut.last<=sampleLast(s) && cut.first>=sampleFirst(s) &&
    cut.last<=s.frameCount && cut.source==signature(s,row);
}

inline U sliceAt(const InstrumentSample& s,U first) {
  U a=0,b=sampleDecodeSliceCount(s.slice);
  while (a+1<b) {
    U mid=(a+b)/2;
    if (fromSample(s,sampleDecodeSliceCount(s.slice),mid).first<=first) a=mid;
    else b=mid;
  }
  return a;
}
inline U originalIndex(const InstrumentSample& s,const Instrument& inst,const PhraseRow& row,
                       int pitchCount,int transpose) {
  const U count=sampleDecodeSliceCount(s.slice);
  if (!count) return 0;
  for (auto fx:row.fx) if (fx.command==fxSLI && fx.value) return (fx.value-1)%count;
  const uint8_t pitch=row.note+(inst.transposeEnabled ? transpose:0);
  return pitch==EMPTY_VALUE_8 ? 0:std::min<int>(pitch,pitchCount-1)%count;
}
inline U scale(U v,U n,U d) { return U((Wide(v)*n+d/2)/d); }
inline Window search(Window whole,const StartPattern& cfg) {
  return {whole.first+scale(cfg.low,whole.length(),1000000),
          whole.first+scale(cfg.high,whole.length(),1000000)};
}
inline U currentFrame(const StartPattern& cfg,U v,U n,U rate) {
  const Wide k=cfg.unit? n:rate,d=cfg.unit?10000:1000000;
  return U(std::min<Wide>(n,(k*v+d/2)/d));
}
inline double currentMotion(Move m) {
  // Current Chop uses the continuous, per-cycle trajectories from the
  // first study. The other scopes quantize only after constraining reach.
  const double p=m.progress,t=m.returning?2-p:p;
  m.eachHit=false;
  switch(m.mode) {
    case EvolveSettings::Turn:
      return p*(m.count<2?1.:1.-double((m.slot+m.count-m.cycle%m.count)%m.count)/(m.count-1));
    case EvolveSettings::Scatter:return p*(key(m)&65535u)/65535.;
    case EvolveSettings::Roam:return p*wanderDepth(key(m),float(t));
    case EvolveSettings::Wave:return p*(.5-.5*std::cos(6.283185307179586*(t*.5-double(m.slot)/m.count)));
    default:return p;
  }
}
// The same list drives the waveform and the resolver. A fixed length must
// fit inside the selection. Natural uses the next accepted onset or To.
inline U onsetSource(const InstrumentSample& s) {
  return signature(s,PhraseRow{});
}
inline U starts(const OnsetBank& bank,const StartPattern& cfg,Window area,U length,U* out) {
  if (!cfg.transient || !area.valid() || bank.count>OnsetBank::capacity) return 0;
  U n=0;
  for (U i=0;i<bank.count;++i) {
    const U f=bank.frame[i];
    if (f<area.first || f>=area.last || bank.strength[i]+cfg.transient<101) continue;
    if (!cfg.natural && length>area.last-f) break;
    out[n++]=f;
  }
  return n;
}
// Pick a different reachable index without retrying on the audio thread.
inline U another(U begin,U last,U base,U selected,Move m) {
  const U radius=U(std::llround(double(last-begin)*std::clamp(m.amount,0,100)*std::clamp(m.progress,0.,1.)/100.));
  const U lo=base-std::min(base-begin,radius),hi=base+std::min(last-base,radius);
  if (lo==hi) return selected;
  U alt=lo+U(Wide(evolveHash(key(m)^0x85ebca6bu))*(hi-lo)>>32);
  return alt+(alt>=selected);
}
#include "beat_grid.h"
inline Window transientChop(const OnsetBank& bank,const StartPattern& cfg,Window area,
                            U anchor,U length,Move m,U previous) {
  U frames[OnsetBank::capacity];
  const U n=starts(bank,cfg,area,length,frames);
  if (!n) return {};
  U base=0;
  while (base+1<n && Wide(frames[base])+frames[base+1]<Wide(anchor)*2) ++base;
  U selected=pick(0,n-1,base,m);
  if (m.eachHit && m.mode==EvolveSettings::Scatter && frames[selected]==previous) {
    selected=another(0,n-1,base,selected,m);
  }
  const U start=frames[selected];
  const U end=cfg.natural ? (selected+1<n ? frames[selected+1]:area.last):start+length;
  return {start,end};
}
inline SampleCut resolve(const InstrumentSample& s,const PhraseRow& row,U original,
                        const EvolveSettings& e,U rank,U count,U index,U ticks,Wide grid,
                        float tickRate,const SampleCut* captured=nullptr,
                        const OnsetBank* bank=nullptr,U previous=UINT32_MAX) {
  const auto& cfg=e.range;
  const auto& d=row.dynamics;
  const auto fixed=matches(s,row,d.cut)?d.cut:SampleCut{};
  if (!cfg.active() || e.bypass || !rank || !count || !cfg.valid()) return fixed;
  if (e.frozen && cfg.scope!=StartPattern::Current) {
    const auto& held=captured?*captured:d.held;
    return matches(s,row,held)?held:fixed;
  }
  const auto whole=fromSample(s);
  const auto base=fromSample(s,sampleDecodeSliceCount(s.slice),original);
  if (!base.valid() || !whole.valid()) return fixed;
  bool back=false;
  const auto p=evolveProgress(e,ticks,back);
  Move m{cfg.motion,index,rank-1,count,e.seed,evolveCycle(e,ticks),grid,p,back,!!cfg.eachHit,cfg.amount};
  Window w{};
  if (cfg.scope==StartPattern::Current) {
    const U n=base.length(),keep=(s.sampleRate+199)/200;
    const U max=n>keep?n-keep:0;
    const U floor=std::min(max,SampleStart{0,0,d.startMicros}.offset(n,s.sampleRate));
    auto frame=[&](U value){return std::clamp(currentFrame(cfg,value,n,s.sampleRate),floor,max);};
    const U a=frame(cfg.low),b=frame(cfg.high);
    w={base.first+a+U(std::llround((b-a)*currentMotion(m)*cfg.amount/100.)),base.last};
  } else if (cfg.scope==StartPattern::Chops) {
    const U n=sampleDecodeSliceCount(s.slice);
    if (!n || cfg.low>n) return fixed;
    w=select(s,cfg.low-1,std::min(cfg.high,n)-1,original,m).w;
  } else {
    const auto area=search(whole,cfg);
    const U bpm10=songTempo(tickRate);
    if (cfg.grid) {
      if (row.instrument>=PROJECT_MAX_INSTRUMENTS) return fixed;
      auto gridMap=BeatGrid::make(s,e.beats[row.instrument],cfg,whole,bpm10);
      w=gridMap.choose(base.first,m,previous);
      return w.valid()?SampleCut{w.first,w.last,signature(s,row)}:fixed;
    }
    const U length=duration(cfg.length,cfg.unit,bpm10,s.sampleRate,area.length());
    if (cfg.transient && bank && bank->source==onsetSource(s))
      w=transientChop(*bank,cfg,area,base.first,length,m,previous);
    // Missing analysis, silence or a selection without usable hits keeps
    // Preview 31 Free behaviour within the requested boundaries.
    if (!w.valid()) w=freeChop(whole,area,base.first,length,m);
  }
  return w.valid()?SampleCut{w.first,w.last,signature(s,row)}:fixed;
}
} // namespace sampleMotion
