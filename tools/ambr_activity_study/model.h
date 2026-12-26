#pragma once
// Isolated Preview 32 proposal. Nothing in the application includes this file.
#include "phrase_evolve.h"
#include <algorithm>
#include <array>
#include <cstdint>

namespace study {
enum Mode { Weakest, Follow, Random, Rotate, Wander, Wave, Modes };
constexpr const char* names[]={"Weakest","Follow Velocity","Random","Rotate","Wander","Wave"};
struct Options {
  StepMask protect;
  Mode mode=Weakest;
  bool build=false;
};

// Higher priority to rest first. Group::position is one-based. The score for
// each note is independent of which other notes happen to be protected.
inline uint32_t score(Mode mode,int row,int index,int n,unsigned cycle,unsigned seed) {
  const uint32_t key=0x9e3779b9u*unsigned(row+1)+seed;
  if (mode==Random) return evolveHash(key+0x85ebca6bu*cycle);
  if (mode==Wander)
    return uint32_t(wanderDepth(key,float(cycle)/12)*16777215.f+.5f);
  const int relative=(index+n-int(cycle%n))%n;
  if (mode==Rotate) return evolveBeatPriority(relative);
  // A contiguous hole in hit order. Prefer the leading edge for ties.
  const unsigned distance=std::min(relative,n-relative);
  return 2u*n-2*distance+unsigned(relative<=n/2);
}

struct Ranking {
  std::array<uint8_t,PHRASE_STEPS> priority{};
  int count=0,freeCount=0;
  // Call once after group preparation or at a new Evolve period. Keep separate
  // from group.restOrder so Interaction retains its current meaning.
  void prepare(EvolveGroup& group,const EvolveSettings& e,const Options& opt,unsigned tick) {
    count=group.count;
    freeCount=0;
    priority.fill(0);
    if (!count) return;
    const auto cycle=evolveCycle(e,tick);
    if (opt.mode==Weakest || opt.mode==Follow) {
      auto legacy=e;
      legacy.followVelocity=opt.mode==Follow && e.velocity;
      group.rank(legacy,tick);
    }
    struct Key { uint32_t value; int row; };
    Key keys[PHRASE_STEPS];
    for (int i=0;i<PHRASE_STEPS;++i) {
      if (!group.position[i] || opt.protect.has(i)) continue;
      const uint32_t value=opt.mode<=Follow ? count-group.restOrder[i]+1 :
        score(opt.mode,i,group.position[i]-1,count,cycle,e.seed);
      keys[freeCount++]={value,i};
    }
    std::sort(keys,keys+freeCount,[](auto x,auto y) {
      return x.value==y.value ? x.row<y.row:x.value>y.value;
    });
    for (int i=0;i<freeCount;++i) priority[keys[i].row]=uint8_t(i+1);
  }
  int resting(const EvolveSettings& e,bool build,unsigned tick) const {
    if (e.bypass || !e.activity) return 0;
    const int limit=std::min(freeCount,evolveRestCount(count,e.activity));
    bool returning;
    const float p=evolveProgress(e,tick,returning);
    return int(limit*(build?1.f-p:p)+.5f);
  }
  bool rests(int i,int howMany) const {
    return unsigned(i)<PHRASE_STEPS && priority[i] && priority[i]<=howMany;
  }
  StepMask snapshot(const EvolveSettings& e,bool build,unsigned tick) const {
    StepMask out{};
    int n=resting(e,build,tick);
    for (int i=0;i<PHRASE_STEPS;++i) if (rests(i,n)) out|=StepMask::single(i);
    return out;
  }
};
}
