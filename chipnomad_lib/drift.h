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

// Source numbers match the panel (1..8). Zero is independent. A linked
// track retains its own settings, including when its follow amount is zero.
struct DriftLink {
  uint8_t source;
  int8_t percent;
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
  uint64_t serial; // number of consumed source ticks since wide start
  bool following;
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
  void stepTo(double desired,double maxStep=.5) {
    ++lead;
    ++serial;
    // A leader keeps at least half a render tick between source ticks.
    // A late join can use 0.4 tick spacing until it reaches the leader.
    const double error=desired-offset;
    offset+=error< -maxStep ? -maxStep:error>maxStep ? maxStep:error;
    if (offset>-1e-9 && offset<1e-9) offset=0.;
  }
  void advance(const DriftSettings& d,double rate) {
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
    stepTo(desired);
  }
  // Narrow Free uses the leader's pre-tick interpolation and PRNG,
  // preserving the follower's own adjacent-note safety state.
  void syncFree(const DriftClock& source) {
    random=source.random;
    phase=source.phase;
    from=source.from;
    to=source.to;
  }
  void scaleFree(int percent,int hz) {
    auto scale=[percent](int n) {
      const int v=n*percent;
      return (v+(v<0 ? -50:50))/100;
    };
    shift=scale(shift);
    nextShift=scale(nextShift);
    currentMs=int(1000.*shift/hz+(shift<0 ? -.5:.5));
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

// A follower asks for the offset of the same *musical tick*, even if
// opposite directions put that tick on different sides of the audio head.
// One bar in each direction requires 192 ticks of history plus headroom.
// The last three slots may already be overwritten by this render tick.
struct DriftTimeline {
  double history[256];

  void remember(const DriftClock& d) { history[d.serial%256]=d.offset; }

  double at(const DriftClock& start,int64_t tick,const DriftSettings& settings,double rate) const {
    const int64_t gap=tick-start.lead;
    if (!gap) return start.offset;
    if (gap<0) {
      const uint64_t back=uint64_t(-gap);
      if (back>start.serial) return 0.;
      if (back<=252) return history[(start.serial-back)%256];
      // Only Continue can sustain a difference this large. Extend the
      // oldest known slope instead of allocating an unbounded history.
      const double oldest=history[(start.serial-252)%256];
      return oldest+(back-252)*(oldest-history[(start.serial-251)%256]);
    }
    DriftClock future=start;
    // Continue is a linear ramp. Evaluate it in constant time, including
    // when the two cursors have been drifting apart for hours.
    if (!start.blocked && settings.limit==DriftSettings::Continue &&
        start.direction==settings.direction && start.limit==settings.limit) {
      const double step=settings.ticks(rate)/settings.period(rate);
      return start.offset+gap*(settings.direction==DriftSettings::Ahead ? -step:step);
    }
    for (int i=0;i<gap && i<252;++i) future.advance(settings,rate);
    return future.offset;
  }
};
