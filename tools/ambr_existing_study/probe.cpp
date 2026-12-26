// Standalone Preview 34 research. The app has no dependency on this code.
#include "chipnomad_lib.h"
#include "project_utils.h"
#include "phrase_memory.h"
#include "model.h"
#include <cstdio>
#include <cstring>
#include <memory>
#include <vector>
#ifdef NDEBUG
#error Run the study with assertions enabled
#endif
using namespace existingStudy;
namespace {
using Engine=std::unique_ptr<ChipNomadState,decltype(&chipnomadDestroy)>;
Engine fresh() {
  Engine s(chipnomadCreate(),chipnomadDestroy);
  auto& p=s->project;
  projectInitTouchSong(&p);
  p.tickRate=32;
  for (auto& row:p.song) for (auto& cell:row) cell=EMPTY_VALUE_16;
  p.song[0][0]=0;
  chainClear(&p.chains[0]);
  p.chains[0].rows[0].phrase=0;
  phraseClear(&p.phrases[0]);
  p.trackVolume[0]=100;
  for (int id=0;id<2;++id) {
    auto& inst=p.instruments[id];
    getInstrumentFunctions(InstrumentType::Sample).init(&inst);
    inst.volume=160;
    auto& a=inst.chip.sample;
    a.channels=1; a.sampleRate=8000; a.frameCount=64;
    a.attack=a.decay=a.release=0; a.sustain=255;
    a.data=static_cast<int16_t*>(malloc(8192*sizeof(int16_t)));
    assert(a.data);
    std::fill_n(a.data,8192,id ? -2048:2048);
  }
  return s;
}
StepMask all() {
  StepMask m;
  for (int i=0;i<128;++i) m|=StepMask::single(i);
  return m;
}
void hit(Phrase& ph,int i,int note=48,int inst=0,int vol=100) {
  auto& r=ph.rows[i];
  r.note=note; r.instrument=inst; r.volume=vol;
}
EvolveSettings settings(int count=4,int seed=1) {
  EvolveSettings e{};
  e.activity=50; e.seed=seed; e.duration=0; e.recovery=1;
  e.fill={all(),uint8_t(count),1,15,45};
  return e;
}
Phrase print(const Phrase& ph,const evolveFill::Plan& plan,EvolveSettings e,int time=96) {
  Phrase copy=ph;
  copy.evolve={};
  for (int i=0;i<ph.steps();++i) plan.resolve(ph,e,i,time,copy.rows[i]);
  return copy;
}
void layout(Phrase& ph,int code) {
  phraseClear(&ph);
  for (int i=0;i<16;++i,code/=4) if (code%4) hit(ph,i,47+code%4);
}
void catalog(Project& p) {
  auto& ph=p.phrases[0];
  unsigned state=42;
  for (int t=0;t<4096;++t) {
    state=1664525u*state+1013904223u;
    layout(ph,state&0x7fffffffu);
    Plan a;
    a.prepare(p,ph,all(),t+1);
    printf("%u %d",state&0x7fffffffu,t+1);
    for (int i=0;i<16;++i) printf(" %d,%d,%d",a.repeat.rank[i],a.repeat.from[i],a.chosen.from[i]);
    puts("");
  }
}
void compare(Project& p) {
  auto& ph=p.phrases[0];
  constexpr int runs=4096;
  const char* names[]={"Rows","Uniform","Different","Balanced"};
  for (int shape=0;shape<2;++shape) {
    phraseClear(&ph);
    for (int i=0;i<4;i++) hit(ph,i*4,48+(shape ? i%3:i==3));
    printf("Four extras on %s, %d seeds per method\n",shape ? "ABCA":"AAAB",runs);
    for (int m=0;m<4;++m) {
      int same=0,ones=0,used=0,share=0,changed=0;
      int prev[16]{};
      for (int seed=1;seed<=runs;++seed) {
        Plan a; a.prepare(p,ph,all(),seed,Method(m));
        int mask=0;
        for (int i:{2,6,10,14}) {
          const int k=a.chosen.from[i]-1,cur=ph.rows[k].note;
          same+=cur==ph.rows[i-2].note;
          mask|=1<<(cur-48); share+=cur==49;
          changed+=seed>1 && cur!=prev[i]; prev[i]=cur;
        }
        const int sounds=__builtin_popcount(mask);
        if (m==3) assert(sounds==(shape ? 3:2));
        ones+=sounds==1; used+=sounds;
      }
      printf("  %-9s prev %.2f%%, B %.2f%%, unique %.3f, only one %.2f%%, next seed %.2f%% different\n",
             names[m],25.*same/runs,25.*share/runs,double(used)/runs,100.*ones/runs,25.*changed/(runs-1));
    }
    Plan a;
    a.prepare(p,ph,all(),1);
    printf("Seed 1 at 03,07,11,15: ");
    for (int i:{2,6,10,14}) printf("%c",ph.rows[a.chosen.from[i]-1].note-48+'A');
    puts("");
  }
}
void exhaustive(Project& p) {
  auto& ph=p.phrases[0];
  unsigned long cases=0,extras=0;
  for (int bits=0;bits<256;++bits) {
    phraseClear(&ph); ph.length=8;
    for (int i=0;i<8;i++) if (bits>>i&1) hit(ph,i,48+i%3);
    const auto original=ph;
    for (int m=0;m<256;m++) {
      auto e=settings(7,1+bits*256+m);
      e.fill.range=StepMask(m);
      Plan a; a.prepare(p,ph,e.fill.range,e.seed);
      assert(a.repeat.count==a.chosen.count);
      for (int i=0;i<8;++i) {
        const int j=a.chosen.from[i]-1;
        assert(a.chosen.rank[i]==a.repeat.rank[i]);
        if (j<0) { assert(!a.repeat.from[i]); continue; }
        ++extras;
        assert(!(bits>>i&1) && (bits>>j&1) && j<8);
        for (int k=std::min(j,i);k<=std::max(j,i);++k) assert(e.fill.range.has(k));
        PhraseRow r{};
        assert(a.chosen.resolve(ph,e,i,96,r));
        assert(r.note==ph.rows[j].note && r.instrument==ph.rows[j].instrument);
        assert(r.volume>=15 && r.volume<=45);
        e.fill.ghost=0;
        assert(a.chosen.resolve(ph,e,i,96,r) && r.volume==100);
        e.fill.ghost=1;
      }
      for (int k=0;k<=a.chosen.count;k++) {
        e.fill.extra=k;
        unsigned active=0;
        for (int i=0;i<8;i++) {
          PhraseRow r{};
          if (a.chosen.resolve(ph,e,i,96,r)) active++;
        }
        assert(active==unsigned(k));
        assert(a.chosen.active(e,48)==a.chosen.active(e,144));
        assert(a.chosen.active(e,96)==a.chosen.active(e,288));
        e.frozen=1; e.frozenTick=96;
        assert(a.chosen.active(e,192)==k);
        e.bypass=1; assert(!a.chosen.active(e,96));
        e.frozen=e.bypass=0;
        ++cases;
      }
      assert(!memcmp(&ph,&original,sizeof(ph)));
    }
  }
  printf("65,536 rhythm/selection pairs, %lu count cases, %lu extras. Masks, progress, freeze time, bypass and source immutability OK.\n",cases,extras);
}

void fences(Project& p) {
  auto& ph=p.phrases[0];
  for (int type=0;type<10;++type) {
    phraseClear(&ph);hit(ph,0,49);hit(ph,8,50);
    auto& r=ph.rows[4];
    auto mask=all();
    switch (type) {
      case 0: r.volume=56; break;
      case 1: r.instrument=1; break;
      case 2: r.note=NOTE_OFF; break;
      case 3: r.note=55; break;
      case 4: r.timing=-2; break;
      case 5: r.swing=57; break;
      case 6: r.fx[0]={fxVOL,21}; break;
      case 7: r.noteEQ.gain[1]=1; break;
      case 8: r.dynamics.rest=1; break;
      case 9: hit(ph,4,50); mask^=StepMask::single(4); break;
    }
    Plan a; a.prepare(p,ph,mask,85);
    for (int i=1;i<4;i++) assert(a.chosen.from[i]==1);
    for (int i=4;i<8;i++) assert(!a.chosen.from[i]);
    for (int i=9;i<16;i++) assert(a.chosen.from[i]==9);
  }
  int cases=0;
  for (int n=1;n<=128;++n) {
    phraseClear(&ph); ph.length=n;
    for (int i=0;i<n;i+=5) hit(ph,i,48+i%3);
    for (int len=0;len<=n;++len) for (int carry=0;carry<=1;++carry) {
      ph.cycle=len; ph.continueCycle=carry;
      Plan a; a.prepare(p,ph,all(),123);
      for (int i=0;i<128;i++) {
        const int end=len ? len:n;
        if (i>=end) assert(!a.chosen.from[i]);
        else if (i%5) assert(a.chosen.from[i] && a.chosen.from[i]<=end);
      }
      ++cases;
    }
  }
  phraseClear(&ph); ph.length=128; hit(ph,0,48); hit(ph,127,49);
  Plan a; a.prepare(p,ph,all(),1);
  assert(a.chosen.from[63]==128 || a.chosen.from[64]==128);
  printf("10 barriers, %d length/Cycle/Continue configurations, source 128 OK.\n",cases);
}
using PCM=std::vector<float>;
PCM run(Engine& s,int block=117) {
  chipnomadInitChips(s.get(),8000,nullptr);
  assert(chipnomadQueuePlaybackStartSong(s.get(),0,0,1));
  PCM pcm(2*24000);
  for (int i=0;i<24000;i+=block) {
    const int n=std::min(block,24000-i);
    assert(chipnomadRender(s.get(),pcm.data()+2*i,n)==n);
  }
  for (float v:pcm) assert(std::isfinite(v));
  return pcm;
}
float signal(const PCM& a,int step) {
  float result=0;
  for (int i=0;i<160;i++) {
    float x=a[2*(step*1500+i)];
    if (std::abs(x)>std::abs(result)) result=x;
  }
  return result;
}
void inherit() {
  // Opposite polarities identify the instrument, irrespective of volume.
  auto test=[](int mode,bool instrument,bool volume) {
    auto s=fresh();
    auto& p=s->project;
    auto& ph=p.phrases[0];
    hit(ph,0,49,instrument ? 1:0,volume ? 40:100);
    hit(ph,4);
    ph.rows[8].note=48;
    auto e=settings(2); e.fill.low=e.fill.high=25;
    Plan a; a.prepare(p,ph,all(),1,Method::Balanced,mode==2);
    if (mode) {
      assert(a.chosen.from[6]==(mode==2 ? 5:1));
      ph=print(ph,a.chosen,e);
    }
    return signal(run(s),8);
  };
  for (bool instrument:{false,true}) {
    const auto base=test(0,instrument,!instrument);
    const auto unsafe=test(1,instrument,!instrument);
    const auto safe=test(2,instrument,!instrument);
    assert(base>.0001 && std::abs(safe-base)<.00001);
    if (instrument) assert(unsafe<-.0001);
    else assert(std::abs(unsafe/base-.40f)<.001f);
    printf("Inherited %s: signed signal ratio unguarded %.3f, guarded %.3f vs original\n",
           instrument ? "instrument":"level",unsafe/base,safe/base);
  }
}
void chops() {
  auto test=[](int block) {
    auto s=fresh();
    auto& p=s->project;
    auto& ph=p.phrases[0];
    auto& sample=p.instruments[0].chip.sample;
    sample.frameCount=8192;
    sample.slice=sampleEncodeSlice(sliceModeEqual,128);
    std::fill_n(sample.data,8192,0);
    std::fill_n(sample.data+127*64,64,2048);
    hit(ph,0,0);
    hit(ph,4,0);
    ph.rows[4].fx[2]={fxSLI,128};
    hit(ph,8,0);
    ph.rows[8].fx[0]={fxSLI,0};
    assert(identity(p,ph.rows[0])==identity(p,ph.rows[8]));
    assert(identity(p,ph.rows[0])!=identity(p,ph.rows[4]));
    auto e=settings(12); e.fill.low=e.fill.high=25;
    Plan a; a.prepare(p,ph,all(),1);
    auto copy=print(ph,a.chosen,e);
    int target=-1;
    for (int i=0;i<16;++i) if (a.chosen.from[i]==5) {
      assert(copy.rows[i].fx[2].command==fxSLI && copy.rows[i].fx[2].value==128);
      target=i;
    }
    assert(target>=0);
    ph=copy;
    auto pcm=run(s,block);
    assert(signal(pcm,4)>.0001f);
    assert(std::abs(signal(pcm,target)/signal(pcm,4)-.25f)<.001f);
    for (int i=0;i<16;++i) if (i!=4 && a.chosen.from[i]!=5) assert(std::abs(signal(pcm,i))<.00001f);
    return pcm;
  };
  const auto base=test(250);
  for (int block:{64,117,512}) assert(test(block)==base);
  puts("Only chop 128 contains data. Explicit SLI 128 and reset 0, 25% gain, blocks 64/117/250/512 match.");
}
void boundaryAndTail() {
  auto s=fresh();
  auto& ph=s->project.phrases[0];
  phraseClear(&ph);hit(ph,0,49,1,55);hit(ph,4,50);
  auto e=settings(14);
  Plan plan; plan.prepare(s->project,ph,all(),37);
  for (int i=5;i<16;++i) assert(plan.guarded[i] && plan.chosen.from[i]==5);
  auto original=ph;
  auto copy=print(ph,plan.chosen,e);
  assert(!memcmp(&ph,&original,sizeof(ph)));
  ph=copy;
  auto& p=s->project;
  p.chains[0].rows[1].phrase=1;
  phraseClear(&p.phrases[1]);p.phrases[1].rows[0].note=48;
  auto pcm=run(s);
  std::array<float,500> next;
  assert(chipnomadRender(s.get(),next.data(),250)==250);
  assert(*std::max_element(next.begin(),next.end())>.0001f);
  assert(std::abs(*std::max_element(next.begin(),next.end())-signal(pcm,4))<.00001f);
  auto tail=[](bool fill) {
    auto x=fresh();
    auto& p=x->project;
    p.instruments[0].chip.sample.frameCount=5500;
    auto& ph=p.phrases[0];hit(ph,0);hit(ph,4,48,1);hit(ph,8);hit(ph,12,48,1);
    auto e=settings(2);e.fill.ghost=0;
    Plan a; a.prepare(p,ph,all(),1);
    assert(a.chosen.from[2]==5);
    if (fill) ph=print(ph,a.chosen,e);
    return run(x)[2*(3000+700)];
  };
  auto dry=tail(false),filled=tail(true);
  assert(dry>.0001f && std::abs(filled)<.00001f);
  printf("Inherited note in next phrase OK. Tail after a short replacement: %.5f vs %.5f without Fill.\n",filled,dry);
}
void memory(Project& p) {
  auto& ph=p.phrases[0]; phraseClear(&ph);
  hit(ph,0);hit(ph,8,50);
  auto e=settings(14);
  e.select(0,true);e.select(8,true);e.memory=60;e.healing=2;
  Plan a; a.prepare(p,ph,all(),1);
  auto copy=print(ph,a.chosen,e);
  copy.evolve=e;
  static PhraseMemory mem;
  mem.begin();
  for (int t=0;t<2;++t) {
    for (int i=0;i<16;++i) if (a.chosen.from[i]) assert(!mem.listens(0,e,i));
    for (int turn=0;turn<4;++turn) mem.trigger(t,0,copy,0,0,turn*16);
  }
  mem.trigger(1,0,copy,0,0,64);
  float healed=mem.trigger(0,0,copy,0,0,80), steady=mem.trigger(1,0,copy,0,0,80);
  assert(std::abs(healed-.55f)<1e-5 && std::abs(steady-.40f)<1e-5);
  printf("Memory on selected sources, two independent tracks. After one missed turn %.2f vs steady %.2f.\n",healed,steady);
}
void persistence(Project& p) {
  auto& ph=p.phrases[0];
  phraseClear(&ph);
  hit(ph,0);hit(ph,4,50,1,86);hit(ph,8,49);hit(ph,12,53);
  auto& copy=p.phrases[1];
  auto s=fresh();
  for (int seed=1;seed<=24;++seed) {
    auto e=settings(seed%12+1,seed);
    e.fill.ghost=seed%2;
    Plan a; a.prepare(p,ph,all(),seed);
    copy=print(ph,a.chosen,e);
    const char* path="existing-study.cct";
    assert(projectSave(&p,path)==0 && projectLoad(&s->project,path)==0);
    for (int i=0;i<16;++i) {
      auto& written=copy.rows[i];
      auto& loaded=s->project.phrases[1].rows[i];
      assert(loaded.instrument==written.instrument && loaded.note==written.note);
      assert(loaded.volume==written.volume && loaded.trim()==written.trim());
    }
  }
  puts("24 static snapshots saved and reopened via real projectSave and projectLoad. No live Existing fields.");
}
// Compare the integrated source choice with the independent Preview 34 study.
void integrated(Project& p) {
  auto& ph=p.phrases[0];
  unsigned patterns=0,hits=0;
  auto check=[&](StepMask range,unsigned seed) {
    auto e=settings(127,seed);
    e.fill.range=range;
    Plan model; model.prepare(p,ph,range,e.seed);
    evolveFill::Plan plan;
    plan.prepareFor(p,ph,e);
    assert(plan.count==model.repeat.count);
    assert(!memcmp(plan.from,model.repeat.from,sizeof(plan.from)));
    e.fill.existing=1;
    plan.prepareFor(p,ph,e);
    assert(!memcmp(plan.rank,model.chosen.rank,sizeof(plan.rank)));
    assert(!memcmp(plan.from,model.chosen.from,sizeof(plan.from)));
    for (int i=0;i<ph.steps();++i) if (plan.from[i]) {
      PhraseRow r{};
      assert(plan.resolve(ph,e,i,96,r));
      const auto& src=ph.rows[model.chosen.from[i]-1];
      assert(r.note==src.note && r.instrument==src.instrument && r.dynamics.input==src.volume);
      assert(sliceFX(r)==sliceFX(src));
      ++hits;
    }
    ++patterns;
  };
  for (int bits=0;bits<256;++bits) {
    phraseClear(&ph); ph.length=8;
    for (int i=0;i<8;i++) if (bits>>i&1) hit(ph,i,48+i%3);
    for (int m=0;m<256;m++) check(StepMask(m),bits*256+m);
  }
  unsigned state=42;
  for (int t=0;t<4096;++t) {
    state=1664525u*state+1013904223u;
    layout(ph,state&0x7fffffffu);
    check(all(),t+1);
  }
  auto& s=p.instruments[0].chip.sample;
  s.frameCount=8192;
  s.slice=sampleEncodeSlice(sliceModeEqual,128);
  for (int n=1;n<=128;++n) {
    phraseClear(&ph);ph.length=n;
    StepMask range;
    for (int i=0;i<n;++i) {
      if (i%37!=13) range|=StepMask::single(i);
      if (i%17==0) {hit(ph,i,0);ph.rows[i].fx[1]={fxSLI,128};}
      else if (i%23==0) ph.rows[i].volume=43;
      else if (i%7==0) hit(ph,i,48+i%5,i%2,70+i%17);
    }
    for (int k=0;k<=n;++k) {
      ph.cycle=k;
      check(range,91*k+n);
    }
  }
  printf("Integrated and study choices match on %u configurations and %u borrowed hits.\n",patterns,hits);
}
}
int main(int argc,char** argv) {
  setbuf(stdout,nullptr);
  auto s=fresh();
  auto& p=s->project;
  if (argc>1 && !strcmp(argv[1],"--integrated")) {integrated(p); return 0;}
  if (argc>1 && !strcmp(argv[1],"--catalog")) {catalog(p); return 0;}
  compare(p); exhaustive(p); fences(p); inherit(); chops(); boundaryAndTail(); memory(p); persistence(p);
  puts("PASS. Preview 33 engine and offline study plans.");
}
