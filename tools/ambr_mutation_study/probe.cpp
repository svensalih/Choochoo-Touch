// Standalone host study for Preview 35, linked to the unchanged Preview 34 engine.
#include "chipnomad_lib.h"
#include "project_utils.h"
#include "phrase_memory.h"
#include "mutation.h"
#include <cstdio>
#include <cstring>
#include <memory>
#include <string>
#ifdef NDEBUG
#error Enable assertions for the Mutation study
#endif

namespace {
using namespace study35;
using Engine=std::unique_ptr<ChipNomadState,decltype(&chipnomadDestroy)>;
Engine fresh() {
  Engine s(chipnomadCreate(),chipnomadDestroy);
  auto& p=s->project;
  projectInitTouchSong(&p);
  p.tickRate=32;
  for (auto& row:p.song) for (auto& cell:row) cell=EMPTY_VALUE_16;
  for (int id=0;id<2;++id) {
    chainClear(&p.chains[id]);
    p.chains[id].rows[0].phrase=id;
    phraseClear(&p.phrases[id]);
    p.trackVolume[id]=100;
    auto& inst=p.instruments[id];
    getInstrumentFunctions(InstrumentType::Sample).init(&inst);
    inst.volume=160;
    auto& a=inst.chip.sample;
    a.channels=1; a.sampleRate=8000; a.frameCount=8192;
    a.attack=a.decay=a.release=0; a.sustain=255;
    a.slice=sampleEncodeSlice(sliceModeEqual,128);
    a.data=static_cast<int16_t*>(malloc(a.frameCount*sizeof(int16_t)));
    assert(a.data);
    for (unsigned j=0;j<a.frameCount;j++)
      a.data[j]=int16_t((id?-1:1)*(1024+256*(j/64%8)));
  }
  p.song[0][0]=0;
  return s;
}
void hit(Phrase& ph,int i,int note,int inst=0,int volume=100) {
  auto& row=ph.rows[i];
  row.note=note;row.instrument=inst;row.volume=volume;
  ph.evolve.select(i,true);
}
void pattern(Phrase& ph,int types=3,int seed=1) {
  phraseClear(&ph);ph.length=16;
  auto& e=ph.evolve;e.seed=seed;e.activity=50;e.duration=2;
  e.fill={StepMask(65535),4,0,15,45,1};
  for (int i=0;i<4;i++) hit(ph,i*4,i%types);
}
constexpr int gaps[]={2,6,10,14};
std::string read(const Phrase& ph,const Plan& plan,unsigned time,Controls c) {
  std::string out;
  for (int i:gaps) out+=char('A'+ph.rows[plan.at(ph.evolve,i,time,c)-1].note);
  return out;
}
void sequence(Project& p,bool catalog) {
  auto& ph=p.phrases[0];
  for (int types:{1,2,3,4}) {
    pattern(ph,types);auto& e=ph.evolve;
    Plan plan; plan.prepare(p,ph,e);
    assert(plan.eligible==(types==1?0:4));
    for (unsigned back:{0u,25u,50u,75u,100u}) for(unsigned hits:{1u,2u,3u,4u}) {
      auto prev=read(ph,plan,0,{});
      const auto base=prev;
      int changes=0,stays=0,home=0,away=0;
      for (unsigned w=1;w<=160;++w) {
        Controls c{hits,2,back};
        const unsigned time=96*(4+2*w);
        const auto now=read(ph,plan,time,c);
        if (catalog) printf("%d %u %u %u %s\n",types,hits,back,w,now.c_str());
        assert(read(ph,plan,time-1,c)==prev);
        assert(read(ph,plan,time,{0,2,back})==base);
        int delta=0;
        for (int i=0;i<4;++i) {
          delta+=now[i]!=prev[i];home+=now[i]==base[i];away+=now[i]!=base[i];
          if (types>=2 && back==100 && hits==1 && w%8==0) assert(now[i]==base[i]);
        }
        assert(delta<=int(hits));
        if (types>=3) assert(delta==int(hits));
        if (types==2) assert(delta==int(hits));
        changes+=delta;stays+=delta==0;
        if (!catalog && types==3 && back==50 && hits==1 && w<=8)
          printf("Bar %2u | 03/07/11/15 = %s | changed %d\n",5+2*w,now.c_str(),delta);
        prev=now;
      }
      if (!catalog && hits==1 && (types==3 || !back))
        printf("Sounds %d Return %3u | %3d changes, %3d unchanged windows, %3d/640 slots at origin\n",
               types,back,changes,stays,home);
      assert(home+away==640);
    }
  }
}
void compare(Project& p) {
  auto& ph=p.phrases[0];
  int same=0,delta=0,all=0;
  pattern(ph);
  Plan plan;plan.prepare(p,ph,ph.evolve);
  auto prev=read(ph,plan,0,{});
  assert(prev=="BCAB");
  for (unsigned seed=2;seed<=4097;++seed) {
    auto e=ph.evolve;
    e.seed=seed;
    evolveFill::Plan shuffled;shuffled.prepareFor(p,ph,e);
    std::string s;int d=0;
    for (int i:gaps) s+=char('A'+ph.rows[shuffled.from[i]-1].note);
    for (int i=0;i<4;++i) d+=prev[i]!=s[i];
    delta+=d;same+=d==0;all+=d==4;prev=s;
  }
  printf("New Existing seed each time (4096) | mean %.3f changed, unchanged %d, all four %d\n",
         delta/4096.,same,all);
  for (int types:{2,3,4}) for(bool rotate:{false,true}) {
    unsigned stalled=0,allSame=0,total=0;
    for(int seed=1;seed<=128;++seed) {
      pattern(ph,types,seed);
      plan.prepare(p,ph,ph.evolve,rotate);
      for (unsigned back:{0u,25u,50u,75u,100u}) {
        auto last=read(ph,plan,0,{});
        for(unsigned n=1;n<=64;++n) {
          std::string now;
          for(int i:gaps) now+=char('A'+ph.rows[plan.at(ph.evolve,i,384+192*n,{1,2,back},rotate)-1].note);
          allSame+=now.find_first_not_of(now[0])==std::string::npos;
          stalled+=now==last;
          last=now;++total;
        }
      }
    }
    printf("%d sounds | %s | unchanged %u/%u, four identical %u/%u\n",
      types,rotate?"circular":"independent",stalled,total,allSame,total);
  }
  pattern(ph); plan.prepare(p,ph,ph.evolve);
  auto& e=ph.evolve;
  e.recovery=3;
  for (auto speed:{1,2,4,8}) {
    int hidden=0;
    for (unsigned w=1;w<=32;++w) {
      auto t=96*(4+w*speed);
      for (int i:gaps) if (plan.at(e,i,t,{1,unsigned(speed),50})!=plan.at(e,i,t-1,{1,unsigned(speed),50}))
        hidden+=plan.baseline.active(e,t)<plan.baseline.rank[i];
    }
    printf("4 bars up + 4 recovery | Every %d bars | %d/32 changes hidden at the boundary\n",speed,hidden);
  }
  // With the older, hybrid idea, rests also change the written accents.
  // Show the actual incompatibility between Thin and Fill in the current engine.
  assert(evolveRestingAt(4,e,evolveRise(e))==0);
  e.fill={};
  assert(evolveRestingAt(4,e,evolveRise(e))==2);
  printf("Activity 50%% at peak | Fill suppresses Thin: 0 resting written hits vs 2 without Fill\n");
}
void clocks() {
  auto s=fresh();
  auto& p=s->project;
  p.song[0][1]=1;
  for (int t:{0,1}) pattern(p.phrases[t]);
  for (int i=0;i<8;i++) {
    p.chains[0].rows[i].phrase=0;
    p.chains[1].rows[i].phrase=i%2;
  }
  chipnomadInitChips(s.get(),8000,nullptr);
  auto start=[&] { assert(chipnomadQueuePlaybackStartSong(s.get(),0,0,1)); };
  auto ticks=[&](int n){
    std::array<float,500> buffer;
    while(n--) assert(chipnomadRender(s.get(),buffer.data(),250)==250);
  };
  start();ticks(1);
  for(unsigned bar=0;bar<=16;++bar) {
    if (bar) ticks(96);
    auto r=chipnomadGetPlaybackStatus(s.get())->evolve;
    if(bar%4==0) printf("Real transport bar %2u | T1 phrase 0 tick %u | T2 phrase 0 tick %u\n",bar+1,r[0].ticks,r[1].ticks);
    assert(r[0].phrasePlusOne==1 && r[0].ticks==96*bar);
    assert(r[1].phrasePlusOne==1+bar%2 && r[1].ticks==96*(bar/2));
  }
  chipnomadQueuePlaybackStop(s.get());start();ticks(1);
  assert(!chipnomadGetPlaybackStatus(s.get())->evolve[0].ticks);
  puts("Stop/Play restarts at tick 0.");
}
void boundaries(Project& p) {
  auto& ph=p.phrases[0];
  unsigned patterns=0,probes=0,maxSize=0;
  for (int n=1;n<=128;++n) {
    phraseClear(&ph);ph.length=n;
    auto& e=ph.evolve;e.seed=35;e.activity=50;
    e.fill={StepMask{},127,1,15,45,1};
    for (int i=0;i<n;++i) {
      if (i%43!=19) e.fill.range|=StepMask::single(i);
      if (i%23==0) {hit(ph,i,0);ph.rows[i].fx[1]={fxSLI,128};}
      else if (i%13==0) ph.rows[i].volume=43;
      else if (i%4==0) hit(ph,i,45+i%5,(i/4)%2,70+i%17);
    }
    for (int cut=0;cut<=n;++cut) {
      ph.cycle=cut;
      Plan a;a.prepare(p,ph,e);
      maxSize=std::max<unsigned>(maxSize,a.donors.size());
      const int end=cut?cut:n;
      for (int i=0;i<n;++i) if(a.baseline.from[i]) {
        const auto& original=ph.rows[a.baseline.from[i]-1];
        int next=i+1;
        while (next<end && evolveFill::blank(ph.rows[next])) ++next;
        for (auto v:{0u,288u,480u,672u,40000u,UINT32_MAX}) {
          const auto j=a.at(e,i,v,{3,2,50})-1;
          assert(j>=0 && j<end && e.fill.range.has(j));
          assert(evolveFill::usable(p,ph.rows[j]));
          for(int k=std::min(j,i);k<=std::max(j,i);++k)
            assert(e.fill.range.has(k) && (evolveFill::blank(ph.rows[k]) || evolveFill::usable(p,ph.rows[k])));
          if(next==end || !evolveFill::usable(p,ph.rows[next])) {
            auto& src=ph.rows[j];
            assert(src.instrument==original.instrument && src.volume==original.volume &&
                   sliceFX(src)==sliceFX(original));
          }
          ++probes;
        }
      }
      ++patterns;
    }
  }
  printf("Length/Cycle 1..128 | %u configurations, %u guarded lookups, max donor list in test %u bytes\n",patterns,probes,maxSize);
  phraseClear(&ph);ph.length=128;auto& e=ph.evolve;
  e.seed=99;e.activity=1;e.fill={StepMask{},127,0,15,45,1};
  for (int i=0;i<128;++i) {
    e.fill.range|=StepMask::single(i);
    if(i%2==1)hit(ph,i,i/2);
  }
  Plan a;a.prepare(p,ph,e);
  assert(a.donors.size()==63*63 && a.eligible==63);
  assert(std::find(a.donors.begin(),a.donors.end(),128)!=a.donors.end());
  printf("Dense 128-step phrase | metadata %zu B, donors %zu B, row 128 reachable.\n",
         sizeof(Plan)-sizeof(evolveFill::Plan),a.donors.size());
}
void inheritance() {
  auto s=fresh();
  auto& p=s->project;
  auto& ph=p.phrases[0];
  pattern(ph);auto& e=ph.evolve;
  e.fill.ghost=1;e.fill.low=e.fill.high=25;
  e.memory=60;e.healing=2;
  static PhraseMemory mem;
  mem.begin();
  for (int i:gaps) assert(!mem.listens(0,e,i));
  for (int t:{0,1}) for(int turn=0;turn<4;++turn) mem.trigger(t,0,ph,0,0,turn*16);
  mem.trigger(1,0,ph,0,0,64);
  const float healed=mem.trigger(0,0,ph,0,0,80),steady=mem.trigger(1,0,ph,0,0,80);
  assert(std::abs(healed-.55f)<1e-5 && std::abs(steady-.40f)<1e-5);
  printf("Memory on source rows only | healed %.2f vs steady %.2f\n",healed,steady);
  e.memory=0;e.healing=0;
  auto source=ph;
  Plan plan; plan.prepare(p,ph,e);
  int mismatches=0;
  for(unsigned w=0;w<32;++w) {
    auto freeze=e;
    freeze.frozen=1;freeze.frozenTick=384+w*192;
    auto snap=plan.snapshot(freeze,0,{});
    auto live=plan.snapshot(e,freeze.frozenTick,{});
    assert(!memcmp(snap.from,live.from,sizeof(live.from)));
    Phrase print{};
    assert(renderFrozenPhrase(p,0,freeze,print));
    for (int i:gaps) {
      PhraseRow out{};
      assert(snap.resolve(ph,freeze,i,0,out));
      assert(out.volume==25);
      mismatches+=out.note!=print.rows[i].note;
      print.rows[i]=out;
    }
    p.phrases[1]=print;
    const char* path="study-copy.cct";
    assert(!projectSave(&p,path));
    assert(!projectLoad(&s->project,path));
    for (int i:gaps) {
      const auto& r=s->project.phrases[1].rows[i];
      assert(r.note==print.rows[i].note && r.dynamics.gain==print.rows[i].dynamics.gain);
    }
    assert(ph.rows[2].note==source.rows[2].note);
  }
  assert(mismatches);
  printf("32 frozen instants | stock print disagrees on %d/128 donors, offline substituted static copies round-trip OK.\n",mismatches);
}
std::vector<float> audio(int block,bool direct,bool before) {
  auto s=fresh();
  auto& p=s->project;auto& ph=p.phrases[0];
  pattern(ph);
  ph.rows[8].note=0;ph.rows[8].fx[1]={fxSLI,128};
  auto& a=p.instruments[0].chip.sample;
  std::fill_n(a.data,8192,0);
  std::fill_n(a.data+127*64,64,2048);
  auto& e=ph.evolve;
  e.fill.ghost=1;e.fill.low=e.fill.high=25;
  Plan plan;plan.prepare(p,ph,e);
  auto snap=plan.snapshot(e,before?575:576,{});
  Phrase copy=ph;copy.evolve={};
  if(direct) {
    copy.rows[2]=ph.rows[8];
    copy.rows[2].volume=25;
  } else {
    for(int i:gaps) assert(snap.resolve(ph,e,i,576,copy.rows[i]));
    assert((sliceFX(copy.rows[2])==128)==!before);
  }
  ph=copy;
  chipnomadInitChips(s.get(),8000,nullptr);
  assert(chipnomadQueuePlaybackStartSong(s.get(),0,0,1));
  std::vector<float> pcm(2*6000);
  for(int i=0;i<6000;i+=block) {
    int frames=std::min(block,6000-i);
    assert(chipnomadRender(s.get(),pcm.data()+2*i,frames)==frames);
  }
  return pcm;
}
void render() {
  auto ref=audio(250,true,false);
  auto silent=audio(250,false,true);
  assert(*std::max_element(ref.begin(),ref.end())>.0001f);
  assert(*std::max_element(silent.begin(),silent.end())<.00001f);
  auto pcm=audio(250,false,false);
  float delta=0.f;
  for (size_t j=0;j<pcm.size();j++) delta=std::max(delta,std::abs(pcm[j]-ref[j]));
  const auto peak=*std::max_element(ref.begin(),ref.end());
  printf("Max relative delta vs volume 25: %.8f, expected Q16 factor %.8f\n",delta/peak,4*16384/65535.f);
  assert(delta/peak < .00002f);
  for (int b:{64,117,250,512}) assert(audio(b,false,false)==pcm);
  puts("Static chop 128 at 25% | identical host PCM at blocks 64/117/250/512.");
}
// Compare the integrated source lookup, freeze and Ghost Notes with the
// isolated model. Deliberately use the same nominal tick more than once.
void integrated(Project& p) {
  auto& ph=p.phrases[0];
  unsigned patterns=0,checked=0;
  auto verify=[&](Controls c) {
    auto e=ph.evolve;
    Plan model;
    model.prepare(p,ph,e);
    e.fill.mutation=uint8_t(c.hits);
    e.fill.every=uint8_t(c.bars);
    e.fill.returnPercent=uint8_t(c.back);
    evolveFill::Plan app;
    app.prepareFor(p,ph,e);
    assert(app.eligible==model.eligible);
    assert(app.alternatives.size()==model.donors.size());
    assert(!memcmp(app.from,model.baseline.from,sizeof(app.from)));
    assert(!memcmp(app.rank,model.baseline.rank,sizeof(app.rank)));
    const unsigned start=evolveRise(e),dt=96*c.bars;
    const unsigned times[]={0,start,start+dt-1,start+dt,start+dt*2,
                            start+dt*16,UINT32_MAX,start+dt*3,start+dt};
    for (auto t:times) {
      auto held=e;
      held.frozen=1;held.frozenTick=t;
      auto snapshot=model.snapshot(e,t,c);
      for (int i=0;i<ph.steps();++i) if(app.rank[i]) {
        assert(app.sourceAt(e,i,t)==snapshot.from[i]);
        assert(app.sourceAt(held,i,0)==snapshot.from[i]);
        PhraseRow actual{},expected{};
        const bool got=app.resolve(ph,e,i,t,actual);
        const bool want=snapshot.resolve(ph,e,i,t,expected);
        assert(got==want);
        if (got) {
          assert(actual.note==expected.note && actual.instrument==expected.instrument);
          assert(actual.volume==expected.volume && actual.dynamics.input==expected.dynamics.input);
          assert(actual.dynamics.gain==expected.dynamics.gain && sliceFX(actual)==sliceFX(expected));
        }
        ++checked;
      }
    }
    ++patterns;
  };
  for(int types:{1,2,3,4}) for(int seed=1;seed<=32;seed++) {
    pattern(ph,types,seed);
    for(unsigned hits:{1u,2u,3u,4u}) for(unsigned every:{1u,2u,4u,8u})
      for(unsigned back:{0u,25u,50u,75u,100u}) verify({hits,every,back});
  }
  for(int n=1;n<=128;++n) {
    phraseClear(&ph);ph.length=n;
    auto& e=ph.evolve;e.seed=35;e.activity=50;
    e.fill={StepMask{},127,1,15,45,1};
    for(int i=0;i<n;++i) {
      if(i%43!=19) e.fill.range|=StepMask::single(i);
      if(i%23==0) {hit(ph,i,0);ph.rows[i].fx[1]={fxSLI,128};}
      else if(i%13==0) ph.rows[i].volume=43;
      else if(i%4==0) hit(ph,i,45+i%5,(i/4)%2,70+i%17);
    }
    for(int cut=0;cut<=n;++cut) {
      ph.cycle=cut;
      e.recovery=cut%5;
      verify({3,2,50});
    }
  }
  printf("Integrated and study Mutation choices match on %u configurations, %u gap checks.\n",patterns,checked);
}
}
int main(int argc,char** argv) {
  setbuf(stdout,nullptr);
  auto s=fresh();auto& p=s->project;
  if(argc>1 && !strcmp(argv[1],"--integrated")) {integrated(p);return 0;}
  if(argc>1 && !strcmp(argv[1],"--catalog")) {sequence(p,true);return 0;}
  sequence(p,false);compare(p);clocks();boundaries(p);inheritance();render();
}
