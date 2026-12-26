#pragma once
#include <cstdint>

// All zeros are the legacy representation. Cut windows are half-open in source
// frames. Keep them inline: Phrase is copied byte-for-byte by Undo and the mixer.
struct SampleCut {
  uint32_t first,last,source;
  bool valid() const { return source && first<last; }
  bool operator==(const SampleCut& b) const {
    return first==b.first && last==b.last && source==b.source;
  }
};

struct StartPattern {
  enum Scope : uint8_t { Classic, Current, Chops, Whole };
  // Current: microseconds or hundredths of a percent. Chops: one-based
  // inclusive. Whole: millionths of trim, length in us or 1/960 beat.
  uint32_t low,high,length;
  uint8_t scope,motion,amount,unit;
  uint8_t eachHit;
  bool active() const { return scope && amount; }
  bool valid() const {
    if (!scope) return !(low || high || length || motion || amount || unit || eachHit);
    if (!motion || motion>5 || !amount || amount>100 || unit>1 || eachHit>1 || low>high ||
        (eachHit && (motion!=2 || scope==Current))) return false;
    if (scope==Current) return !length && high && high<=(unit?10000u:UINT32_MAX);
    if (scope==Chops) return !length && !unit && low>=1 && high<=128;
    return scope==Whole && low<high && high<=1000000 && length && (!unit || length<=15360);
  }
  bool operator==(const StartPattern& b) const {
    return low==b.low && high==b.high && length==b.length && scope==b.scope &&
      motion==b.motion && amount==b.amount && unit==b.unit && eachHit==b.eachHit;
  }
};
