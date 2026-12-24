#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>

// A one-shot reading instruction, consumed at noteOn after transposition,
// trim and slice resolution. Distances are source PCM frames, not channels
// or mixer frames. Never change the window itself or the running playhead.
struct SampleStart {
  static constexpr int maxMs=50;
  uint8_t amountMs=0;
  float fraction=0;
  uint16_t baseMicros=0; // A saved hit remains audible even with Evolve bypassed.

  static uint16_t micros(uint32_t frames,uint32_t rate) {
    return rate ? uint16_t((uint64_t(frames)*1000000+rate/2)/rate):0;
  }

  uint32_t offset(uint32_t length,uint32_t rate) const {
    if (!rate || (!baseMicros && (!amountMs || !(fraction>0)))) return 0;
    const auto keep=uint32_t((uint64_t(rate)+199)/200); // retain at least 5 ms
    if (length<=keep) return 0;
    const auto limit=std::min({length/4,length-keep,rate/20});
    const auto base=std::min(limit,uint32_t((uint64_t(baseMicros)*rate+500000)/1000000));
    if (!amountMs || !(fraction>0)) return base;
    // Each new generation may use only the remaining safe part of the window.
    const auto request=uint32_t((uint64_t(amountMs)*rate+500)/1000);
    return base+uint32_t(std::lround(double(std::min(request,limit-base))*std::min(fraction,1.f)));
  }
};
