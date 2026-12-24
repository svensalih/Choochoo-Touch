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

  uint32_t offset(uint32_t length,uint32_t rate) const {
    if (!amountMs || !(fraction>0) || !rate) return 0;
    const auto keep=uint32_t((uint64_t(rate)+199)/200); // retain at least 5 ms
    if (length<=keep) return 0;
    const auto request=uint32_t((uint64_t(amountMs)*rate+500)/1000);
    // Limit the target before scaling. Short chops still use the full rise.
    const auto limit=std::min({request,length/4,length-keep,rate/20});
    return uint32_t(std::lround(double(limit)*std::min(fraction,1.f)));
  }
};
