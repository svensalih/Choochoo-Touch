// Standalone feasibility study. Only scalar control values, no playback or file IO.
// From the repository root:
// c++ -std=c++17 -O2 -Ichipnomad_lib tools/ambr_phrase_aging/probe.cpp -o /tmp/ambr-phrase-probe
#include "project.h"
#include <algorithm>
#include <cassert>
#include <cmath>
#include <cstdio>

namespace {
constexpr unsigned bar = 96;
struct Clock {
  unsigned tick = 0;
  // Simulate one committed active tick. Zero recovery holds the maximum.
  void advance(unsigned up, unsigned back) {
    if (back) tick = (tick+1) % (up+back);
    else if (tick<up) ++tick;
  }
  double read(unsigned up, unsigned back) const {
    return tick<=up ? double(tick)/up : double(up+back-tick)/back;
  }
};
static Clock clockAt[PROJECT_MAX_TRACKS][PROJECT_MAX_PHRASES];

// Explicit signed targets let us test interpolation independently of target selection.
// An actual implementation should cache the multiplier on the voice, not write a row.
int level(int base, int targetPercent, double progress, StepMask selected, int source) {
  if (!selected.has(source) || base<=0 || base>PHRASE_VOLUME_MAX) return base;
  return std::clamp(int(std::lround(base*(1.+targetPercent*progress/100.))),1,PHRASE_VOLUME_MAX);
}
}

int main() {
  const StepMask last=StepMask::single(127);
  unsigned combinations=0;
  for (int u=0;u<=8;++u) for (int r=-1;r<=8;++r) {
    const unsigned up=bar<<u, back=r<0 ? 0 : bar<<r;
    Clock c{};
    for (unsigned t=0;t<=2*(up+back);++t) {
      auto x=c.read(up,back);
      assert(x>=0. && x<=1.);
      if (!t || (back && !(t%(up+back)))) assert(x==0.);
      if (t==up || (!back && t>=up)) assert(x==1.);
      assert(level(100,-30,x,last,126)==100);
      assert(level(0,30,x,last,127)==0);
      assert(level(EMPTY_VALUE_16,-30,x,last,127)==EMPTY_VALUE_16);
      const unsigned saved=c.tick;
      const int value=level(100,-30,x,last,127);
      assert(value>=70 && value<=100 && saved==c.tick);
      if (t==up/2 || (back && t==up+back/2)) assert(value==85);
      c.advance(up,back);
    }
    ++combinations;
  }
  // 20 is active for three bars on one track, but only one on the other.
  for (int id:{20,20,21,20}) for (unsigned t=0;t<bar;++t)
    clockAt[1][id].advance(4*bar,4*bar);
  for(unsigned t=0;t<bar;++t) clockAt[2][20].advance(4*bar,4*bar);
  assert(clockAt[1][20].read(4*bar,4*bar)==.75);
  assert(clockAt[1][21].read(4*bar,4*bar)==.25);
  assert(clockAt[2][20].read(4*bar,4*bar)==.25);
  unsigned cases=0;
  for (int length=1;length<=PHRASE_STEPS;++length) {
    Phrase phrase{};
    phrase.length=length;
    phrase.continueCycle=true;
    for (int cycle=0;cycle<=length;++cycle) {
      phrase.cycle=cycle;
      CyclePhase phase{};
      for (int pass=0;pass<3;++pass) {
        for (int pos=0;pos<length;++pos) {
          const int expected=cycle ? (pass*length+pos)%cycle : pos;
          const int source=phrase.sourceStep(pos,phase);
          assert(source==expected);
          auto mask=StepMask::single(expected);
          assert(level(100,-30,1.,mask,source)==70);
          assert(level(100,-30,1.,mask,(source+1)%PHRASE_STEPS)==100);
          ++cases;
        }
        phase=phrase.nextPhase(phase);
      }
    }
  }
  // Exhaust the adjacent-step grid at six ticks per step. Only count
  // otherwise ordered pairs. This measures raw conflicts before scheduling.
  unsigned ordered=0, collisions=0;
  for (int a=-5;a<=5;++a) for (int b=-5;b<=5;++b) if (a<6+b)
    for (int left=-1;left<=1;++left) for (int right=-1;right<=1;++right) {
      ++ordered;
      if (std::clamp(a+left,-5,5)>=6+std::clamp(b+right,-5,5)) ++collisions;
    }
  std::printf("Additional +/-1 tick: %u raw conflicts among %u ordered inputs\n",
              collisions,ordered);
  assert(level(100,30,1.,last,127)==127);
  assert(level(100,-30,1.,last,127)==70);
  assert(level(100,-30,0.,last,127)==100);
  std::printf("clock bytes=%zu, mask bytes/phrase=%zu, durations=%u, mapped positions=%u\n",
    sizeof(clockAt),sizeof(StepMask),combinations,cases);
  std::puts("T2/20=75%, T2/21=25%, T3/20=25%. All scalar checks passed.");
}
