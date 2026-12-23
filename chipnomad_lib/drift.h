#pragma once
#include <stdint.h>

// Persisted in the groove block. Zero initialization is a complete bypass.
struct DriftSettings {
  enum Direction : uint8_t { Free, Ahead, Behind, Pendulum };
  enum Limit : uint8_t { Hold, Return, Bounce, Continue };
  uint16_t amount; // ms or index 1..8 (1/32 beat through 4 beats)
  uint8_t speed;   // log2 beats per leg
  uint8_t pull;    // Free: percent pulled towards the grid per target
  uint8_t direction, beats, limit;

  bool extended() const { return amount && (direction || beats || amount>24 || speed>3); }
  bool valid() const {
    return beats<=1 && amount<=(beats ? 8:500) && speed<=6 && pull<=100 &&
           direction<=Pendulum && limit<=Continue &&
           ((direction==Ahead || direction==Behind) || !limit);
  }
  double ticks(double rate) const {
    return beats ? (amount ? .75*(1u<<(amount-1)):0.) : amount*rate/1000.;
  }
  // At least two ticks of travel per tick of displacement. Even on
  // the fastest return the source clock never runs backwards.
  int minimumSpeed(double rate) const {
    int s=0;
    while (s<6 && (24<<s)<ticks(rate)*2.) ++s;
    return s;
  }
  int period(double rate) const { const int low=minimumSpeed(rate); return 24<<(speed<low ? low:speed); }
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

  // Wide Drift maps source ticks to monotonically increasing render
  // times. lead is the next source tick minus the current transport tick.
  // Never accumulate rounded audio frames, even for long Continue runs.
  bool wide, blocked;
  int64_t lead;
  double offset, position;
  uint8_t direction, limit;
  int currentMs;

  void target(const DriftSettings& d) {
    from=to;
    random^=random<<13;
    random^=random>>17;
    random^=random<<5;
    to=from*(1.-d.pull/100.)+.65*(double(random)/2147483648.-1.);
    if (to>1.) to=2.-to;
    if (to< -1.) to=-2.-to;
  }
  void beginWide(int track) {
    *this={};
    wide=true;
    random=0x414d4252u ^ (0x9e3779b9u*unsigned(track));
  }
  double due() const { return lead+offset; }
  void advance(const DriftSettings& d,double rate) {
    ++lead;
    double desired=0.;
    if (d.extended() && !blocked) {
      if (direction!=d.direction || limit!=d.limit) {
        direction=d.direction;
        limit=d.limit;
        position=from=to=0.;
      }
      const double step=1./d.period(rate);
      const double depth=d.ticks(rate);
      if (direction==DriftSettings::Free) {
        if (!position) target(d);
        position+=step;
        if (position>=1.-1e-10) { position=0.; desired=to*depth; }
        else desired=depth*(from+(to-from)*position*position*(3.-2.*position));
      } else {
        const double sign=direction==DriftSettings::Ahead ? -1.:1.;
        position+=step;
        if (direction==DriftSettings::Pendulum) {
          if (position>=4.) position-=4.;
          desired=depth*(position<1. ? position:position<3. ? 2.-position:position-4.);
        } else if (limit==DriftSettings::Continue) {
          // Amount is distance per leg, not a ceiling. Parameter changes
          // affect only the next increment, never multiply past travel.
          desired=offset+sign*step*depth;
        } else if (limit==DriftSettings::Hold) {
          if (position>1.) position=1.;
          desired=sign*depth*position;
        } else {
          if (limit==DriftSettings::Bounce && position>=2.) position-=2.;
          if (position>2.) position=2.;
          desired=sign*depth*(position<1. ? position:2.-position);
        }
      }
    }
    // Slew even after a live edit, bypass or tempo change. Spacing is
    // always at least half a render tick. Never skip or replay a source row.
    const double error=desired-offset;
    offset+=error<-.5 ? -.5:error>.5 ? .5:error;
    if (offset>-1e-9 && offset<1e-9) offset=0.;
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
    currentMs=int(1000.*shift/hz+(shift<0 ? -.5:.5));
    phase+=8>>d.speed;
    if (phase>=192) {
      phase-=192;
      target(d);
    }
    nextShift=frames(d.amount,hz,tickFrames-1);
  }
};
