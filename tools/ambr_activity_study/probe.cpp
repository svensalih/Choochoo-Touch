// Standalone study: use 31g eligibility, time, seed, rank, freeze and memory.
#include "model.h"
#include "pitch_table_utils.h"
#include "phrase_memory.h"
#include <cassert>
#include <cmath>
#include <cstdio>
#include <cstring>

namespace {
using namespace study;
Project p{};
auto& ph=p.phrases[20];
auto& e=ph.evolve;
int16_t data[1024]{};
constexpr unsigned rise=384, period=768;
constexpr int levels[]={100,55,78,62,93,85,41,74};
constexpr Mode modes[]={Weakest,Follow,Random,Rotate,Wander,Wave};
void reset(int length=16,int stride=2,bool varied=false) {
  phraseClear(&ph);
  ph.length=length;
  e={};
  e.seed=1123;
  e.velocityMode=EvolveSettings::Rotate;
  e.velocity=75;
  e.duration=2; e.recovery=3;
  e.activity=50;
  assert(evolveRise(e)==rise && evolveFall(e)==rise);
  for (int i=0;i<length;i+=stride) {
    auto& r=ph.rows[i]; r.instrument=0; r.volume=varied?levels[(i/stride)%8]:100;
    r.note=36; e.select(i,true);
  }
}
EvolveGroup group() {
  EvolveGroup g;
  g.prepare(p,20);
  return g;
}
int bits(StepMask a) {
  return __builtin_popcountll(a.bits[0])+__builtin_popcountll(a.bits[1]);
}
StepMask locks(int pattern) {
  StepMask result;
  for (int i=0;i<8;i++) if (pattern>>i&1) result|=StepMask::single(2*i);
  return result;
}
void legacy() {
  int checks=0,prints=0;
  for (bool varied:{false,true}) for (bool follow:{false,true}) for (int vel:{0,25,75,100})
    for (int mode=0;mode<4;mode++) {
      reset(16,2,varied);
      e.velocity=vel; e.velocityMode=mode; e.activity=75; e.activityMode=follow&&vel;
      auto g=group();
      auto reference=group();
      Ranking rank;
      Options opt{{},follow ? Follow:Weakest,false};
      for (unsigned cycle=0;cycle<4;cycle++) {
        const auto start=period*cycle;
        rank.prepare(g,e,opt,start);
        for (auto tick=start;tick<start+period;tick++) {
          const auto rest=rank.resting(e,false,tick);
          for(int row=0;row<16;row++) {
            assert(reference.rests(e,row,tick)==rank.rests(row,rest)); ++checks;
          }
        }
        auto frozen=e;
        frozen.frozen=true; frozen.frozenTick=start+rise/2;
        Phrase printed{};
        assert(renderFrozenPhrase(p,20,frozen,printed));
        for (int i=0;i<16;i++)
          assert(printed.rows[i].dynamics.rest==rank.rests(i,rank.resting(frozen,false,0)));
        ++prints;
      }
    }
  printf("31g parity: %d row decisions, %d real renderFrozenPhrase comparisons\n",checks,prints);
}
void sweep() {
  reset();
  auto g=group();
  int trials=0,protectedCases=0;
  for (auto mode:modes) for(int mask=0;mask<=255;mask++) {
    Options opt{locks(mask),mode,false};
    Ranking rank; rank.prepare(g,e,opt,0);
    for (int amount=0;amount<=100;amount++) {
      e.activity=amount;
      int expected=std::min({(amount*8+50)/100,7,8-bits(opt.protect)});
      for (bool build:{false,true}) {
        auto sparse=rank.snapshot(e,build,build?0:rise);
        assert(bits(sparse)==expected);
        assert(!rank.snapshot(e,build,build?rise:0));
        for (int i=0;i<16;i++) if (sparse.has(i)) assert(!(i%2) && !opt.protect.has(i));
        auto mid=rank.snapshot(e,build,rise/2);
        assert(mid==rank.snapshot(e,build,period-rise/2));
        for (int i=0;i<16;i++) assert(!mid.has(i) || sparse.has(i));
        if(amount==75 && mask==17) {
          assert(bits(sparse)==6 && !sparse.has(0) && !sparse.has(8));
          ++protectedCases;
        }
        auto bypass=e; bypass.bypass=1;
        assert(!rank.snapshot(bypass,build,rise/2));
        ++trials;
      }
    }
  }
  printf("8 hits: %d cases (6 modes x 2 directions x 256 masks x 101 amounts), %d protected 75%% endpoints\n",trials,protectedCases);
}
void lengths() {
  int trials=0;
  for(int n=1;n<=128;n++) for(int c=0;c<=n;c++) for(bool carry:{false,true}) {
    reset(n,1); ph.cycle=c; ph.continueCycle=carry;
    for(int i=1;i<n;i+=5) e.select(i,false);
    auto g=group();
    auto phase=ph.nextPhase({});
    int limit=c?c:n;
    int count=0;
    for(int i=0;i<n;++i) {
      assert(ph.sourceStep(i,phase)==(i+(carry?n:0))%limit);
      assert(bool(g.position[i])==(i<limit && i%5!=1));
      count+=g.position[i]!=0;
    }
    assert(g.count==count);
    e.activity=100;
    for(auto mode:modes) {
      Options opt{{},mode,false};
      for(int i:{0,31,32,63,64,95,96,127}) opt.protect|=StepMask::single(i);
      Ranking rank; rank.prepare(g,e,opt,0);
      auto snap=rank.snapshot(e,false,rise);
      assert(count>bits(snap));
      assert(bits(snap)==std::min(rank.freeCount,count-1));
      for(int i=0;i<n;i++) if(snap.has(i)) assert(g.position[i] && !opt.protect.has(i));
      ++trials;
    }
  }
  reset(); e={}; assert(!group().count);
  reset(); ph.rows[0].volume=0;ph.rows[2].instrument=EMPTY_VALUE_8;ph.rows[4].dynamics.rest=1;
  auto& s=p.instruments[0].chip.sample;
  s.slice=sampleEncodeSlice(sliceModeEqual,128);
  ph.rows[6].fx[0]={fxSLI,128};
  auto g=group();
  assert(g.count==4 && !g.position[6] && g.velocityPosition[6]);
  s.slice=0;
  printf("Lengths, Cycle and Continue: %d combinations. Empty, Rest, missing input and SLI 128 checked.\n",trials);
}
void stability() {
  reset(128,1,true);
  auto g=group();
  unsigned trials=0;
  for (auto mode:modes) for (bool build:{false,true}) for (unsigned t:{0u,37u,383u,384u,385u,767u,768u,8581u,4000000000u}) {
    auto frozen=e;
    frozen.frozen=1; frozen.frozenTick=t;
    Options opt{StepMask::single(127),mode,build};
    Ranking a,b,c; a.prepare(g,e,opt,t); b.prepare(g,frozen,opt,0);
    auto fresh=group();
    c.prepare(fresh,e,opt,t);
    assert(a.priority==b.priority && a.priority==c.priority);
    assert(a.snapshot(e,build,t)==b.snapshot(frozen,build,0));
    auto held=e; held.recovery=0;
    a.prepare(g,held,opt,rise); b.prepare(g,held,opt,t+rise);
    assert(a.snapshot(held,build,rise)==b.snapshot(held,build,t+rise));
    ++trials;
  }
  printf("Freeze, cold rebuild and Recovery Off: %u checks, up to 4,000,000,000 ticks\n",trials);
}
void memory() {
  static PhraseMemory mem;
  reset();
  e.velocity=0; e.memory=60; e.healing=2;
  mem.begin();
  for (int t=0;t<2;t++) for (int turn=0;turn<4;turn++)
    mem.trigger(t,20,ph,0,0,turn*16);
  // One track skips a due attack, the other still plays.
  mem.trigger(1,20,ph,0,0,4*16);
  float healed=mem.trigger(0,20,ph,0,0,5*16);
  float other=mem.trigger(1,20,ph,0,0,5*16);
  assert(std::abs(healed-.55f)<1e-5 && std::abs(other-.40f)<1e-5);
  printf("PhraseMemory: one skipped return %.2f, continuous %.2f (independent tracks)\n",healed,other);
}
void compare() {
  reset();
  auto g=group();
  for(auto mode:modes) {
    Options opt{{},mode,false};
    Ranking r;
    int changes=0,identical=0;
    StepMask prev;
    for(unsigned i=0;i<=256;i++) {
      r.prepare(g,e,opt,i*period);
      auto rest=r.snapshot(e,false,i*period+rise);
      if(i) {
        identical+=rest==prev;
        for(int j=0;j<16;j+=2) changes+=!rest.has(j) && prev.has(j);
      }
      prev=rest;
    }
    printf("%-16s 50%%, 256 transitions: %.3f replacements per 4, %3d unchanged\n",
      names[mode],changes/256.,identical);
  }
}
// Build reaches its sparse point on the wrap. Compare changing order on
// the wrap vs during the fully open part. The latter is a counterfactual
// because it gives up the exact reverse order on Recovery.
void seam() {
  reset();
  auto g=group();
  printf("Build 50%%, changed rows out of 4 at 256 wraps (mean). Protected rows 01+09.\n");
  for(auto mode:modes) {
    double changed[3]{};
    for(int proposal=0;proposal<3;proposal++) {
      Options opt{proposal==1 ? locks(17):StepMask{},mode,true};
      for(unsigned lap=1;lap<=256;lap++) {
        const auto boundary=period*lap;
        Ranking a,b;
        a.prepare(g,e,opt,proposal==2?boundary:boundary-1);
        b.prepare(g,e,opt,boundary);
        auto before=a.snapshot(e,true,boundary-1),after=b.snapshot(e,true,boundary);
        assert(bits(before)==4 && bits(after)==4);
        for(int i=0;i<16;i++) changed[proposal]+=before.has(i) && !after.has(i);
        if(proposal==2) {
          a.prepare(g,e,opt,boundary-rise);
          assert(!a.snapshot(e,true,boundary-rise));
          assert(!b.snapshot(e,true,boundary-rise+1));
          assert(before==after);
        }
      }
    }
    printf("%-16s normal %.3f, protected %.3f, change at full %.3f\n",names[mode],
      changed[0]/256,changed[1]/256,changed[2]/256);
  }
  printf("Thin 75%%, protected 01+09: active at bar boundaries vs predicted attacks in each bar\n");
  e.activity=75;
  for (auto mode:modes) {
    Ranking r; r.prepare(g,e,{locks(17),mode,false},0);
    printf("%-16s",names[mode]);
    for (unsigned bar=0;bar<8;bar++) {
      int played=0;
      for(int row=0;row<16;row+=2)
        played+=!r.rests(row,r.resting(e,false,bar*96+6*row));
      printf(" %d/%d",8-r.resting(e,false,bar*96),played);
    }
    printf("\n");
  }
}
// Keep the isolated proposal as an independent oracle for Preview 32.
void integrated() {
  reset();
  auto ref=group();
  auto live=group();
  int checks=0;
  for (auto mode:modes) for (int mask=0;mask<=255;mask++) {
    Options opt{locks(mask),mode,false};
    Ranking rank;
    auto draft=e;
    draft.activityMode=uint8_t(mode);
    for (int i=0;i<16;++i) draft.protect(i,opt.protect.has(i));
    for (unsigned lap=0;lap<3;++lap) {
      const auto tick=period*lap;
      rank.prepare(ref,e,opt,tick);
      for (bool build:{false,true}) for (int amount=0;amount<=100;++amount) {
        draft.activity=amount;
        draft.buildActivity=build;
        for (auto time:{tick,tick+rise/2,tick+rise,tick+period-1}) {
          const int count=rank.resting(draft,build,time);
          for (int i=0;i<16;i+=2) {
            assert(live.rests(draft,i,time)==rank.rests(i,count));
            ++checks;
          }
        }
      }
    }
  }
  printf("32 vs study: %d decisions across 3 cycles, both directions, 256 masks and 101 amounts\n",checks);
}
void catalog() {
  printf("[");
  for(int varied=0;varied<2;varied++) {
    reset(16,2,varied);
    auto g=group();
    printf("%s[",varied?",":"");
    for(auto mode:modes) {
      printf("%s[",mode?",":"");
      for(int i=0;i<8;i++) {
        Ranking r;
        r.prepare(g,e,{{},mode,false},i*period);
        printf("%s\"",i?",":"");
        for(int j=1;j<=8;j++) for(int k=0;k<8;k++) if (r.priority[2*k]==j) printf("%d",k);
        printf("\"");
      }
      printf("]");
    }
    printf("]");
  }
  printf("]\n");
}
}
int main(int argc,char** argv) {
  calculateLinearPitchTable12TET(&p);
  tableClear(&p.tables[0]);
  auto& inst=p.instruments[0]; inst.type=InstrumentType::Sample;
  auto& s=inst.chip.sample;
  s={}; s.data=data; s.frameCount=1024; s.channels=1; s.sampleRate=48000;
  s.speedPercent=100; s.end=255;
  if(argc==2 && !strcmp(argv[1],"--catalog")) {catalog();return 0;}
  if(argc==2 && !strcmp(argv[1],"--integrated")) {integrated();return 0;}
  legacy(); sweep(); lengths(); stability(); memory(); compare(); seam();
  printf("sizeof(Ranking)=%zu; mask=%zu; phrases=%d; tracks=%d\n",sizeof(Ranking),sizeof(StepMask),PROJECT_MAX_PHRASES,PROJECT_MAX_TRACKS);
}
