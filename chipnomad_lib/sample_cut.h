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

// Derived once per instrument on a private PCM snapshot. The player reads
// this fixed-size array, including during a live threshold change.
struct OnsetBank {
  static constexpr unsigned capacity=128;
  uint32_t source,frame[capacity];
  uint8_t strength[capacity],count;
};

// Source time belongs to a phrase and instrument. Never change the song clock.
// Keep these values trivially copyable for audio snapshots, Duplicate and Undo.
struct BeatSource {
  uint32_t source,first,milliBpm;
  bool valid() const { return source && first<UINT32_MAX && milliBpm>=3000 && milliBpm<=500000; }
};

struct StartPattern {
  enum Scope : uint8_t { Classic, Current, Chops, Whole };
  // Current: microseconds or hundredths of a percent. Chops: one-based
  // inclusive. Whole: millionths of trim, length in us or 1/960 beat.
  uint32_t low,high,length;
  uint8_t scope,motion,amount,unit;
  uint8_t eachHit;
  // 0 keeps Preview 31 Free behaviour. 1..101 represents 0..100%.
  uint8_t transient,natural;
  uint8_t grid; // 0 off, otherwise 1,2,4,8,16,32 quarter-beats. natural = one cell.
  bool active() const { return scope && amount; }
  bool valid() const {
    if (grid && (transient || scope!=Whole || grid>32 || (grid&(grid-1)))) return false;
    if (transient>101 || natural>1 || (natural && !transient && !grid) ||
        (transient && scope!=Whole)) return false;
    if (!scope) return !(low || high || length || motion || amount || unit || eachHit);
    if (!motion || motion>5 || !amount || amount>100 || unit>1 || eachHit>1 || low>high ||
        (eachHit && (motion!=2 || scope==Current))) return false;
    if (scope==Current) return !length && high && high<=(unit?10000u:UINT32_MAX);
    if (scope==Chops) return !length && !unit && low>=1 && high<=128;
    return scope==Whole && low<high && high<=1000000 && length && (!unit || length<=15360);
  }
  bool operator==(const StartPattern& b) const {
    return low==b.low && high==b.high && length==b.length && scope==b.scope &&
      motion==b.motion && amount==b.amount && unit==b.unit && eachHit==b.eachHit &&
      transient==b.transient && natural==b.natural && grid==b.grid;
  }
};
