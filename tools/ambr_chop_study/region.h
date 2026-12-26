#pragma once
// Standalone experiment, not part of the production project format.
#include "phrase_evolve.h"
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace trial {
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

// Tiny fixture format for validating exact cuts, NOT a CCT writer.
// Source revision identifies a specific sample, trim and slice configuration.
struct Snapshot {
  U revision;
  Window w;
  U chop; // 0 free, 1..128 stored slice
  void encode(uint8_t* out) const {
    for (U v:{revision,w.first,w.last,chop})
      for (int j=0;j<4;++j) *out++=uint8_t(v>>(8*j));
  }
  static Snapshot decode(const uint8_t* data,size_t n,U current,const InstrumentSample& s) {
    if (n!=16 || !data || !current) return {};
    auto get=[&]{
      U v=0;
      for (int j=0;j<4;++j) v|=U(*data++)<<(8*j);
      return v;
    };
    Snapshot r{get(),{get(),get()},get()};
    auto trim=fromSample(s);
    if (r.revision!=current || !r.w.valid() || !trim.valid() ||
        r.w.first<trim.first || r.w.last>trim.last || r.chop>128) return {};
    if (r.chop) {
      auto count=sampleDecodeSliceCount(s.slice);
      if (r.chop>count || !(r.w==fromSample(s,count,r.chop-1))) return {};
    }
    return r;
  }
};
}
