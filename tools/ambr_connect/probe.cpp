// Standalone Preview 42 study. Never linked into the app.
#include "phrase_evolve.h"
#include <cassert>
#include <cstdio>
#include <memory>

namespace {
using namespace evolveFill;
enum Reason { Near, Neighbour, Passing, Toward };
struct Stats {
  int n=0, changed=0, shorter=0;
};

// Only reorder existing Near choices. Inspect runs once, without looking
// beyond an excluded row, Cycle, or the end of the phrase.
void connect(Project& p, const Plan& plan, ScalePlan& sc, Reason* why) {
  const auto& ph=p.phrases[0];
  const auto& e=ph.evolve;
  const auto& f=e.fill;
  const auto key=e.fillKey(p.grooveSettings.pitchKey);
  if (!e.filling() || e.bypass || !f.scaleRange || f.scaleWide || f.existing ||
      f.mutation || f.scaleRelative || e.pitchCents || p.pitchTable.octaveSize!=12 ||
      !key.valid() || key.scale==EvolveKey::Free) return;
  const int n=ph.cycle ? std::min<int>(ph.cycle,ph.steps()):ph.steps();
  const auto degree=[&](int note){ return key.degrees() & (1u<<((note%12+12)%12)); };
  const auto ctx=sc.context;
  int from=-1,slot=-1,count=0;
  for (int i=0;i<n;++i) {
    const auto& row=ph.rows[i];
    if (!f.range.has(i)) { from=-1; continue; }
    if (blank(row)) {
      if (from>=0 && sc.slots[i].rank && sc.slots[i].rank<=f.extra) {
        ++count;
        slot=i;
      }
      continue;
    }
    const int left=from, gap=slot, hits=count;
    from=usable(p,row) ? i:-1;
    count=0;
    if (from<0 || left<0 || hits!=1 || plan.from[gap]!=left+1 ||
        row.instrument!=ph.rows[left].instrument) continue;
    const auto& inst=p.instruments[row.instrument];
    const auto& s=inst.chip.sample;
    const int index=row.note+(inst.transposeEnabled ? ctx.transpose:0);
    if (s.rootMidi<12 || s.rootMidi>119 || sampleActsAsSliced(&s) ||
        index<0 || index>=p.pitchTable.length) continue;
    auto base=[&](int j) {
      return (int(s.rootMidi)-key.root)*100+
        sampleBaseCents(p,ph.rows[j],ctx.transpose,ctx.root,ctx.mask);
    };
    const int cents=base(left);
    const int a=std::lround(cents/100.), b=std::lround(base(i)/100.);
    if (!degree(a) || !degree(b)) continue;
    if (a==b) { why[gap]=Neighbour; continue; }
    const int sign=b>a ? 1:-1;
    int first=a+sign;
    while (first!=b && !degree(first)) first+=sign;
    if (first==b) continue;
    int next=first+sign;
    while (next!=b && !degree(next)) next+=sign;
    auto& choices=sc.slots[gap];
    for (int k=0;k<choices.count;++k) if (cents+choices.cents[k]==100*first) {
      std::swap(choices.cents[0],choices.cents[k]);
      why[gap]=next==b ? Passing:Toward;
      break;
    }
  }
}

struct Trial {
  Plan plan;
  ScalePlan near, guided;
  Reason why[PHRASE_STEPS]{};
  Trial(Project& p,int shift=0,int track=0) {
    const auto& ph=p.phrases[0];
    const auto& e=ph.evolve;
    plan.prepareFor(p,ph,e);
    near.build(p,0,e,plan,ScaleContext::at(p,track,shift,p.scaleRoot,p.scalePreset),
               p.grooveSettings.pitchKey);
    guided=near;
    connect(p,plan,guided,why);
    // Cross-check the shipped path against the independent study above.
    if (!e.bypass && !e.fill.scaleWide && !e.fill.scaleRelative && !e.fill.mutation) {
      auto live=e;
      live.fill.scaleConnect=1;
      ScalePlan actual;
      actual.build(p,0,live,plan,near.context,p.grooveSettings.pitchKey);
      for (int i=0;i<ph.steps();++i) {
        assert(actual.slots[i].rank==guided.slots[i].rank);
        assert(actual.interval(live,i,96)==guided.interval(e,i,96));
      }
    }
  }
  int output(const Phrase& ph,bool useConnect,int i=2) const {
    PhraseRow r{};
    const auto& s=useConnect ? guided:near;
    const auto& e=ph.evolve;
    assert(s.resolve(ph,e,plan,i,evolveRise(e),r));
    return r.dynamics.pitchCents;
  }
};

void pair(Project& p, int a, int b, int seed=0, int left=0, int right=4) {
  auto& ph=p.phrases[0];
  phraseClear(&ph);
  ph.length=right>=16 ? 128:16;
  auto& e=ph.evolve;
  e.seed=seed; e.activity=50; e.fill.extra=1; e.fill.scaleRange=5;
  e.duration=0; e.recovery=1;
  e.fill.range={};
  for (int i=left;i<=right;++i) e.fill.range|=StepMask::single(i);
  for (int i:{left,right}) {
    auto& r=ph.rows[i];
    r.note=48+(i==left ? a:b); r.instrument=0; r.volume=100;
    e.select(i,true);
  }
}

void survey(Project& p) {
  const int notes[]={0,2,3,5,7,8,10,12};
  Stats stats[4];
  auto& ph=p.phrases[0];
  for (int a=0;a<8;++a) for (int b=0;b<8;++b) for (int seed:{0,1}) {
    pair(p,notes[a],notes[b],seed);
    Trial trial(p);
    int baseline=trial.output(ph,false), guided=trial.output(ph,true);
    int distance=std::abs(a-b);
    auto reason=trial.why[2];
    assert(reason==(distance==0 ? Neighbour:distance==1 ? Near:distance==2 ? Passing:Toward));
    if (distance<2) assert(baseline==guided);
    else assert(guided==100*(notes[a+(b>a ? 1:-1)]-notes[a]));
    auto& s=stats[reason];
    ++s.n;
    s.changed+=baseline!=guided;
    const int goal=100*(notes[b]-notes[a]);
    assert(std::abs(goal-guided)<=std::abs(goal-baseline));
    s.shorter+=std::abs(goal-guided)<std::abs(goal-baseline);
    std::printf("pair %d %d %d %d %d %d\n",a,b,seed,baseline,guided,int(reason));
  }
  const char* labels[]={"adjacent","same","passing","toward"};
  for (int i=0;i<4;++i)
    std::printf("%s cases=%d changed=%d closer_to_next=%d\n",labels[i],stats[i].n,
                stats[i].changed,stats[i].shorter);
}

void guards(Project& p) {
  auto& ph=p.phrases[0];
  auto& e=ph.evolve;
  auto& s=p.instruments[0].chip.sample;
  for (int k=0;k<18;++k) {
    pair(p,0,3);
    switch(k) {
      case 0:e.fill.range=15;break;
      case 1:ph.cycle=4;break;
      case 2:ph.rows[3].timing=1;break;
      case 3:ph.rows[4].instrument=1;break;
      case 4:ph.rows[4].volume=EMPTY_VALUE_16;break;
      case 5:e.fill.extra=2;break;
      case 6:e.fill.mutation=1;e.fill.every=1;break;
      case 7:e.fill.scaleRelative=1;break;
      case 8:e.fill.scaleWide=1;break;
      case 9:e.pitchCents=100;break;
      case 10:e.fill.range=23;break; // next hit across a selection hole
      case 11:s.rootMidi=0;break;
      case 12:s.slice=sampleEncodeSlice(sliceModeEqual,4);break;
      case 13:e.ownKey=1;e.pitchKey={};break;
      case 14:e.bypass=1;break;
      case 15:ph.rows[4].note=49;break; // outside the key
      case 16:ph.rows[3].fx[0]={fxSPT,1};break;
      case 17:ph.rows[4].note=EMPTY_VALUE_8;break;
    }
    Trial trial(p);
    for (int i=0;i<ph.steps();++i) {
      assert(trial.why[i]==Near);
      assert(trial.guided.slots[i].rank==trial.near.slots[i].rank);
      assert(trial.guided.interval(e,i,192)==trial.near.interval(e,i,192));
    }
    s.rootMidi=45;s.slice=0;
  }
  pair(p,0,3,0,125,127);
  Trial last(p);
  assert(last.why[126]==Passing && last.output(ph,true,126)==200);
  pair(p,0,3);
  e.ownKey=1;e.pitchKey={9,EvolveKey::Custom,0b1011};
  Trial custom(p);
  assert(custom.why[2]==Passing && custom.output(ph,true)==100);
  e.fill.scaleRange=2; e.pitchKey={9,EvolveKey::Custom,0b10001001};
  ph.rows[4].note=55;
  Trial limited(p);
  assert(limited.why[2]==Near);
  std::printf("guarded situations=18 last_row=128 custom_and_range=OK\n");
}

void contexts(Project& p) {
  auto& ph=p.phrases[0];
  auto& s=p.instruments[0].chip.sample;
  int trials=0,changed=0,different=0;
  p.scaleApply=1;p.scaleMode=0;p.scaleTracksMask=2;p.scaleRoot=0;p.scalePreset=scaleMajor;
  for (int track:{0,1}) for (int shift:{-5,0,1,7}) for (int tune:{-23,0,32})
    for (int span:{2,5,7,12}) for (int rhythm:{0,1,2}) for (int seed:{0,1}) {
      pair(p,0,3,seed);
      const int before=changed;
      auto& e=ph.evolve;
      e.fill.rhythm=rhythm; e.fill.scaleRange=span;
      e.fill.ghost=1;e.fill.low=25;e.fill.high=60;
      e.velocity=50;e.velocityMode=EvolveSettings::AccentBeat;
      s.fineTune=tune;
      Trial t(p,shift,track);
      const auto ctx=t.near.context;
      const int origin=sampleBaseCents(p,ph.rows[0],shift,ctx.root,ctx.mask);
      for (int i=0;i<ph.steps();++i) {
        for (int tick=0;tick<=192;++tick) {
          PhraseRow a{},b{};
          const bool hit=t.near.resolve(ph,e,t.plan,i,tick,a);
          assert(hit==t.guided.resolve(ph,e,t.plan,i,tick,b));
          if (!hit) continue;
          assert(i>0 && i<4 && std::abs(b.dynamics.pitchCents)<=span*100);
          assert(a.note==b.note && a.instrument==b.instrument && a.volume==b.volume &&
                 a.dynamics.gain==b.dynamics.gain);
          const int offset=origin+b.dynamics.pitchCents;
          assert(offset%100==0 && (p.grooveSettings.pitchKey.degrees() &
                 (1u<<((offset/100%12+12)%12))));
          if (a.dynamics.pitchCents!=b.dynamics.pitchCents) ++changed;
          e.frozen=1;e.frozenTick=tick;
          assert(t.guided.interval(e,i,700)==b.dynamics.pitchCents);
          e.frozen=0;
        }
      }
      assert(ph.rows[0].note==48 && ph.rows[4].note==51 && blank(ph.rows[2]));
      different+=before!=changed;
      ++trials;
    }
  assert(changed>0);
  std::printf("plan_contexts=%d rows=16 ticks_per_context=193 changed_contexts=%d changed_hit_queries=%d\n",trials,different,changed);
}
}

int main() {
  auto p=std::make_unique<Project>();
  p->pitchTable.length=96; p->pitchTable.octaveSize=12;
  p->grooveSettings.pitchKey={9,EvolveKey::Minor,0};
  int16_t silent[1024]{};
  for (int i:{0,1}) {
    tableClear(&p->tables[i]);
    auto& inst=p->instruments[i];
    inst.type=InstrumentType::Sample; inst.transposeEnabled=1;
    auto& s=inst.chip.sample;
    s.data=silent; s.frameCount=1024; s.channels=1; s.sampleRate=8000;
    s.speedPercent=100; s.end=255; s.rootMidi=45;
  }
  survey(*p);
  guards(*p);
  contexts(*p);
}
