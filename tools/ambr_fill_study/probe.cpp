// By default compare static study copies. --integrated checks the live planner against that reference.
#include "chipnomad_lib.h"
#include "project_utils.h"
#include "phrase_memory.h"
#include "model.h"
#include <cassert>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <memory>
#include <vector>

using namespace fillStudy;
namespace {
using Engine=std::unique_ptr<ChipNomadState,decltype(&chipnomadDestroy)>;
Engine fresh(int frames=64) {
  Engine s(chipnomadCreate(),chipnomadDestroy);
  auto& p=s->project;
  projectInitTouchSong(&p);
  p.tickRate=32; // 80 BPM at 24 ticks/beat. 1500 frames/step at 8 kHz.
  for (auto& row:p.song) for (auto& cell:row) cell=EMPTY_VALUE_16;
  p.song[0][0]=0;
  chainClear(&p.chains[0]);
  p.chains[0].rows[0].phrase=0;
  phraseClear(&p.phrases[0]);
  p.trackVolume[0]=100;
  auto& inst=p.instruments[0];
  getInstrumentFunctions(InstrumentType::Sample).init(&inst);
  inst.volume=160;
  auto& a=inst.chip.sample;
  a.channels=1; a.sampleRate=8000; a.frameCount=frames;
  a.attack=a.decay=a.release=0; a.sustain=255;
  a.data=static_cast<int16_t*>(malloc(frames*sizeof(int16_t)));
  assert(a.data);
  std::fill_n(a.data,frames,2048);
  return s;
}
StepMask all() {
  StepMask m;
  for (int i=0;i<128;i++) m|=StepMask::single(i);
  return m;
}
EvolveSettings clock33() {
  EvolveSettings e{};
  e.seed=1123; e.duration=0; e.recovery=1;
  return e;
}
void hit(Phrase& ph,int i,int vol=100) {
  auto& r=ph.rows[i];
  r.note=48; r.instrument=0; r.volume=vol;
}
void basic(Phrase& ph,int stride=4) {
  phraseClear(&ph);
  for (int i=0;i<16;i+=stride) hit(ph,i);
}
void printCatalog(Project& p) {
  // All 16-step patterns for cross-checking the browser model.
  printf("[");
  for (int mask=0;mask<65536;mask++) {
    auto& ph=p.phrases[0];
    phraseClear(&ph);
    for (int i=0;i<16;i++) if (mask>>i&1) hit(ph,i);
    Plan a; a.prepare(p,ph,all());
    printf("%s\"",mask?",":"");
    for (int i=0;i<16;i++) printf("%x",a.rank[i]);
    printf("\"");
  }
  printf("]\n");
}
void masks(Project& p) {
  auto& ph=p.phrases[0];
  Controls c{all()};
  auto e=clock33();
  unsigned trials=0;
  for (int pattern=0;pattern<256;pattern++) {
    phraseClear(&ph); ph.length=8;
    for (int i=0;i<8;i++) if (pattern>>i&1) hit(ph,i,10+i*13);
    const auto original=ph;
    for (int mask=0;mask<256;mask++) {
      c.range=StepMask(mask);
      Plan a; a.prepare(p,ph,c.range);
      int prev=-1,expected=0;
      for (int i=0;i<8;i++) {
        if (!(mask>>i&1)) prev=-1;
        else if (pattern>>i&1) prev=i;
        const int from=prev>=0 && prev<i ? prev+1:0;
        assert(a.from[i]==from);
        expected+=!!from;
      }
      assert(expected==a.count);
      unsigned prior=0;
      for (c.amount=0;c.amount<=100;c.amount++) {
        const int k=a.active(e,c.amount,96);
        assert(k==(expected*c.amount+50)/100);
        unsigned now=0;
        for (int i=0;i<8;i++) if (a.rank[i] && a.rank[i]<=k) now|=1u<<i;
        assert((prior&now)==prior && !(now&pattern) && (now&mask)==now);
        assert(__builtin_popcount(now)==k);
        prior=now;
        ++trials;
      }
      c.amount=100;
      auto copy=a.snapshot(ph,c,e,96);
      assert(!memcmp(&ph,&original,sizeof(ph)));
      for (int i=0;i<8;i++) if (a.from[i]) {
        auto& dst=copy.rows[i];
        assert(dst.hasTrim() && dst.dynamics.input==ph.rows[a.from[i]-1].volume);
        assert(dst.trim()>.1499f && dst.trim()<.4501f);
      } else assert(!memcmp(&ph.rows[i],&copy.rows[i],sizeof(PhraseRow)));
    }
  }
  printf("8 rows: %u pattern x selection x amount cases, monotone subsets, original unchanged.\n",trials);
}
void barriers(Project& p) {
  auto& ph=p.phrases[0];
  Plan a;
  int trials=0;
  auto check=[&](auto edit) {
    phraseClear(&ph); hit(ph,0); hit(ph,5);
    edit(ph.rows[2]);
    a.prepare(p,ph,all());
    assert(a.from[1]==1 && !a.from[2] && !a.from[3] && !a.from[4] && a.from[6]==6);
    ++trials;
  };
  check([](auto& r){r.note=NOTE_OFF;});
  check([](auto& r){r.note=48;});
  check([](auto& r){r.volume=0;});
  check([](auto& r){r.instrument=0;});
  check([](auto& r){r.fx[1]={fxSLI,2};});
  check([](auto& r){r.fx[2].value=1;});
  check([](auto& r){r.dynamics.rest=1;});
  check([](auto& r){r.dynamics.held={1,2,3};});
  check([](auto& r){r.dynamics.micros=-1;});
  check([](auto& r){r.noteEQ.q[1]=7;});
  check([](auto& r){r.noteEQ.bypass=1;});
  check([](auto& r){r.timing=-1;});
  check([](auto& r){r.swing=1;});
  check([](auto& r){r.note=48; r.instrument=0; r.volume=0;});
  check([](auto& r){r.note=48; r.instrument=0; r.volume=100; r.fx[0]={fxSPT,1};});
  check([](auto& r){r.note=48; r.instrument=0; r.volume=100; r.dynamics.rest=1;});
  basic(ph);
  auto& inst=p.instruments[0]; auto& s=inst.chip.sample;
  s.loopMode=1; a.prepare(p,ph,all()); assert(!a.count); s.loopMode=0;
  s.stretchMode=1; a.prepare(p,ph,all()); assert(!a.count); s.stretchMode=0;
  auto* data=s.data;s.data=nullptr; a.prepare(p,ph,all()); assert(!a.count); s.data=data;
  s.slice=sampleEncodeSlice(sliceModeEqual,128);
  for (int i:{0,1,16,64,127,128}) {
    ph.rows[0].fx[1]={fxSLI,uint8_t(i)};
    a.prepare(p,ph,all()); assert(a.count==12);
    auto copy=a.snapshot(ph,Controls{all(),100},clock33(),96);
    for (int j=1;j<=3;j++) {
      auto& r=copy.rows[j];
      assert(r.fx[1].command==fxSLI && r.fx[1].value==i);
      assert(sampleMotion::originalIndex(s,inst,r,p.pitchTable.length,0)==
             sampleMotion::originalIndex(s,inst,ph.rows[0],p.pitchTable.length,0));
    }
  }
  ph.rows[0].fx[1].value=129;
  a.prepare(p,ph,all()); assert(a.count==9);
  ph.rows[0].fx[0]={fxSLI,1}; ph.rows[0].fx[1].value=1;
  a.prepare(p,ph,all()); assert(a.count==9);
  s.slice=0;
  printf("%d row barriers, loop/stretch/missing PCM, six legal SLI values and two invalid SLI cases passed.\n",trials);
}
void cycles(Project& p) {
  auto& ph=p.phrases[0];
  unsigned trials=0;
  auto clock=clock33();
  Plan a;
  for (int n=1;n<=128;n++) {
    phraseClear(&ph); ph.length=n;
    for (int i=0;i<n;i+=4) hit(ph,i);
    for (int c=0;c<=n;c++) for (bool carry:{false,true}) {
      ph.cycle=c; ph.continueCycle=carry;
      a.prepare(p,ph,all());
      const int len=c?c:n;
      assert(a.count==len-(len+3)/4);
      auto phase=ph.nextPhase({});
      for (int i=0;i<n;++i) {
        const int row=ph.sourceStep(i,phase);
        assert(row==(i+(carry?n:0))%len);
        assert(a.from[row]==(row%4 ? row/4*4+1:0));
        if (i>=len) assert(!a.rank[i]);
      }
      ++trials;
    }
  }
  printf("Lengths 1..128, Cycle and Continue: %u configurations. Plan %zu bytes.\n",trials,sizeof(a));
  for (int i=0;i<=100;i++) for (int t=0;t<=96;t++) {
    assert(a.active(clock,i,t)==a.active(clock,i,192-t));
    auto held=clock;
    held.frozen=1; held.frozenTick=t;
    assert(a.active(held,i,4000000000u)==a.active(clock,i,t));
    held.frozen=0; held.recovery=0;
    assert(a.active(held,i,4000000000u)==a.target(i));
    held.bypass=1;
    assert(!a.active(held,i,t));
  }
  printf("Recovery symmetry, frozen tick, held end and bypass: 9797 time/amount cases.\n");
  basic(ph); a.prepare(p,ph,all());
  printf("Added rows in order:");
  for (int n=1;n<=a.count;n++) for (int i=0;i<16;i++) if (a.rank[i]==n) printf(" %02d",i+1);
  printf("\n");
  for (int k:{3,4,6,9,12}) {
    int linear[4]{},spread[4]{},extra=0;
    for (int i=0;i<16;i++) if (a.rank[i]) {
      linear[i/4]+=extra++<k;
      spread[i/4]+=a.rank[i]<=k;
    }
    printf("%d extras by beat: linear %d/%d/%d/%d, spread %d/%d/%d/%d\n",k,
      linear[0],linear[1],linear[2],linear[3],spread[0],spread[1],spread[2],spread[3]);
  }
  for (int amount:{25,50,100}) {
    int attacks=0;
    for (int i=0;i<16;i++) if (a.rank[i] && a.rank[i]<=a.active(clock,amount,i*6)) ++attacks;
    printf("%d%%: playing attacks in first rise bar %d, target snapshot %d (including originals)\n",amount,4+attacks,4+a.target(amount));
  }
  Controls ctrl{all(),100};
  auto ref=a.snapshot(ph,ctrl,clock,96);
  auto again=a.snapshot(ph,ctrl,clock,288);
  for(int i=0;i<16;++i) assert(ref.rows[i].dynamics.gain==again.rows[i].dynamics.gain);
  printf("Stable ghost percentages for 12 extras:");
  for(int i=0;i<16;i++) if (a.rank[i]) printf(" %d",a.level(i,ctrl,clock.seed));
  printf("\n");
  for (int v=1;v<=127;v++) for (int pct=1;pct<=99;pct++) {
    ph.rows[0].volume=v;
    ctrl.low=ctrl.high=pct;
    auto copy=a.snapshot(ph,ctrl,clock,96);
    auto& r=copy.rows[1];
    assert(r.hasTrim() && r.dynamics.input==v && r.volume>0 && r.volume<=v);
    assert(std::abs(r.trim()-.01*pct)<.000008);
  }
  printf("12,573 gain cases (input 1..127, 1..99%%). No zero and no compounding.\n");
}

using PCM=std::vector<float>;
PCM run(Engine& s,int block) {
  chipnomadInitChips(s.get(),8000,nullptr);
  assert(chipnomadQueuePlaybackStartSong(s.get(),0,0,1));
  PCM pcm(2*24000);
  for (int i=0;i<24000;i+=block) {
    auto n=std::min(block,24000-i);
    assert(chipnomadRender(s.get(),pcm.data()+2*i,n)==n);
  }
  for (auto v:pcm) assert(std::isfinite(v));
  return pcm;
}
float peak(const PCM& samples,int step,int offset=0,int width=300) {
  float out=0;
  for (int i=0;i<width;i++) out=std::max(out,std::abs(samples[2*(step*1500+i+offset)]));
  return out;
}
PCM testAudio(int block,int level,bool naive,bool inherit,bool chop=false,int length=64) {
  auto s=fresh(chop ? 128*64:length);
  auto& p=s->project;
  auto& ph=p.phrases[0];
  hit(ph,0);
  if (inherit) ph.rows[2].note=48;
  if (chop) {
    auto& a=p.instruments[0].chip.sample;
    a.slice=sampleEncodeSlice(sliceModeEqual,128);
    std::fill_n(a.data,127*64,0);
    ph.rows[0].fx[0]={fxSLI,128};
  }
  Plan a;
  Controls ctrl{StepMask(3),100,true,level,level};
  a.prepare(p,ph,ctrl.range); assert(a.count==1);
  auto copy=a.snapshot(ph,ctrl,clock33(),96);
  if (level && naive) copy.rows[1].dynamics={};
  if (level) ph=copy;
  return run(s,block);
}
void audio() {
  const auto base=testAudio(250,0,false,true);
  assert(peak(base,0)>.0001 && peak(base,2)>.0001 && peak(base,1)<.0001);
  for (int v:{15,25,45}) {
    const auto trim=testAudio(250,v,false,true);
    const auto simple=testAudio(250,v,true,true);
    const auto level=peak(trim,1)/peak(base,0);
    const auto after=peak(trim,2)/peak(base,2);
    const auto inherited=peak(simple,2)/peak(base,2);
    printf("Ghost %d%%: peak %.5f, next inherited note %.5f (plain volume %.5f)\n",v,level,after,inherited);
    assert(std::abs(after-1)<.002 && inherited<.6 && std::abs(level-v*.01)<.03);
    for (int block:{64,117,512}) {
      auto other=testAudio(block,v,false,true);
      for (size_t j=0;j<other.size();++j) assert(std::abs(trim[j]-other[j])<.00002);
    }
  }
  const auto long0=testAudio(250,0,false,false,false,5500);
  const auto long1=testAudio(250,25,false,false,false,5500);
  printf("Long sample: tail after retrigger %.5f of uninterrupted peak\n",peak(long1,1,640)/peak(long0,1,640));
  assert(peak(long0,1,640)>.0001 && peak(long1,1,640)<.6*peak(long0,1,640));
  const auto chop=testAudio(117,25,false,false,true);
  printf("Only slice 128 contains data: source peak %.6f, repeated peak %.6f\n",peak(chop,0),peak(chop,1));
  assert(peak(chop,0)>.0001 && peak(chop,1)>.0001);
}
void countAndMemory(Project& p) {
  auto& ph=p.phrases[0];
  phraseClear(&ph); ph.length=128; hit(ph,0);
  auto clock=clock33(); Plan a; a.prepare(p,ph,all());
  assert(a.count==127);
  bool found[128]{};
  for (int i=0;i<=100;i++) found[a.target(i)]=true;
  int missing=0;
  for (int k=0;k<=127;k++) {
    missing+=!found[k];
    auto copy=a.snapshot(ph,Controls{all(),50,true,15,45,k},clock,96);
    int attacks=0;
    for (auto& r:copy.rows) if (r.note==48) ++attacks;
    assert(attacks==k+1);
  }
  printf("One source, 127 gaps: %d counts unreachable with whole percentages. All 128 exact counts passed.\n",missing);
  basic(ph);
  ph.evolve.select(0,true);
  ph.evolve.memory=60; ph.evolve.healing=2;
  a.prepare(p,ph,all());
  auto copy=a.snapshot(ph,Controls{all(),100},clock,96);
  static PhraseMemory mem;
  mem.begin();
  for (int t=0;t<2;t++) for (int turn=0;turn<4;turn++) {
    mem.trigger(t,0,copy,0,0,turn*16);
    for (int i=1;i<4;i++) assert(!mem.listens(0,copy.evolve,i));
  }
  mem.trigger(1,0,copy,0,0,64);
  float healed=mem.trigger(0,0,copy,0,0,80), steady=mem.trigger(1,0,copy,0,0,80);
  assert(std::abs(healed-.55f)<1e-5 && std::abs(steady-.40f)<1e-5);
  printf("Separate memory selection: one missed turn %.2f vs continuous %.2f. No generated row selected.\n",healed,steady);
}
void repeats() {
  auto s=fresh();
  auto& p=s->project;
  auto& inst=p.instruments[1];
  getInstrumentFunctions(InstrumentType::Sample).init(&inst);
  inst.volume=160;
  auto& other=inst.chip.sample;
  other.channels=1; other.sampleRate=8000; other.frameCount=64;
  other.attack=other.decay=other.release=0; other.sustain=255;
  other.data=static_cast<int16_t*>(malloc(64*sizeof(int16_t)));
  assert(other.data);
  std::fill_n(other.data,64,1024);
  auto& ph=p.phrases[0];
  basic(ph);
  for (int i=4;i<16;i+=8) {
    ph.rows[i].instrument=1;
    ph.rows[i].note=55;
    ph.rows[i].volume=60;
  }
  Plan a; a.prepare(p,ph,all());
  const auto original=ph;
  auto e=clock33();
  Controls c{all(),50,true,25,25,4};
  ph=a.snapshot(ph,c,e,96);
  auto samples=run(s,117);
  for (int i=0;i<16;i+=4) {
    auto& r=ph.rows[i+2];
    assert(r.instrument==original.rows[i].instrument && r.note==original.rows[i].note);
    assert(r.hasTrim() && r.dynamics.input==original.rows[i].volume);
    assert(peak(samples,i)>.0001 && std::abs(peak(samples,i+2)/peak(samples,i)-.25f)<.001f);
    assert(peak(samples,i+1)<.0001 && peak(samples,i+3)<.0001);
  }
  auto dense=fresh();
  auto& d=dense->project;
  auto& single=d.phrases[0];hit(single,0);
  a.prepare(d,single,all());
  single=a.snapshot(single,Controls{all(),100,false},clock33(),96);
  auto full=run(dense,512);
  for (int i=0;i<16;i++) assert(peak(full,i)>.0001);
  printf("Two alternating instruments at different notes and levels, one source to 16 consecutive attacks passed.\n");
}
void persistence(Project& p) {
  auto& ph=p.phrases[0];
  basic(ph);
  Plan a; a.prepare(p,ph,all());
  auto e=clock33();
  for (int v:{1,20,100,127}) for (int amount:{25,50,100}) for (bool ghost:{false,true}) {
    for (int i=0;i<16;i+=4) ph.rows[i].volume=v;
    auto& copy=p.phrases[1];
    copy=a.snapshot(ph,Controls{all(),amount,ghost},e,96);
    const char* path="fill-study.cct";
    assert(projectSave(&p,path)==0);
    auto q=fresh();
    assert(projectLoad(&q->project,path)==0);
    for (int i=0;i<16;i++) {
      auto& expected=copy.rows[i];
      auto& loaded=q->project.phrases[1].rows[i];
      assert(loaded.instrument==expected.instrument && loaded.note==expected.note);
      assert(loaded.volume==expected.volume && loaded.trim()==expected.trim());
      assert(loaded.dynamics.input==expected.dynamics.input);
      assert(q->project.phrases[0].rows[i].note==ph.rows[i].note);
    }
  }
  printf("24 independent static copies saved and reopened via real projectSave and projectLoad.\n");
}
// Compare eight live and printed phrases through the actual render loop.
PCM renderBank(int block,bool print) {
  auto s=fresh();
  auto& p=s->project;
  p.tracksCount=8;
  for (int t=0;t<8;++t) {
    p.song[0][t]=t;
    p.trackVolume[t]=60;
    chainClear(&p.chains[t]);
    p.chains[t].rows[0].phrase=t;
    auto& ph=p.phrases[t];
    phraseClear(&ph);
    ph.length=128;
    hit(ph,0,45+5*t);
    auto& e=ph.evolve;
    e=clock33();
    e.select(0,true);
    e.seed+=t;
    e.activity=50;
    e.fill={all(),127,1,15,45};
    e.frozen=1;
    e.frozenTick=96;
    if (print) {
      Phrase copy;
      assert(renderFrozenPhrase(p,t,e,copy));
      ph=copy;
    }
  }
  chipnomadInitChips(s.get(),8000,nullptr);
  assert(chipnomadQueuePlaybackStartSong(s.get(),0,0,1));
  constexpr int frames=128*1500;
  PCM pcm(2*frames);
  for (int i=0;i<frames;i+=block) {
    const int n=std::min(block,frames-i);
    assert(chipnomadRender(s.get(),pcm.data()+2*i,n)==n);
  }
  for (float v:pcm) assert(std::isfinite(v));
  for (int i=0;i<128;++i) assert(peak(pcm,i)>.0001f);
  return pcm;
}
void bank() {
  const auto copy=renderBank(250,true);
  for (int block:{64,117,512}) {
    const auto live=renderBank(block,false);
    for (size_t i=0;i<live.size();++i) assert(std::abs(live[i]-copy[i])<.00002f);
  }
  printf("Eight simultaneous 128-step phrases with 127 extras each match printed audio at 8 kHz.\n");
}

// Verify all eight-step selections, every sixteen-step rhythm and long Cycles.
void integrated(Project& p) {
  auto& ph=p.phrases[0];
  unsigned long long cases=0,steps=0;
  auto run=[&](StepMask range) {
    auto e=clock33();
    e.activity=50;
    e.fill={range,1,1,15,45};
    Controls c{range};
    Plan study; study.prepare(p,ph,range);
    evolveFill::Plan app; app.prepare(p,ph,range);
    assert(study.count==app.count);
    for (int i=0;i<ph.steps();++i) {
      assert(study.from[i]==app.from[i]);
      assert(study.rank[i]==app.rank[i]);
    }
    for (int extra=0;extra<=app.count;++extra) {
      e.fill.extra=extra; c.extra=extra;
      for (int time:{0,48,96,144,192}) {
        int n=study.active(e,c.amount,time,c.extra);
        assert(n==app.active(e,time));
        ++cases;
      }
    }
    c.extra=app.count;
    auto ref=study.snapshot(ph,c,e,96);
    for (int i=0;i<ph.steps();++i) {
      PhraseRow dst;
      bool use=app.resolve(ph,e,i,96,dst);
      assert(use==bool(study.rank[i]));
      if (use) {
        auto& row=ref.rows[i];
        assert(dst.note==row.note && dst.instrument==row.instrument && dst.volume==row.volume);
        assert(dst.dynamics.input==row.dynamics.input && dst.dynamics.gain==row.dynamics.gain);
        ++steps;
      }
    }
  };
  for (int n:{8,16}) for (int pattern=0;pattern<(1<<n);++pattern) {
    phraseClear(&ph);ph.length=n;
    for (int i=0;i<n;++i) if (pattern>>i&1) hit(ph,i,1+(i*53)%127);
    if (n==8) for (int mask=0;mask<256;++mask) run(StepMask(mask));
    else run(StepMask(65535));
  }
  phraseClear(&ph);ph.length=128;hit(ph,0);
  for (int i=0;i<128;++i) {ph.cycle=i;run(all());}
  printf("%llu time + count cases, %llu generated hits, levels and positions match\n",cases,steps);
}
} // namespace
int main(int argc,char** argv) {
  setbuf(stdout,nullptr);
  auto s=fresh(8192);
  auto& p=s->project;
  if (argc>1 && !strcmp(argv[1],"--integrated")) { integrated(p); bank(); return 0; }
  if (argc>1 && !strcmp(argv[1],"--catalog")) {printCatalog(p); return 0;}
  masks(p); barriers(p); cycles(p); countAndMemory(p); audio(); repeats(); persistence(p);
  printf("PASS. Preview 32 engine, static study copies only.\n");
}
