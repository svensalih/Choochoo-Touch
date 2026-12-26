#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>

// Study only. Values are basis points of THIS window, or microseconds.
// A fixed offset is a floor. A new range never winds a printed hit back.
namespace study {
struct Span {
  uint32_t low,high,limit;
  uint32_t at(double depth) const {
    return low+uint32_t(std::llround((high-low)*std::clamp(depth,0.,1.)));
  }
};
struct Range {
  bool enabled=false,percent=false;
  uint32_t low=0,high=0,base=0;
  double depth=0;
  Span resolve(uint32_t length,uint32_t rate) const {
    if (!rate || !length) return {};
    const uint32_t tail=rate/200+(rate%200!=0);
    const uint32_t limit=length>tail ? length-tail:0;
    const auto floor=std::min(base,limit);
    const auto frames=[&](uint32_t v) {
      const uint64_t scale=percent ? length:rate;
      const uint64_t divisor=percent ? 10000:1000000;
      const uint64_t distance=(std::min(v,percent?10000u:UINT32_MAX)*scale+divisor/2)/divisor;
      return std::clamp(uint32_t(std::min<uint64_t>(limit,distance)),floor,limit);
    };
    return {frames(std::min(low,high)),frames(std::max(low,high)),limit};
  }
};
} // namespace study
