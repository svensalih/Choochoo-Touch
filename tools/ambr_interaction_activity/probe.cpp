// AMBR 0.3.0 Preview 23. Isolated control experiment, no renderer.
// Compare candidate decisions using the real Velocity envelope as an oracle.
// Nothing here suppresses events in the shipping sequencer.
#include "interaction.h"
#include "phrase_evolve.h"
#include "pitch_table_utils.h"
#include "touch_note.h"
#include <array>
#include <cassert>
#include <cmath>
#include <cstdio>
#include <cstring>

namespace {
Project p{};
int16_t silence[128*1024]{};

// Give every synthetic target unity gain. The callback then exposes
// 1 - amount*memory. Do not recover memory from rounded UI percentages.
struct Oracle {
  InteractionEngine engine;
  int src,dst;
  Oracle(int amount,int recovery,int source=0,int target=1):src(source),dst(target) {
    p.grooveSettings={};
    auto& g=p.grooveSettings;
    assert(g.canInteract(dst,src+1,p.tracksCount));
    g.interaction[dst]={uint8_t(src+1),uint8_t(amount),uint8_t(recovery)};
  }
  double tick(int volume,int offset=0,int frames=1500,int targetFrame=750,
              float sourceGain=1.f,bool reverseVisit=false) {
    engine.begin(p,frames);
    auto a=[&]{if (volume) engine.collect(src,targetFrame-offset,volume,sourceGain);};
    auto b=[&]{if (targetFrame>=0) engine.collect(dst,targetFrame,100,1);};
    if (reverseVisit) { b(); a(); } else { a(); b(); }
    float gain=1;
    engine.finish(p.grooveSettings,[&](int t,float g){ assert(t==dst); gain=g; });
    return 1.-gain;
  }
  void wait(int ticks) { while (ticks-->0) tick(0,0,1500,-1); }
};

// A separate membership list includes explicit Slice rows. Never add them
// to the actual Evolve selection, which would change existing projects.
struct Ranked {
  EvolveGroup order{};
  explicit Ranked(Phrase& ph) {
    const int limit=ph.cycle && ph.cycle<ph.steps() ? ph.cycle:ph.steps();
    for (int i=0;i<limit;++i) {
      auto& row=ph.rows[i];
      if (!evolveStartEligible(p,row)) continue;
      order.position[i]=uint8_t(++order.count);
      order.volume[i]=uint8_t(row.volume);
    }
    order.rank(EvolveSettings{},0);
  }
  bool rest(int row,double reduction,bool inherited=false,bool protect=false) const {
    if (inherited || protect || !order.position[row]) return false;
    const int count=order.count;
    // Round to 0.01 percentage points before rounding the hit count.
    // Avoid losing a hit at e.g. exactly 29% of 50 in binary floating point.
    const int units=int(reduction*10000.+.5);
    const int rests=std::min(count-1,(count*units+5000)/10000);
    return order.restOrder[row]<=rests;
  }
};

Phrase& candidates(int count,int accent=0) {
  auto& ph=p.phrases[0];
  phraseClear(&ph);
  ph.length=uint8_t(count);
  for (int i=0;i<count;++i) {
    auto& row=ph.rows[i];
    row.note=24; row.instrument=0;
    row.volume=accent ? ((i+accent)%2 ? 120:52):100;
    ph.evolve.select(i,true);
  }
  return ph;
}

// Twelve control events at 6-tick intervals. Only the first eight targets
// form the measured group. Events 9-12 show recovery on the next pass.
struct Result {
  char threshold[13]{},carry[13]{},ranked[13]{};
  double pressure[12]{};
};
Result compare(int sourceCount,int amount,int recovery,int offset,int volume,int accent) {
  auto& ph=candidates(8,accent);
  Ranked ranked(ph);
  Oracle oracle(amount,recovery);
  Result result;
  double credit=0.;
  for (int i=0;i<12;++i) {
    if (i) oracle.wait(5);
    const double d=oracle.tick(i<sourceCount ? volume:0,offset);
    result.pressure[i]=d;
    result.threshold[i]=d>=.5 ? '-':'X';
    credit=d>0 ? credit+d:0;
    result.carry[i]=credit>=1 ? '-':'X';
    if (credit>=1) credit-=1.;
    result.ranked[i]=ranked.rest(i%8,d) ? '-':'X';
  }
  return result;
}

void reference() {
  for (int n:{0,1,4,8}) {
    auto r=compare(n,80,3,0,100,false);
    printf("%d source events | gate %s | carry %s | rank %s | pressure %%",n,r.threshold,r.carry,r.ranked);
    for (double d:r.pressure) printf(" %.1f",d*100);
    puts("");
    if (n==4) {
      assert(std::abs(r.pressure[3]-.617721)<.00001);
      assert(std::abs(r.pressure[7]-.30886)<.00001);
      assert(r.pressure[11]==0);
    }
  }
  auto dense=compare(8,100,4,0,127,false);
  printf("Maximum | gate %s | carry %s | rank %s\n",dense.threshold,dense.carry,dense.ranked);
  for (int i=0;i<8;i++) assert(dense.threshold[i]=='-');
  assert(dense.ranked[0]=='X');
  auto early=compare(4,80,3,-1,100,false),tie=compare(4,80,3,0,100,false);
  printf("Target #2 one frame early vs simultaneous: %.4f%% %c -> %.4f%% %c\n",
    early.pressure[1]*100,early.ranked[1],tie.pressure[1]*100,tie.ranked[1]);
  assert(early.ranked[1]=='X' && tie.ranked[1]=='-');
}

void order() {
  int cases=0;
  Ranked rank(candidates(8));
  for (int a=0;a<8;++a) for (int b=0;b<8;++b) if (a!=b)
    for (int frames:{460,919,1500,2000}) for (int dt:{-1,0,1})
      for (int recovery=0;recovery<5;recovery++) for (bool reverse:{false,true}) {
        Oracle o(80,recovery,a,b);
        const auto d=o.tick(100,dt,frames,frames/2,.5f,reverse);
        const double expected=dt<0 ? 0.:20./127*(1.-double(dt)/frames/(6<<recovery));
        assert(std::abs(d-expected)<1e-6);
        assert(rank.rest(7,d)==(dt>=0));
        o.wait((6<<recovery)-1);
        assert(o.tick(0,0,frames,frames/2+(dt<0))==0);
        ++cases;
      }
  printf("Frame order, recovery, both collection orders: %d cases\n",cases);
}

void ranking() {
  int cases=0;
  for (int n=1;n<=128;++n) for (int accent:{0,1,2}) {
    auto& ph=candidates(n,accent);
    Ranked r(ph);
    assert(r.order.count==n);
    EvolveGroup legacy{};
    legacy.prepare(p,0);
    legacy.rank(ph.evolve,0);
    for (int i=0;i<n;++i) assert(legacy.restOrder[i]==r.order.restOrder[i]);
    for (int percent=0;percent<=100;++percent) {
      int total=0;
      for (int i=0;i<n;++i) {
        const double d=percent/100.;
        total+=r.rest(i,d);
        assert(!r.rest(i,d,true));
        assert(!r.rest(i,d,false,true));
        if (r.rest(i,d)) assert(r.rest(i,std::min(1.,d+.01)));
        ++cases;
      }
      assert(total==evolveRestCount(n,percent));
      assert(total<n);
    }
  }
  printf("Membership, monotonicity at fixed pressure, inheritance guards: %d checks\n",cases);
}

void overlap() {
  // Both independent rankings can keep one hit while their intersection
  // is empty. Follow Velocity reverses the order in this real Evolve pair.
  auto& ph=candidates(2);
  auto& e=ph.evolve;
  e.velocity=75; e.activity=50; e.followVelocity=true;
  EvolveGroup group{};
  group.prepare(p,0);
  Ranked rank(ph);
  assert(group.rests(e,0,96) && !group.rests(e,1,96));
  assert(!rank.rest(0,.6) && rank.rest(1,.6));
  int naive=0,guarded=0;
  for (int i=0;i<2;++i) {
    if (group.rests(e,i,96)) continue;
    naive+=!rank.rest(i,.6);
    guarded+=!rank.rest(i,.6,false,guarded==0);
  }
  assert(!naive && guarded==1);
  printf("Follow Velocity overlap: unguarded %d/2, protected %d/2\n",naive,guarded);
  // Model all nonempty survivor masks after an upstream rest decision.
  // Never resurrect an upstream rest. Protecting the first surviving
  // candidate is conservative. Measure the cost, including two survivors.
  int total=0,lost=0,extra=0;
  for (int n=2;n<=8;++n) for (int accent:{0,1,2}) {
    Ranked ranks(candidates(n,accent));
    for (int mask=1;mask<(1<<n);++mask) for (int depth=0;depth<=100;depth+=10) {
      int raw=0,protectedCount=0;
      for (int i=0;i<n;++i) {
        if (!(mask&(1<<i))) continue;
        raw+=!ranks.rest(i,depth/100.);
        protectedCount+=!ranks.rest(i,depth/100.,false,protectedCount==0);
      }
      assert(protectedCount>=1 && protectedCount>=raw && protectedCount<=raw+1);
      ++total;
      lost+=raw==0;
      extra+=raw>0 && protectedCount>raw;
    }
  }
  printf("Synthetic survivor masks: %d cases, %d silent without guard, 0 with guard, %d other cases kept one extra\n",
         total,lost,extra);
  // An absent source contributes nothing. Bypass reads
  // the live envelope and Cancel returns to the uninterrupted saved one.
  Oracle o(80,3);
  assert(o.tick(0)==0);
  double once=o.tick(100);
  o.engine.edit(1,{1,80,3},true,false);
  assert(o.tick(100)==0);
  o.engine.edit(-1,{},false,false);
  assert(o.tick(0)>once);
  o.engine.reset();
  assert(o.tick(0)==0);
}

void chops() {
  auto& s=p.instruments[0].chip.sample;
  assert(sampleSliceInitEven(&s,sliceModeEqual,128)==128);
  for (int table:{48,108}) {
    p.pitchTable.length=table;
    auto& ph=candidates(128);
    for (int i=0;i<128;++i) {
      assert(touch::writeChop(ph.rows[i],i,0,table));
      assert(touch::chosenChop(ph.rows[i],128)==i);
    }
    Ranked all(ph);
    assert(all.order.count==128);
    ph.cycle=5; ph.continueCycle=true;
    Ranked part(ph);
    assert(part.order.count==5);
    ph.length=16;
    auto phase=ph.nextPhase({});
    assert(ph.sourceStep(0,phase)==1);
    ph.rows[2].dynamics.rest=1;
    assert(Ranked(ph).order.count==4);
  }
  // With zero gain, noteOn still resets playback and takes a new Age
  // region. A true rest makes no call to configure/stage/noteOn.
  SampleVoice voice{};
  voice.init(48000);
  auto launch=[&](int region,float gain) {
    voice.configure(&s,0,1,100,0,255,0,10000,0,-1,-1,-1,-1,-1,128,region,0,32);
    voice.stageAge(.375f,123,region);
    voice.stageEvolve(gain);
    voice.noteOn();
  };
  launch(0,1.f);
  assert(voice.playbackFrame()==0 && voice.ageRegion(&s)==0);
  launch(127,0.f);
  assert(voice.playbackFrame()==127*1024 && voice.ageRegion(&s)==127 && voice.evolveAtAttack()==0.f);
  printf("128 chops x two pitch tables, Cycle and static rest passed. Zero gain still retriggered region 128.\n");
}
}

int main(int argc,char** argv) {
  p.tracksCount=8;
  tableClear(&p.tables[0]);
  calculateLinearPitchTable12TET(&p);
  auto& inst=p.instruments[0];
  inst.type=InstrumentType::Sample;
  auto& s=inst.chip.sample;
  s={}; s.data=silence; s.frameCount=128*1024; s.channels=1; s.sampleRate=48000;
  s.speedPercent=100; s.end=255;
  if (argc==2 && !strcmp(argv[1],"--matrix")) {
    for (int n:{0,1,4,8}) for (int amount:{0,20,60,80,100}) for (int r=0;r<5;++r)
      for (int off:{-1,0,1}) for (int v:{64,100,127}) for (int accent:{0,1,2}) {
        const auto x=compare(n,amount,r,off,v,accent);
        printf("%d %d %d %d %d %d %s %s %s\n",n,amount,r,off,v,int(accent),x.ranked,x.threshold,x.carry);
      }
    return 0;
  }
  reference();order();overlap();chops();ranking();
}
