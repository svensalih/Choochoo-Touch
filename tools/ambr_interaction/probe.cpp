// AMBR Preview 22 feasibility study. Control events only. No PCM rendering.
// Reuse real Evolve and chop eligibility, model a proposed *independent* link.
#include "phrase_evolve.h"
#include "pitch_table_utils.h"
#include "touch_note.h"
#include <array>
#include <cassert>
#include <cmath>
#include <cstdio>

namespace {
constexpr int N=PROJECT_MAX_TRACKS;
constexpr double recoveries[]={.25,.5,1.,2.,4.};
struct Link { uint8_t source=0, amount=0, recovery=0; }; // one-based source, zero = off
struct Attack {
  int frame=-1;               // within current tick, -1 if no sequenced trigger
  double level=0;             // normalised, post-trim and Evolve, pre-link
  bool enabled=true;          // snapshot of trackEnabled for the tick
  bool present() const { return frame>=0 && enabled && level>0; }
};
struct Memory {
  double peak=0, phase=1;
  double value() const { return peak*(1.-phase); }
  void advance(double portion) { phase=std::min(1.,phase+portion); }
  void hit(double level) {
    const double residual=value();
    peak=residual+.5*std::clamp(level,0.,1.)*(1.-residual);
    phase=0;
  }
};
struct Study {
  Link link[N]{};
  Memory memory[N]{};
  bool route(int target,Link next) {
    if (target<0 || target>=N || next.amount>100 || next.recovery>=std::size(recoveries)) return false;
    // Borrow the existing topology rule only. Do not copy the song's Drift routes.
    GrooveSettings topology{};
    for (int i=0;i<N;++i) topology.links[i].source=link[i].source;
    if (next.source && !topology.canFollow(target,next.source,N)) return false;
    if (link[target].source!=next.source) memory[target]={};
    link[target]=next;
    return true;
  }
  // Events have already been collected. Use the delayed attack's actual
  // offset even if the buffer is rendered in several smaller pieces.
  using Events=std::array<Attack,N>;
  std::array<double,N> tick(const Events& in,int frames,bool bypass=false) {
    assert(frames>0);
    std::array<double,N> gain;
    gain.fill(1.);
    for (int t=0;t<N;++t) {
      auto l=link[t];
      if (!l.source) continue;
      auto& m=memory[t];
      const auto& src=in[l.source-1];
      const auto& dst=in[t];
      assert(src.frame<frames && dst.frame<frames);
      const double step=1./(frames*24.*recoveries[l.recovery]);
      int cursor=0;
      auto advance=[&](int frame) {
        assert(frame>=cursor);
        m.advance((frame-cursor)*step);
        cursor=frame;
      };
      auto read=[&] {
        advance(dst.frame);
        if (!bypass) gain[t]=1.-.01*l.amount*m.value();
      };
      // At equal offsets the source is applied first, regardless of track index.
      if (dst.present() && (!src.present() || dst.frame<src.frame)) read();
      if (src.present()) { advance(src.frame); m.hit(src.level); }
      if (dst.present() && src.present() && dst.frame>=src.frame) read();
      advance(frames);
    }
    return gain;
  }
};
bool near(double a,double b) { return std::abs(a-b)<1.e-10; }

void order() {
  unsigned long long cases=0;
  for (int src=0;src<N;++src) for (int dst=0;dst<N;++dst) if (src!=dst)
    for (int rate:{44100,48000,96000}) for (int bpm:{60,80,123,180}) {
      const int frames=int(rate*60./(bpm*24.));
      for (int a:{0,1,frames/2,frames-1}) for (int b:{0,1,frames/2,frames-1})
        for (int r=0;r<5;r++) for (int amount:{0,60,100}) {
          Study s;
          assert(s.route(dst,{uint8_t(src+1),uint8_t(amount),uint8_t(r)}));
          Study::Events in{};
          in[src]={a,1.};
          in[dst]={b,.7};
          auto gains=s.tick(in,frames);
          double at=b<a ? 0.:.5*(1.-(b-a)/(24.*frames*recoveries[r]));
          assert(near(gains[dst],1.-.01*amount*at));
          for (int i=0;i<N;++i) if (i!=dst) assert(gains[i]==1.);
          in[src]={};
          in[dst]={0,.7};
          const double residual=.5*(1.-(frames-a)/(24.*frames*recoveries[r]));
          assert(near(s.tick(in,frames)[dst],1.-.01*amount*residual));
          ++cases;
        }
    }
  printf("Ordered track pairs and within-tick offsets: %llu cases passed\n",cases);
}

void history() {
  Study s;
  assert(!s.route(0,{1,80,3}) && !s.route(0,{N+1,80,3}));
  assert(!s.route(1,{1,101,3}) && !s.route(1,{1,80,5}));
  assert(s.route(1,{1,80,3}) && s.route(2,{1,80,2})); // shared source
  assert(!s.route(0,{2,80,3}) && !s.route(3,{2,80,3}) && !s.route(0,{4,80,3}));
  Study::Events in{};
  in[0]={0,1.}; in[1]=in[2]={0,.8};
  assert(near(s.tick(in,1500,true)[1],1.)); // bypass keeps the shadow history
  in[0].enabled=false;
  for (int i=1;i<=48;i++) {
    auto gains=s.tick(in,1500);
    assert(near(gains[1],1.-.4*(1.-i/48.)));
    assert(near(gains[2],1.-.4*std::max(0.,1.-i/24.)));
  }
  in[0]={0,.5};
  in[1]={}; // a resting target never retriggers or edits a sounding voice
  assert(s.tick(in,1500)[1]==1.);
  assert(near(s.memory[1].value(),.25*47./48.));
  const auto held=s.memory[1].value();
  assert(s.route(1,{1,30,1}) && s.memory[1].value()==held);
  assert(s.route(1,{4,30,1}) && s.memory[1].value()==0.);
  assert(s.route(1,{}) && s.tick(in,1500)[1]==1.);
  s={};
  assert(s.route(1,{1,100,4}));
  in[0]=in[1]={0,1.};
  for (int i=0;i<100000;++i) {
    const auto g=s.tick(in,1500)[1];
    assert(std::isfinite(g) && g>=0. && g<=1.);
  }
  printf("Fan-out, route guards, mute, bypass, rests, recovery, retarget and 100000 ticks passed\n");
}

// Isolated collision: a full trigger at frame 600 of a 1500-frame tick.
// A causal 10 ms transition suppresses the jump but misses the unison hit.
// This is an analysis of one isolated attack, not a second production mode.
void collision() {
  constexpr int rate=48000, frames=1500, onset=600;
  constexpr double rise=.010*rate;
  for (int delta:{-1,0,1,240,480}) {
    Study s;
    assert(s.route(1,{1,80,3}));
    Study::Events in{};
    in[0]={onset,100./127.}; in[1]={onset+delta,1.};
    const double immediate=s.tick(in,frames)[1];
    const double gradual=1.-(1.-immediate)*std::clamp(delta/rise,0.,1.);
    assert(gradual>=immediate && gradual<=1.);
    if (delta<=0) assert(gradual==1.);
    if (delta==0) assert(near(immediate,1.-40./127.));
    if (delta>=rise) assert(near(gradual,immediate));
    printf("Target %+d frames, 80 BPM: immediate %.4f%%, 10 ms rise %.4f%%\n",
           delta,100.*immediate,100.*gradual);
  }
}

// Treat a delayed attack once, even when it falls exactly on the boundary
// between two callbacks. Independent frame-by-frame reference vs tick plan.
void partition() {
  int cases=0;
  for (int frames:{919,1500,2000}) for (int block:{64,128,256,512,1024}) {
    for (int d:{-1,0,1}) for (int a:{1,block-1,block,block+1,frames-2}) {
      if (a>=frames-1) continue;
      Study s;
      assert(s.route(1,{1,80,3}));
      Study::Events in{};
      in[0]={a,100./127.}; in[1]={a+d,1.};
      const double planned=s.tick(in,frames)[1];
      bool sourceSeen=false;
      int countSource=0,countTarget=0;
      double observed=1.;
      for (int start=0;start<frames;start+=block)
        for (int f=start;f<std::min(frames,start+block);++f) {
          if (f==a) { sourceSeen=true; ++countSource; }
          if (f==a+d) {
            if (sourceSeen) observed=1.-40./127.*(1.-(f-a)/(48.*frames));
            ++countTarget;
          }
        }
      assert(near(planned,observed) && countSource==1 && countTarget==1);
      ++cases;
    }
  }
  printf("Simulated callback partitions: %d cases passed\n",cases);
}

void reference() {
  for (int strength:{100,127}) {
    Study s;
    assert(s.route(1,{1,80,3}));
    Study::Events in{};
    in[1]={0,1.};
    printf("Source %d/127, 80%%, 2 beats. Target gain %%:",strength);
    for (int tick=0;tick<=66;++tick) {
      in[0]=tick<=18 && tick%6==0 ? Attack{0,strength/127.}:Attack{};
      const auto gain=s.tick(in,1500)[1];
      if (tick==0 || tick==6 || tick==12 || tick==18 || tick==42 || tick==66)
        printf(" %.4f",100.*gain);
      if (tick==66) assert(near(gain,1.));
    }
    puts("");
  }
}

Project project;
int16_t silent[128*1024]{};
// Use the original voice's control path only. Never call render().
void stage(InstrumentSample& sample) {
  Study s;
  assert(s.route(1,{1,80,3}));
  Study::Events in{};
  in[0]={900,100./127.}; in[1]={900,1.};
  SampleVoice voice{};
  voice.init(48000);
  assert(sampleSliceInitEven(&sample,sliceModeEqual,128)==128);
  for (int i=0;i<128;++i) {
    voice.configure(&sample,0,1,100,0,255,0,10000,0,-1,-1,-1,-1,-1,128,i,0,32);
    voice.stageEvolve(.75f);
    voice.noteOn();
    const auto first=voice.playbackFrame();
    assert(first==double(i*1024));
    const auto linked=float(.75*s.tick(in,1500)[1]);
    voice.stageAge(.375f,123,i);
    voice.stageEvolve(linked);
    voice.prepareDelay(&sample);
    assert(voice.evolveAtAttack()==.75f && voice.ageAtAttack()==0.f);
    const auto skipped=voice.noteOn({1,1.f},100);
    assert(skipped==48 && voice.playbackFrame()==first+skipped);
    assert(voice.evolveAtAttack()==linked && voice.ageAtAttack()==.375f);
    assert(voice.ageRegion(&sample)==i);
    voice.noteOn();
    assert(voice.evolveAtAttack()==1.f && voice.ageAtAttack()==0.f);
  }
  printf("SampleVoice staging, previous gain, Age, 1 ms Start and next-trigger reset: 128 regions passed\n");
}

void eligibility() {
  auto& ph=project.phrases[0];
  phraseClear(&ph);
  tableClear(&project.tables[0]);
  calculateLinearPitchTable12TET(&project);
  auto& inst=project.instruments[0];
  inst.type=InstrumentType::Sample;
  auto& a=inst.chip.sample;
  a={}; a.data=silent; a.frameCount=128*1024; a.channels=1; a.sampleRate=48000;
  a.speedPercent=100; a.end=255; a.slice=sampleEncodeSlice(sliceModeEqual,128);
  for (int length:{108,48}) {
    project.pitchTable.length=length;
    int legacy=0, proposed=0;
    for (int i=0;i<128;++i) {
      auto row=ph.rows[0];
      assert(touch::writeChop(row,i,0,length));
      assert(touch::chosenChop(row,128)==i);
      legacy+=evolveEligible(project,row);
      proposed+=evolveStartEligible(project,row);
      row.dynamics.rest=1;
      assert(!evolveStartEligible(project,row));
    }
    assert(legacy==length && proposed==128);
    printf("Pitch table %d: existing generic eligibility %d, Start eligibility %d/128 chops\n",
           length,legacy,proposed);
  }
  stage(a);
  a.slice=0;
  for (int i=0;i<2;++i) {
    auto& row=ph.rows[i];
    row.note=24; row.instrument=0; row.volume=100;
    ph.evolve.select(i,true);
  }
  auto& e=ph.evolve;
  e.velocity=75; e.activity=50; e.duration=0; e.recovery=0;
  EvolveGroup group;
  group.prepare(project,0);
  assert(group.count==2);
  assert(!group.rests(e,0,96) && group.rests(e,1,96));
  e.followVelocity=true;
  assert(group.rests(e,0,96) && !group.rests(e,1,96));
  const auto first=evolveMultiplier(e,group,0,96);
  const auto second=evolveMultiplier(e,group,1,96);
  assert(std::abs(first-.1)<1.e-5 && second==1.);
  auto& row=ph.rows[0];
  row.dynamics.input=100; row.dynamics.gain=32768; row.volume=row.dynamics.level();
  assert(row.hasTrim() && row.volume==50);
  const double level=row.dynamics.input/127.*row.trim()*first;
  assert(std::abs(level-.03937)<.00001);
  assert(evolveStartEligible(project,row));
  a.loopMode=1; assert(!evolveStartEligible(project,row)); a.loopMode=0;
  a.stretchMode=1; assert(!evolveStartEligible(project,row)); a.stretchMode=0;
  row.fx[0]={fxSPT,1};
  assert(!evolveStartEligible(project,row) && evolvePitchEligible(project,row));
  printf("Real Activity ranking, Follow Velocity, stored trim and Evolve gain checked\n");
}
}
int main() {
  static_assert(N==8);
  order(); history(); reference(); collision(); partition(); eligibility();
  printf("Host sizes in bytes: link %zu, memory %zu, attack %zu, study %zu\n",
         sizeof(Link),sizeof(Memory),sizeof(Attack),sizeof(Study));
}
