#pragma once
#include <stdint.h>

// Persisted in the groove block. Zero initialization is a complete bypass.
struct DriftSettings {
  uint8_t amount; // maximum displacement, ms
  uint8_t speed;  // 0..3 -> 1, 2, 4, 8 beats per new target
  uint8_t pull;   // percent of the previous displacement removed per target
};

// One deterministic trajectory per track, sampled at the *nominal* trigger tick.
// No note counters, UI randomness or feedback into the transport clock.
struct DriftClock {
  uint32_t random;
  int phase; // 8 units/tick at speed 0, down to 1 unit/tick at speed 3
  double from, to;
  int shift, nextShift; // signed audio frames
  int tickFrames;
  int elapsed; // nominal ticks since last note, saturated at 3
  int delay; // local offset within the tick currently being rendered

  void target(const DriftSettings& d) {
    from=to;
    random^=random<<13;
    random^=random>>17;
    random^=random<<5;
    to=from*(1.-d.pull/100.)+.65*(double(random)/2147483648.-1.);
    if (to>1.) to=2.-to;
    if (to< -1.) to=-2.-to;
  }
  int frames(int amount, int hz, int limit) const {
    double t=phase/192.;
    double ms=amount*(from+(to-from)*t*t*(3.-2.*t));
    const int n=int(ms*hz/1000.+(ms<0 ? -.5:.5));
    return n>limit ? limit : n< -limit ? -limit : n;
  }
  void tick(const DriftSettings& d,int track,int hz,int tickFrames) {
    this->tickFrames=tickFrames;
    delay=0;
    if (!d.amount || d.speed>3 || d.pull>100 || hz<=0 || tickFrames<2) {
      *this={};
      return;
    }
    if (!random) {
      random=0x414d4252u ^ (0x9e3779b9u*unsigned(track));
      target(d);
    }
    if (elapsed<3) ++elapsed;
    shift=frames(d.amount,hz,tickFrames-1);
    phase+=8>>d.speed;
    if (phase>=192) {
      phase-=192;
      target(d);
    }
    nextShift=frames(d.amount,hz,tickFrames-1);
  }
};
