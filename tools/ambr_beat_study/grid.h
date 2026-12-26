#pragma once
// Isolated study. No application or project format changes.
#include "phrase_evolve.h"
#include "touch_tempo_detect.h"
#include <optional>

namespace beatStudy {
using sampleMotion::U;
using sampleMotion::Wide;
using sampleMotion::Window;
using sampleMotion::Move;

// Beat 1 is an absolute PCM frame. From/To crop the list, never rephase it.
// One step is units/4 source beats. Compute each boundary independently.
// rate <=192 kHz, BPM in thousandths. Search over feasible indices only.
struct Lattice {
  U one, rate, milli, units;
  bool valid() const {
    return rate>=8000 && rate<=192000 && milli>=3000 && milli<=500000 &&
           units && units<=32 && !(units&(units-1));
  }
  Wide frame(U i) const {
    return one+(Wide(i)*rate*15000*units+milli/2)/milli;
  }
  struct Range { U first=0, end=0; U count() const { return end-first; } };
  Range candidates(Window area) const {
    if (!valid() || !area.valid() || one>=area.last) return {};
    // Greatest i whose rounded boundary is <= f. At least one frame per
    // step. Even (2^32-1)*500000 fits in uint64.
    const Wide num=Wide(rate)*15000*units;
    auto lastAt=[&](U f) {return U(((Wide(f-one)+1)*milli-1-milli/2)/num);};
    const U a=area.first<=one ? 0:lastAt(area.first-1)+1;
    const U b=lastAt(area.last);
    return b>a ? Range{a,b}:Range{};
  }
  Window choose(Window area,Move m,U previous=UINT32_MAX) const {
    auto range=candidates(area);
    if (!range.count()) return {};
    const U lo=range.first,hi=range.end-1;
    U k=sampleMotion::pick(lo,hi,lo,m);
    if (m.mode==EvolveSettings::Scatter && m.eachHit && frame(k)==previous) {
      const U radius=U(std::llround((hi-lo)*std::clamp(m.progress,0.,1.)*std::clamp(m.amount,0,100)/100.));
      if (radius) {
        const U alt=lo+U(Wide(evolveHash(sampleMotion::key(m)^0x85ebca6bu))*radius>>32);
        k=alt+(alt>=k);
      }
    }
    return {U(frame(k)),U(frame(k+1))};
  }
};

// Sketch for an optional first-pulse suggestion. Reuse 30b novelty peaks
// on a worker. For the study, recompute them on a copy. No meter inference.
struct Hint { double phase, support; };
inline std::optional<Hint> phase(const touch::tempo::Input& x,double bpm) {
  if (!(bpm>=3 && bpm<=500) || !x.parts) return {};
  const double beat=60/bpm,gate=std::min(.025,.12*beat);
  touch::tempo::detail::Hits hits;
  std::atomic<bool> stop(false);
  double total=0;
  for (int i=0;i<x.parts;++i) {
    for (auto h:touch::tempo::detail::onsets(x,i,stop)) {
      h.time+=double(x.start[i]-x.first)/x.rate;
      total+=h.weight;
      hits.push_back(h);
    }
  }
  if (hits.size()<4 || !total) return {};
  double best=0,offset=0;
  for (auto center:hits) {
    double sum=0,w=0;
    for (auto h:hits) {
      const double d=std::remainder(h.time-center.time,beat);
      if (std::abs(d)>gate) continue;
      sum+=d*h.weight;
      w+=h.weight;
    }
    if (w>best) { best=w; offset=center.time+sum/w; }
  }
  if (best<.60*total) return {};
  // Use the earliest matching attack in the first excerpt, not a projected
  // beat in leading silence. This may still be a pickup, not bar one.
  for (auto h:hits) {
    if (h.time>=double(x.frames)/x.rate) break;
    const double d=std::remainder(h.time-offset,beat);
    if (std::abs(d)<=gate) return Hint{std::max(0.,h.time-d),best/total};
  }
  return {};
}
} // namespace beatStudy
