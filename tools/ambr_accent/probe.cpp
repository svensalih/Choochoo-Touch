// Standalone feasibility study. No application, audio callback or project writes.
#include "touch_batch.h"
#include <cassert>
#include <cstdio>
#include <memory>

namespace {
enum Pattern { Beat, Offbeat, Groups };
constexpr const char* names[]={"Beat","Offbeat","3+3+2"};
bool strong(Pattern mode,int source) {
  const int step=source%16;
  if (mode==Groups) return step==0 || step==6 || step==12;
  return step%4==(mode==Beat ? 0:2);
}

// Rank 0 means written. Use the same threshold as Fill's round-to-nearest.
// Only start reducing weak hits when an accented hit can be scheduled.
// Do not restart the ramp when the first weak hit enters an existing pulse.
struct Contrast {
  int first[2]={129,129};
  void include(bool accent,int rank) { first[accent]=std::min(first[accent],rank); }
  double start(int extra,bool waitForBoth=false) const {
    if (first[0]>extra) return 1.;
    int r=waitForBoth ? std::max(first[0],first[1]):first[1];
    return r>extra ? 1.:r==0 ? 0.:(r-.5)/extra;
  }
  double gain(bool accent,int amount,double p,int extra,bool waitForBoth=false) const {
    const double q=start(extra,waitForBoth);
    if (accent || !amount || p<=q) return 1.;
    return std::pow(10.,-12.*(amount/100.)*(p-q)/(1.-q)/20.);
  }
};

void grids() {
  for (int i=0;i<8;i++)
    assert(strong(Groups,i*2)==evolveFill::Euclid::pulse(8,3,0,i));
  for (int i=0;i<16;++i)
    assert((strong(Groups,i)!=evolveFill::Euclid::pulse(16,3,0,i))==(i==11 || i==12));
  for (auto mode:{Beat,Offbeat,Groups}) {
    int all=0,none=0,mixed=0,moved=0;
    for (unsigned mask=1;mask<65536;mask++) {
      Contrast c;
      int ordinal=0;
      bool shifts=false;
      for (int i=0;i<16;i++) if (mask&(1u<<i)) {
        const bool a=strong(mode,i);
        c.include(a,0);
        // Compare with counting equally spaced eighth notes by hit ordinal.
        shifts|=strong(mode,2*ordinal++)!=a;
      }
      moved+=shifts;
      if (c.first[0]) ++all;
      else if (c.first[1]) ++none;
      else ++mixed;
      for (int i=0;i<16;i++) if (mask&(1u<<i)) {
        double g=c.gain(strong(mode,i),50,1,0);
        assert(g>0 && g<=1.);
        if (c.start(0)==1.) assert(g==1.);
      }
    }
    assert(all+none+mixed==65535);
    std::printf("%s mixed=%d all=%d none=%d ordinal_diff=%d\n",names[mode],mixed,all,none,moved);
  }
  // With every possible entry rank the proposed ramp is continuous, bounded
  // and reversible. This checks factors, not audible volume after a mixer.
  int ramps=0;
  for (int m=0;m<128;m++) for (int r=0;r<=m;r++) {
    Contrast c;c.include(true,r);c.include(false,0);
    const double q=c.start(m);
    assert(c.gain(false,100,q,m)==1);
    assert(std::abs(c.gain(false,100,q+1e-10,m)-1.)<1e-6);
    double previous=1.;
    for (int t=0;t<=96;t++) {
      const auto p=t/96.;
      const auto g=c.gain(false,100,p,m);
      assert(g<=previous && g>=.25118 && c.gain(true,100,p,m)==1.);
      previous=g;
    }
    ++ramps;
  }
  std::printf("entry ramps=%d\n",ramps);
  // Compare a hard switch at the peak with a potential later movement at
  // zero contrast. With Recovery off the current clock has no new cycle.
  Contrast paired;
  paired.include(true,0);paired.include(false,0);
  int transitions=0;
  for (int up=0;up<=8;++up) for (int down=0;down<=9;++down) {
    EvolveSettings e{};
    e.duration=uint8_t(up);e.recovery=uint8_t(down);
    const unsigned end=evolveRise(e)+evolveFall(e);
    bool returning;
    const float p=evolveProgress(e,end,returning);
    if (!down) {
      assert(evolveCycle(e,end*2)==0 && p==1);
      continue;
    }
    assert(evolveCycle(e,end-1)==0 && evolveCycle(e,end)==1 && p==0);
    assert(paired.gain(true,50,p,0)==paired.gain(false,50,p,0));
    e.frozen=1;e.frozenTick=end-1;
    assert(evolveCycle(e,end*2)==0);
    ++transitions;
  }
  std::printf("phase handoffs at zero=%d, hold cases=9\n",transitions);
}

void levels() {
  for (int amount:{0,25,50,75,100}) {
    Contrast c;c.include(true,0);c.include(false,0);
    std::printf("depth=%d proposed=%.6f existing_velocity_floor=%.6f\n",amount,
      c.gain(false,amount,1.,0),velocityFloor(amount,EvolveSettings::Rotate));
  }
  // Keep the original input, including a previous trim, until the final rounding.
  int checks=0;
  double worst=0.;
  for (int v=1;v<=127;v++) for (int depth=0;depth<=100;depth++)
    for (int prior:{1,9830,26214,65535}) for (int mem:{25,100}) {
      Contrast c;c.include(true,0);c.include(false,0);
      const double scale=c.gain(false,depth,1.,0);
      const double gain=prior/65535.*scale*mem/100.;
      const int stored=std::max(1L,std::lround(65535.*gain));
      PhraseRow out{};
      out.dynamics.input=uint8_t(v);
      out.dynamics.gain=uint16_t(stored);
      out.volume=out.dynamics.level();
      assert(out.hasTrim() && out.volume<=v && stored<=prior);
      worst=std::max(worst,std::abs(out.trim()-gain));
      ++checks;
    }
  assert(worst<1./65535.);
  std::printf("gain storage checks=%d max_abs_error=%.9f\n",checks,worst);
}

void probe(Project& p) {
  auto& ph=p.phrases[0];
  auto& s=p.instruments[0].chip.sample;
  int trials=0;
  for (int scene=0;scene<8;++scene) {
    phraseClear(&ph); ph.length=16;
    auto& e=ph.evolve;
    e.seed=1123;e.duration=0;e.recovery=1;
    auto hit=[&](int i) {
      auto& row=ph.rows[i];
      row.note=48;row.volume=100;row.instrument=0;
      e.select(i,true);
    };
    if (scene==0 || scene==4 || scene==6) {
      for (int i=0;i<16;i+=2) if (scene!=6 || i!=2) hit(i);
    } else if (scene==5 || scene==7) {
      for (int i=0;i<16;i+=4) hit(i);
    } else hit(0);
    if (scene==4) {
      touch::Batch h;
      h.op=touch::BatchOp::humanize; h.velocity=20;h.feel=0;h.jitter=0;h.seed=41;
      h.range(0,15);
      h.apply(ph.rows,p.pitchTable.length,16);
    }
    if ((scene>=1 && scene<=3) || scene==7) {
      e.activity=50;
      e.fill.range=65535;
      e.fill.ghost=scene==3;
      e.fill.low=e.fill.high=40;
      e.fill.extra=scene==7 ? 1:4;
      e.fill.rhythm=scene==2 ? FillSettings::Current:FillSettings::Auto;
    }
    e.velocity=50;e.velocityMode=EvolveSettings::Rotate;
    EvolveGroup group{};group.prepare(p,0);
    evolveFill::Plan plan;
    if (e.filling()) plan.prepareFor(p,ph,e);
    const int extra=std::min<int>(plan.count,e.fill.extra);
    auto before=ph;
    std::printf("scene=%d extra=%d\n",scene,extra);
    Contrast c[3];
    for (int i=0;i<16;++i) {
      PhraseRow row=ph.rows[i];
      const bool added=plan.resolve(ph,e,i,96,row);
      if (!added && !group.velocityPosition[i]) continue;
      const int rank=added ? plan.rank[i]:0;
      const int src=added ? plan.from[i]-1:i;
      assert(added ? !group.velocityPosition[i]:e.selected(i));
      for (auto mode:{Beat,Offbeat,Groups}) c[mode].include(strong(mode,i),rank);
      const double level=(row.hasTrim() ? row.dynamics.input:row.volume)*row.trim();
      // Output to the read-only lab. Source indices here are one-based.
      std::fprintf(stderr,"%d %d %d %d %.8f\n",scene,i+1,rank,src+1,level);
    }
    for (auto mode:{Beat,Offbeat,Groups}) {
      std::printf(" %s start=%.4f",names[mode],c[mode].start(extra));
      for (int t=0;t<=96;t++) {
        bool back;
        float p1=evolveProgress(e,t,back),p2=evolveProgress(e,192-t,back);
        assert(p1==p2);
        auto frozen=e;
        frozen.frozen=1; frozen.frozenTick=t;
        assert(evolveProgress(frozen,439,back)==p1);
        for (int i=0;i<16;++i) {
          PhraseRow a{},b{};
          const bool add=plan.resolve(ph,e,i,t,a);
          assert(add==plan.resolve(ph,frozen,i,439,b));
          if (!group.velocityPosition[i] && !add) continue;
          if (add) {
            assert(a.volume==b.volume && a.trim()==b.trim());
            assert(evolveMultiplier(e,group,i,t)==1.f);
          }
          const double g=c[mode].gain(strong(mode,i),50,p1,extra);
          assert(g==c[mode].gain(strong(mode,i),50,p2,extra));
          assert(g>0. && g<=1. && (!strong(mode,i) || g==1.));
          if (t==48 || t==96)
            std::fprintf(stderr,"g %d %d %d %d %.9f\n",scene,int(mode),t,i+1,g);
          ++trials;
        }
      }
    }
    std::printf("\n");
    // At 6 ticks per row a reachable peak need not be heard at an attack.
    // Compare the largest reduction at actual scheduled positions in a
    // straight loop with one, four or eight bars each way and no hold.
    if (scene==1 || scene==2) for (bool both:{true,false}) for (int power:{0,2,3}) {
      auto loop=e;
      loop.duration=power;
      loop.recovery=power+1;
      std::printf(" scene=%d gate=%s bars_each_way=%d",scene,both ? "both":"strong",1<<power);
      for (auto mode:{Beat,Offbeat,Groups}) {
        double deepest=0;
        int changed=0;
        for (unsigned t=0;t<2*evolveRise(loop);t+=6) {
          const int i=(t/6)%16;
          PhraseRow a{};
          if (!group.velocityPosition[i] && !plan.resolve(ph,loop,i,t,a)) continue;
          bool back;
          const double progress=evolveProgress(loop,t,back);
          const double g=c[mode].gain(strong(mode,i),50,progress,extra,both);
          if (g<1.) ++changed;
          deepest=std::max(deepest,-20.*std::log10(g));
        }
        std::printf(" %s=%d/%.2fdB",names[mode],changed,deepest);
      }
      std::printf("\n");
    }
    assert(!std::memcmp(&before,&ph,sizeof(ph)));
  }
  // Instrument and selection guards in the actual Preview 40 group.
  phraseClear(&ph);ph.length=128;
  s.slice=sampleEncodeSlice(sliceModeEqual,128);
  for (int i:{0,1,2,3,4,127}) {
    auto& r=ph.rows[i];r.instrument=0;r.volume=100;r.note=48;
    ph.evolve.select(i,i!=3);
  }
  ph.rows[0].fx[0]={fxSLI,128};
  ph.rows[1].fx[0]={fxSLI,129};
  ph.rows[2].volume=EMPTY_VALUE_16;
  ph.rows[4].fx[0]={fxOFF,1};
  ph.evolve.velocityMode=EvolveSettings::Rotate;ph.evolve.velocity=50;
  EvolveGroup g{};g.prepare(p,0);
  assert(g.velocityCount==2 && g.velocityPosition[0] && g.velocityPosition[127]);
  ph.cycle=7;g.prepare(p,0);
  assert(g.velocityCount==1 && g.velocityPosition[0]);
  std::printf("active decisions=%d, SLI/selection/inheritance/Cycle guards OK\n",trials);
}
}

int main() {
  grids();levels();
  auto p=std::make_unique<Project>();
  p->pitchTable.length=96;p->pitchTable.octaveSize=12;
  tableClear(&p->tables[0]);
  auto& inst=p->instruments[0];
  inst.type=InstrumentType::Sample;
  auto& s=inst.chip.sample;
  int16_t silent[1024]{};
  s.data=silent;s.frameCount=1024;s.channels=1;s.sampleRate=8000;s.speedPercent=100;s.end=255;
  probe(*p);
}
