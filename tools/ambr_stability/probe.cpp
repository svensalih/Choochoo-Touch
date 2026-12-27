// Linux host audit. Feed the real render path constant numeric test data.
// No audio device, file export, musical material or changes to the engine.
#include "chipnomad_lib.h"
#include "project_utils.h"
#include "synth/sample_age.h"
#include "touch_note.h"
#include "phrase_evolve.h"
#include "phrase_memory.h"
#include "synth/sample_voice.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <fstream>
#include <iterator>
#include <memory>
#include <string>
#include <new>
#include <unistd.h>
#include <sys/resource.h>
#include <vector>

// Count calls made by linked objects on this thread during render. This
// does not intercept hidden libc calls or custom/aligned allocators.
static thread_local bool counting;
static thread_local long allocations, frees;
extern "C" {
void* __real_malloc(size_t);
void* __real_calloc(size_t,size_t);
void* __real_realloc(void*,size_t);
void __real_free(void*);
void* __wrap_malloc(size_t n) {
  if (counting) ++allocations;
  return __real_malloc(n);
}
void* __wrap_calloc(size_t n,size_t size) {
  if (counting) ++allocations;
  return __real_calloc(n,size);
}
void* __wrap_realloc(void* ptr,size_t n) {
  if (counting) ++allocations;
  return __real_realloc(ptr,n);
}
void __wrap_free(void* ptr) {
  if (counting && ptr) ++frees;
  __real_free(ptr);
}
}
void* operator new(size_t n) {
  if (auto* p=__wrap_malloc(n ? n:1)) return p;
  throw std::bad_alloc();
}
void* operator new[](size_t n) { return ::operator new(n); }
void operator delete(void* p) noexcept { __wrap_free(p); }
void operator delete(void* p,size_t) noexcept { __wrap_free(p); }
void operator delete[](void* p) noexcept { __wrap_free(p); }
void operator delete[](void* p,size_t) noexcept { __wrap_free(p); }

namespace {
void require(bool ok,const char* why) {
  if (!ok) {
    std::fprintf(stderr,"FAIL %s\n",why);
    std::exit(1);
  }
}
double now(clockid_t timer) {
  timespec ts{};
  require(clock_gettime(timer,&ts)==0,"clock_gettime");
  return ts.tv_sec*1e6+ts.tv_nsec/1000.;
}
long rssKiB() {
  FILE* f=std::fopen("/proc/self/statm","r");
  long pages=0;
  require(f && std::fscanf(f,"%*d %ld",&pages)==1,"read RSS");
  std::fclose(f);
  return pages*sysconf(_SC_PAGESIZE)/1024;
}

enum class Edge { None, Low, High, Back, Outside, Clear, Dense };
enum Mode { Cycle=1, Drift=2, Age=4, Evolve=8, Mix=15, Live=31 };
struct Fixture {
  std::unique_ptr<ChipNomadState,decltype(&chipnomadDestroy)> s{chipnomadCreate(),chipnomadDestroy};
  Project& p=s->project;
  int hz, bpm, mode;
  const bool withPitch;

  Fixture(int rate,int tempo,int flags,Edge edge=Edge::None,bool pitch=true,bool memory=false)
      :hz(rate),bpm(tempo),mode(flags),withPitch(pitch) {
    projectFree(&p);
    projectInitTouchSong(&p);
    p.tickRate=bpm*.4f;
    p.tracksCount=8;
    for (auto& row:p.song) for (auto& cell:row) cell=EMPTY_VALUE_16;
    constexpr int lengths[]={16,31,64,128,15,32,63,16};
    constexpr int periods[]={5,7,9,13,3,11,17,12};
    for (int t=0;t<8;++t) {
      p.song[0][t]=t;
      chainClear(&p.chains[t]);
      p.chains[t].rows[0].phrase=p.chains[t].rows[1].phrase=t;
      auto& ph=p.phrases[t];
      phraseClear(&ph);
      ph.length=edge==Edge::Dense ? 128:lengths[t];
      if (mode&Cycle) {
        ph.cycle=edge==Edge::Dense ? 128:periods[t];
        ph.continueCycle=true;
      }
      p.trackVolume[t]=100;
      auto& inst=p.instruments[t];
      getInstrumentFunctions(InstrumentType::Sample).init(&inst);
      inst.volume=160;
      auto& a=inst.chip.sample;
      a.channels=2;
      a.sampleRate=hz;
      a.speedPercent=100;
      a.start=0;
      a.end=a.sustain=255;
      a.attack=a.decay=a.release=0;
      a.frameCount=(t%2 ? 8:1)*hz/2;
      const auto count=a.frameCount*a.channels;
      a.data=static_cast<int16_t*>(std::malloc(count*sizeof(int16_t)));
      require(a.data,"sample storage");
      std::fill_n(a.data,count,1024);
      if (t%2) sampleSliceInitEven(&a,sliceModeLazy,8);
      if (mode&Age) {
        a.age={80,2,0,uint8_t(t%2),2,3};
        a.ageMix={{75,60,35,60}};
      }
      if (mode&Evolve) {
        auto& e=ph.evolve;
        e.velocity=75;
        if (memory) { e.memory=60; e.healing=2; }
        if (withPitch && (edge==Edge::None || edge==Edge::Dense)) {
          e.pitchCents=700;
          e.pitchDirection=t%3;
          e.semitones=t%2;
        }
        e.timing=20;
        e.activity=t<2 ? 0:40;
        e.activityMode=t<2 ? 0:1;
        e.duration=2;
        e.recovery=3;
        e.seed=t+1;
      }
      for (int i=0;i<ph.steps();++i) {
        auto& r=ph.rows[i];
        r.instrument=t;
        r.note=48;
        r.volume=100;
        if (mode&Evolve) ph.evolve.select(i,true);
      }
    }
    if (mode&Drift) {
      using D=DriftSettings;
      auto& g=p.grooveSettings;
      g.drift[0]={17,1,0,D::Behind,0,D::Bounce};
      g.links[1]={1,100};
      g.drift[2]={14,1,0,D::Ahead,0,D::Return};
      g.drift[3]={12,0,35};
      g.drift[4]={1,1,0,D::Behind,0,D::Bounce,D::FullCycle,D::Bar,8};
      g.links[5]={5,-50};
      g.drift[6]={90,2,0,D::Pendulum};
      g.drift[7]={35,1,0,D::Behind,0,D::Hold};
      for (const auto& d:g.drift) require(d.valid(),"Drift setting");
    }
    if (edge!=Edge::None && edge!=Edge::Dense) {
      auto& g=p.grooveSettings;
      g.drift[1]=g.drift[0];
      g.drift[0]={};
      g.links[1]={};
      g.links[0]={2,100};
      auto& sample=p.instruments[1].chip.sample;
      require(sampleSliceInitEven(&sample,sliceModeLazy,128)==128,"128 chops");
      auto& row=p.phrases[1].rows[edge==Edge::Outside ? 7:0];
      const int length=p.pitchTable.length;
      require(length==108,"standard pitch table");
      if (edge!=Edge::Low) require(touch::writeChop(row,127,1,length),"chop 128");
      if (edge==Edge::Low || edge==Edge::Back || edge==Edge::Clear)
        require(touch::writeChop(row,107,1,length),"chop 108");
      // Same empty FX cell written by Clear FX. No preceding active SLI.
      if (edge==Edge::Clear) row.fx[0]={FX_ID_EMPTY,0};
    }
    chipnomadInitChips(s.get(),hz,nullptr);
    require(chipnomadQueuePlaybackStartSong(s.get(),0,0,1),"start");
  }
  void edit(int second) {
    if (mode!=Live || !second) return;
    if (second%8==0) {
      require(chipnomadQueueProjectRefresh(s.get()),"cancel");
    } else {
      auto draft=p.phrases[1];
      draft.evolve.startMs=(second%5+1)*10;
      if (draft.evolve.memory) {
        draft.evolve.memory=1+second%EvolveSettings::maxMemory;
        draft.evolve.healing=second%5;
      }
      if (withPitch) draft.evolve.pitchCents=(1+second%12)*100;
      require(chipnomadQueueRhythmPreview(s.get(),1,draft,p.grooveSettings),"preview");
    }
  }
  void render(float* dst,int frames) {
    counting=true;
    const auto n=chipnomadRender(s.get(),dst,frames);
    counting=false;
    require(n==frames,"partial render");
  }
};

struct Stats {
  float peak=0,jump=0,prev[2]{};
  long silent=0,run=0;
  unsigned ages=0,evolves=0,start=0,remembered=0;
  void check(const float* data,int n) {
    for (int i=0;i<2*n;i+=2) {
      for (int c=0;c<2;++c) {
        const float x=data[i+c];
        require(std::isfinite(x),"non-finite sample");
        peak=std::max(peak,std::abs(x));
        jump=std::max(jump,std::abs(x-prev[c]));
        prev[c]=x;
      }
      run=(data[i]==0 && data[i+1]==0) ? run+1:0;
      silent=std::max(silent,run);
    }
  }
  void inspect(Fixture& f) {
    const auto& status=*chipnomadGetPlaybackStatus(f.s.get());
    require(status.transportPlaying,"transport stopped");
    for (int t=0;t<8;++t) {
      require(status.tracks[t].mode!=PlaybackMode::stopped,"silent track");
      if (status.lastAge[t].percent) ages|=1u<<t;
      if (status.evolve[t].ticks) evolves|=1u<<t;
      if (status.evolve[t].memoryRow && status.evolve[t].memoryLevel<100) remembered|=1u<<t;
    }
    start=std::max(start,unsigned(status.evolve[1].lastStartPlusOne));
  }
};
constexpr int warmup=4;
long clockError(int hz,int bpm,long ticks);
void measure(int hz,int bpm,int mode,int block,int seconds,bool pitch=true,bool memory=false) {
  Fixture f(hz,bpm,mode,Edge::None,pitch,memory);
  float out[2048]{};
  Stats stats;
  const double budget=block*1e6/hz;
  std::vector<double> times(size_t(seconds)*(hz/block+1));
  size_t used=0;
  double cpu=0,maxCpu=0,first=0;
  int late=0,cpuLate=0;
  // Track the callback that consumes the queued draft or cancel at a tick.
  std::array<std::vector<double>,3> events;
  if (mode==Live) {
    // Fault in reporting storage before measuring RSS.
    events[0].resize(times.size());
    events[0].clear();
    for (int k:{1,2}) events[k].reserve(seconds);
  }
  long rss0=0,rssMax=0,coldAlloc=0,coldFree=0;
  allocations=frees=0;
  for (int sec=0;sec<seconds+warmup;++sec) {
    f.edit(sec);
    int event=(mode==Live && sec) ? (sec%8 ? 1:2):0;
    if (sec==warmup) {
      coldAlloc=allocations; coldFree=frees;
      allocations=frees=0;
      rss0=rssMax=rssKiB();
    }
    for (int pos=0;pos<hz;pos+=block) {
      const int frames=std::min(block,hz-pos);
      const auto tick=f.s->linkPhaseTicks;
      const auto before=now(CLOCK_THREAD_CPUTIME_ID);
      const auto wall=now(CLOCK_MONOTONIC);
      f.render(out,frames);
      const auto duration=now(CLOCK_MONOTONIC)-wall;
      const auto cost=now(CLOCK_THREAD_CPUTIME_ID)-before;
      int applied=0;
      if (event && tick!=f.s->linkPhaseTicks) {
        applied=event;
        event=0;
      }
      if (!pos && !sec) first=duration;
      if (sec>=warmup) {
        cpu+=cost;
        if (frames==block) {
          times[used++]=duration;
          if (mode==Live) events[applied].push_back(cost);
          maxCpu=std::max(maxCpu,cost);
          late+=duration>budget;
          cpuLate+=cost>budget;
        }
      }
      stats.check(out,frames);
    }
    stats.inspect(f);
    if (sec>=warmup) rssMax=std::max(rssMax,rssKiB());
  }
  std::sort(times.begin(),times.begin()+used);
  const auto ticks=f.s->linkPhaseTicks+1;
  const long actual=long(hz)*(seconds+warmup)+int(f.s->frameSampleCounter);
  const long expected=ticks*hz*5/(bpm*2);
  require(actual-expected==clockError(hz,bpm,ticks),"tick prediction");
  require(f.p.phrases[1].evolve.startMs==0,"draft leaked to project");
  std::printf("mode=%d hz=%d bpm=%d block=%d sec=%d calls=%zu cpu=%.3f%% first_us=%.1f p50=%.1f p99=%.1f max=%.1f cpuMax=%.1f budget=%.1f late=%d cpuLate=%d rssKiB=%ld/%ld/%ld cold=%ld/%ld steady=%ld/%ld peak=%.6f jump=%.6f zero=%ld ticks=%llu delta=%ld age=%02x evolve=%02x start=%u\n",
    mode,hz,bpm,block,seconds,used,cpu/(seconds*10000.),first,times[used/2],times[used*99/100],
    times[used-1],maxCpu,budget,late,cpuLate,rss0,rssMax,rssKiB(),coldAlloc,coldFree,allocations,frees,
    stats.peak,stats.jump,stats.silent,(unsigned long long)ticks,actual-expected,stats.ages,stats.evolves,stats.start);
  if (mode==Live) for (int k=0;k<3;++k) {
    auto& e=events[k];
    std::sort(e.begin(),e.end());
    if (!e.empty()) std::printf("  %s n=%zu cpu_us p50=%.1f p99=%.1f max=%.1f late=%ld\n",
      k==2 ? "refresh":k==1 ? "draft":"regular",e.size(),e[e.size()/2],e[e.size()*99/100],
      e.back(),long(e.end()-std::upper_bound(e.begin(),e.end(),budget)));
  }
  if (memory) {
    require(stats.remembered==255,"Memory coverage");
    require(!coldAlloc && !coldFree && !allocations && !frees,"Memory allocation in render");
    require(f.p.phrases[1].evolve.memory==60 && f.p.phrases[1].evolve.healing==2,"Memory draft leak");
  }
  require(!(mode&Age) || stats.ages==255,"Age coverage");
  require(!(mode&Evolve) || stats.evolves==255,"Evolve coverage");
  require(mode!=Live || stats.start>1,"Sample Start coverage");
}

// Compare both channels at identical frame indices without storing a take.
bool compare(int hz,int bpm,int mode,int seconds,bool memory=false) {
  Fixture a(hz,bpm,mode,Edge::None,true,memory),b(hz,bpm,mode,Edge::None,true,memory);
  std::vector<float> x(2*hz),y(2*hz);
  constexpr int blocks[]={117,512,128,1024,65,257};
  long changed=0,first=-1,phaseErrors=0;
  float maxDelta=0;
  int i=0;
  for (int sec=0;sec<seconds;++sec) {
    a.edit(sec); b.edit(sec);
    for (int pos=0;pos<hz;pos+=256) a.render(x.data()+2*pos,std::min(256,hz-pos));
    for (int pos=0;pos<hz;) {
      const auto n=std::min(blocks[i++%6],hz-pos);
      b.render(y.data()+2*pos,n);
      pos+=n;
    }
    for (int j=0;j<hz*2;++j) {
      require(std::isfinite(x[j]) && std::isfinite(y[j]),"non-finite comparison");
      if (x[j]!=y[j]) {
        ++changed;
        if (first<0) first=sec*hz+j/2;
        maxDelta=std::max(maxDelta,std::abs(x[j]-y[j]));
      }
    }
    auto& left=*chipnomadGetPlaybackStatus(a.s.get());
    auto& right=*chipnomadGetPlaybackStatus(b.s.get());
    phaseErrors+=left.linkPhaseTicks!=right.linkPhaseTicks;
    for (int t=0;t<8;++t) {
      phaseErrors+=left.evolve[t].ticks!=right.evolve[t].ticks ||
        left.tracks[t].liveStep!=right.tracks[t].liveStep ||
        left.lastAge[t].wear!=right.lastAge[t].wear ||
        left.evolve[t].memoryRow!=right.evolve[t].memoryRow ||
        left.evolve[t].memoryLevel!=right.evolve[t].memoryLevel ||
        std::memcmp(left.evolve[t].memoryLoad,right.evolve[t].memoryLoad,PHRASE_STEPS) ||
        left.evolve[t].lastStartPlusOne!=right.evolve[t].lastStartPlusOne;
    }
  }
  std::printf("compare mode=%d hz=%d seconds=%d changed=%ld/%d first=%ld maxDelta=%.9g stateMismatch=%ld\n",
    mode,hz,seconds,changed,seconds*hz*2,first,maxDelta,phaseErrors);
  return phaseErrors==0 && changed==0;
}

// Accelerate the clock only. The first calculation reproduces the engine's
// float tick length and retained fraction, the second is rational reference.
long clockError(int hz,int bpm,long ticks) {
  const float period=hz/(bpm*.4f);
  float carry=0;
  long frames=0;
  for (long i=0;i<ticks;++i) {
    carry+=period;
    frames+=int(carry);
    carry-=int(carry);
  }
  return frames-ticks*hz*5/(bpm*2);
}
void clockStudy() {
  for (int hz:{44100,48000}) for (int bpm:{80,120,123,127}) {
    const auto ticks=24L*bpm*60;
    std::printf("clock model hz=%d bpm=%d frames_1h=%ld frames_8h=%ld\n",
      hz,bpm,clockError(hz,bpm,ticks),clockError(hz,bpm,ticks*8));
  }
  constexpr int wrap=1<<24;
  for (int elapsed:{96,wrap-2,wrap-1,wrap,wrap+96}) {
    auto mem=std::make_unique<SampleAgeMemory>();
    mem->begin();
    mem->hit(0,0,0,100,0,0,1000);
    for (int tick=0;tick<elapsed;++tick) mem->advance();
    const float prior=mem->hit(0,0,0,100,0,0,1000);
    if (elapsed>=wrap-2) require(prior==0.f,"recovered wear returned");
    std::printf("Age Hits elapsedTicks=%d priorWear=%.7f\n",elapsed,prior);
  }
}
// Save into the disposable working directory only. Check the real CCT
// writer before, during and after a draft and load the saved controls.
void projectStudy() {
  Fixture f(48000,123,Live);
  auto save=[&](const char* path) {
    require(projectSave(&f.p,path)==0,"CCT write");
    std::ifstream in(path,std::ios::binary);
    std::string bytes(std::istreambuf_iterator<char>(in),{});
    require(!bytes.empty(),"CCT bytes");
    return bytes;
  };
  auto advance=[&] {
    float out[512];
    for (int i=0;i<384;++i) f.render(out,256);
  };
  const auto original=save("before.cct");
  advance();
  f.edit(2);
  advance();
  require(chipnomadGetPlaybackStatus(f.s.get())->evolve[1].lastStartPlusOne>1,"preview applied");
  require(save("preview.cct")==original,"audition affected CCT");
  f.edit(8);
  advance();
  require(!f.s->audioProject.phrases[1].evolve.startMs,"cancelled audition");
  require(save("after.cct")==original,"cancel affected CCT");
  std::unique_ptr<ChipNomadState,decltype(&chipnomadDestroy)> copy{chipnomadCreate(),chipnomadDestroy};
  auto& loaded=copy->project;
  require(projectLoad(&loaded,"preview.cct")==0,"CCT read");
  for (int t=0;t<8;++t) {
    const auto& ph=loaded.phrases[t];
    require(ph.steps()==f.p.phrases[t].steps() && ph.cycle==f.p.phrases[t].cycle &&
            ph.continueCycle && ph.evolve.velocity==75 && ph.evolve.timing==20 &&
            ph.evolve.selected(ph.steps()-1) && !ph.evolve.startMs,"saved phrase");
    const auto& sample=loaded.instruments[t].chip.sample;
    require(sample.age.amount==80 && sample.age.timed==t%2,"saved Age");
  }
  require(loaded.grooveSettings.drift[4].mode==DriftSettings::FullCycle &&
          loaded.grooveSettings.links[5].percent==-50,"saved Drift");
  std::printf("CCT bytes=%zu before=preview=after reload=ok\n",original.size());
}

// Reload the embedded PCM and a high explicit Slice in a fresh player.
// Compare the first source frame of a moving, frozen and copied note.
void reopenStudy() {
  Fixture f(48000,120,0,Edge::High);
  auto& ph=f.p.phrases[1];
  auto& e=ph.evolve;
  e.select(0,true);
  e.startMs=20;
  const auto& sample=f.p.instruments[1].chip.sample;
  const auto first=sample.sliceBounds[127];
  require(first==190500,"expected high bound");
  for (int step=0;step<3;++step) {
    if (step==1) { e.frozen=1; e.frozenTick=48; }
    if (step==2) {
      auto& dest=f.p.phrases[8];
      require(renderFrozenPhrase(f.p,1,e,dest),"freeze 128");
      require(dest.rows[0].dynamics.startMicros==3917,"188 frames in microseconds");
      f.p.chains[1].rows[0].phrase=8;
      e={};
    }
    const char* path="reopen.cct";
    require(projectSave(&f.p,path)==0,"save embedded sample");
    std::unique_ptr<ChipNomadState,decltype(&chipnomadDestroy)> s{chipnomadCreate(),chipnomadDestroy};
    auto& p=s->project;
    require(projectLoad(&p,path)==0,"reload embedded sample");
    require(p.instruments[1].chip.sample.sliceBounds[127]==first,"stored chop");
    const auto& saved=p.phrases[p.chains[1].rows[0].phrase];
    require(touch::chosenChop(saved.rows[0],128)==127,"reopen chop selection");
    require(saved.evolve.startMs==(step==2 ? 0:20) && saved.evolve.frozen==(step==1),"reopen settings");
    chipnomadInitChips(s.get(),48000,nullptr);
    require(chipnomadQueuePlaybackStartSong(s.get(),0,0,1),"restart");
    float buffer[2]{};
    require(chipnomadRender(s.get(),buffer,1)==1,"first frame");
    const auto cursor=s->sampleVoices[1][0]->playbackFrame();
    std::printf("CCT26 mode=%s chop=128 first=%u cursor=%u\n",
                step==0 ? "motion":step==1 ? "frozen":"copy",unsigned(first),unsigned(cursor));
    require(cursor==first+1+(step==0 ? 0:188),"reopened offset");
  }
}

// Cover both sides of the pitch-table boundary at several source rates.
// No WAV output. Compare the reloaded static hit with the original moving
// request in source frames, after the final crop and the selected chop.
void recallStudy() {
  for (int rate:{8000,22050,44100,48000,96000,192000}) {
    Fixture f(rate,120,0,Edge::High);
    auto& p=f.p;
    auto& ph=p.phrases[1];
    ph.length=128;
    auto& e=ph.evolve;
    e.seed=4231; e.startMs=20; e.pitchCents=1100; e.frozen=1; e.frozenTick=71;
    for (int i=0;i<128;++i) {
      auto& row=ph.rows[i];
      require(touch::writeChop(row,i,1,p.pitchTable.length),"set chop");
      row.volume=100;
      e.select(i,true);
    }
    EvolveGroup group;
    group.prepare(p,1);
    require(group.pitchCount==128 && group.startCount==128,"all chops selected");
    require(renderFrozenPhrase(p,1,e,p.phrases[8]),"make fixed phrase");
    const char* path="chops.cct";
    require(projectSave(&p,path)==0,"save 128");
    std::unique_ptr<ChipNomadState,decltype(&chipnomadDestroy)> s{chipnomadCreate(),chipnomadDestroy};
    auto& loaded=s->project;
    require(projectLoad(&loaded,path)==0,"reload 128");
    auto& dest=loaded.phrases[8];
    const auto& sample=loaded.instruments[1].chip.sample;
    require(sample.sampleRate==rate && dest.steps()==128 && !dest.evolve.enabled(),"loaded format");
    // Run the saved copy in a new player at a fixed output rate. With
    // 48 ticks per second each source row occupies exactly 6,000 frames.
    loaded.chains[1].rows[0].phrase=8;
    for (int t=0;t<8;++t) if (t!=1) loaded.song[0][t]=EMPTY_VALUE_16;
    constexpr int output=48000;
    chipnomadInitChips(s.get(),output,nullptr);
    require(chipnomadQueuePlaybackStartSong(s.get(),0,0,1),"restart fixed copy");
    float buffer[512]{};
    auto play=[&](int frames) {
      while (frames>0) {
        const int n=std::min(frames,256);
        require(chipnomadRender(s.get(),buffer,n)==n,"render copy");
        frames-=n;
      }
    };
    double worst=0;
    for (int i=0;i<128;++i) {
      const auto& row=dest.rows[i];
      require(touch::chosenChop(row,128)==i && row.instrument==1,"saved selector");
      const int pitch=evolvePitch(e,group,i,e.frozenTick);
      require(pitch && row.dynamics.pitchCents==pitch,"saved per-chop pitch");
      const auto request=evolveSampleStart(e,group,i,e.frozenTick);
      const auto last=i==127 ? sample.frameCount:sample.sliceBounds[i+1];
      const auto expected=request.offset(last-sample.sliceBounds[i],rate);
      const SampleStart fixed{0,0,row.dynamics.startMicros};
      require(expected && evolveStartFrames(loaded,row,0,fixed)==expected,"saved source frame");
      require(fixed.offset(rate/200,rate)==0,"cap after trim");
      play(8);
      const auto cursor=s->sampleVoices[1][0]->playbackFrame();
      const auto goal=sample.sliceBounds[i]+expected+8.*rate/output*std::exp2(pitch/1200.);
      const auto error=std::abs(cursor-goal);
      if (!(error<.0001))
        std::printf("rate=%d chop=%d cursor=%.8f expected=%.8f pitch=%d\n",rate,i+1,cursor,goal,pitch);
      require(error<.0001,"reloaded chop cursor");
      worst=std::max(worst,error);
      play(6000-8);
    }
    std::printf("CCT27 hz=%d selectors=128 offsets=128 pitch=128 trim=128 cursors=128 maxError=%.9g\n",rate,worst);
  }
}

// Only one gesture differs between Low and Back. The outside control
// places the explicit slice command immediately beyond the reachable cycle.
void chopStudy() {
  for (auto edge:{Edge::Low,Edge::High,Edge::Back,Edge::Outside,Edge::Clear}) {
    Fixture f(48000,120,Live,edge);
    const auto& row=f.p.phrases[1].rows[edge==Edge::Outside ? 7:0];
    float out[512]{};
    double leader=0,follower=0;
    for (int i=0;i<750;++i) {
      if (i==1) f.edit(1);
      f.render(out,256);
      const auto* t=f.s->playbackState.tracks;
      require(t[1].drift.wide && t[0].drift.following,"directed Drift + link");
      leader=std::max(leader,std::abs(t[1].drift.offset));
      follower=std::max(follower,std::abs(t[0].drift.offset));
    }
    const auto& clock=f.s->playbackState.tracks[1].drift;
    require(!clock.blocked && std::abs(leader*1000/f.p.tickRate-17)<.01 &&
            std::abs(leader-follower)<1e-6,"chop selector blocked Drift Link");
    std::printf("edge=%d chop=%d sliceFX=%d ordinaryEligible=%d startEligible=%d blocked=%d peakMs=%.3f linkMs=%.3f\n",
      int(edge),touch::chosenChop(row,128)+1,row.fx[0].command==fxSLI ? int(row.fx[0].value):-1,
      evolveEligible(f.p,row),evolveStartEligible(f.p,row),clock.blocked,
      leader*1000/f.p.tickRate,follower*1000/f.p.tickRate);
  }

  // Reproduce the actual gesture on a running project, not just cold starts.
  Fixture live(48000,120,Mix,Edge::Low);
  auto& row=live.p.phrases[1].rows[0];
  float out[512];
  uint64_t previousTick=0;
  for (int chop:{108,128,108}) {
    if (previousTick) {
      require(touch::writeChop(row,chop-1,1,live.p.pitchTable.length),"live picker");
      require(chipnomadQueueProjectRefresh(live.s.get()),"live change");
    }
    bool reached=false;
    double peak=0;
    for (int n=0;n<375;++n) {
      live.render(out,256);
      const auto& status=*chipnomadGetPlaybackStatus(live.s.get());
      require(status.transportPlaying && status.linkPhaseTicks>=previousTick,"transport reset");
      previousTick=status.linkPhaseTicks;
      const auto& a=status.tracks[1].drift;
      const auto& b=status.tracks[0].drift;
      require(!a.blocked && !b.blocked && b.following,"live Drift blocked");
      // Evolve Timing can reserve a tick early on just one track.
      // Compare both clocks at the same musical tick, not two cursors
      // that may have consumed different numbers of source ticks.
      const auto serial=std::min(a.serial,b.serial);
      require(std::max(a.serial,b.serial)-serial<=1,"live cursor gap");
      const auto* history=live.s->playbackState.driftTimeline;
      const double source=a.serial==serial ? a.offset:history[1].history[serial%256];
      const double linked=b.serial==serial ? b.offset:history[0].history[serial%256];
      require(std::abs(source-linked)<1e-6,"live link separated");
      peak=std::max(peak,std::abs(a.offset));
      reached|=status.lastAge[1].chop==chop;
    }
    require(reached && peak>.8,"missing live region or excursion");
    std::printf("live chop=%d tick=%llu peakMs=%.3f link=ok\n",chop,
                (unsigned long long)previousTick,peak*1000/live.p.tickRate);
  }
}

// Eight full-length selections and a Sample Start edit every six callbacks.
// The engine consumes the latest draft at the next tick.
void dragStudy() {
  Fixture f(48000,180,Live,Edge::Dense);
  float out[512];
  Stats stats;
  constexpr int callbacks=11250;
  std::vector<double> cpu(callbacks);
  int edits=0,late=0;
  allocations=frees=0;
  for (int i=0;i<callbacks;++i) {
    if (i%6==0 && i) {
      auto draft=f.p.phrases[1];
      draft.evolve.pitchCents=1+(edits%1200);
      draft.evolve.startMs=1+(edits++%50);
      require(chipnomadQueueRhythmPreview(f.s.get(),1,draft,f.p.grooveSettings),"drag");
    }
    const auto start=now(CLOCK_THREAD_CPUTIME_ID);
    f.render(out,256);
    cpu[i]=now(CLOCK_THREAD_CPUTIME_ID)-start;
    late+=cpu[i]>256*1e6/48000;
    stats.check(out,256);
    if (i%188==0) stats.inspect(f);
  }
  std::sort(cpu.begin(),cpu.end());
  require(stats.start>1 && stats.ages==255 && stats.evolves==255,"drag coverage");
  std::printf("dense 8x128 bpm=180 edits=%d calls=%d cpu_us p50=%.1f p99=%.1f max=%.1f late=%d alloc=%ld free=%ld peak=%.6f jump=%.6f zero=%ld\n",
    edits,callbacks,cpu[callbacks/2],cpu[callbacks*99/100],cpu.back(),late,allocations,frees,
    stats.peak,stats.jump,stats.silent);
}
#include "preview25_check.inc"
#include "preview31_check.inc"
#include "velocity_check.inc"
} // namespace

#include "preview38_check.inc"

int main(int argc,char** argv) {
  std::setvbuf(stdout,nullptr,_IOLBF,0);
  bool ok=true;
  const bool full=argc==2 && !std::strcmp(argv[1],"full");
  std::printf("project_bytes=%zu age_bytes=%zu\n",sizeof(Project),sizeof(SampleAgeMemory));
  if (argc==2 && !std::strcmp(argv[1],"velocity")) {
    velocityCheck::run();
    return 0;
  }
  if (argc==2 && !std::strcmp(argv[1],"timing25")) {
    for (int flags:{0,1,3,2,2,3,1,0}) timing25(256,flags&1,flags&2,120);
    for (int block:{128,512,512,128}) timing25(block,true,true,64);
    return 0;
  }
  if (argc==2 && !std::strcmp(argv[1],"drag25")) {
    timing25(256,true,true,120,true);
    return 0;
  }
  if (argc==2 && !std::strcmp(argv[1],"review38")) {
    touch::study38::run();
    return 0;
  }
  if (argc==2 && !std::strcmp(argv[1],"review31")) {
    review31();
    return 0;
  }
  if (argc==2 && !std::strcmp(argv[1],"review25")) {
    checkFreeze25();
    transfer25();
    display25();
    replay25();
    return 0;
  }
  if (argc==2 && !std::strcmp(argv[1],"memory")) {
    std::printf("memory_bytes=%zu\n",sizeof(PhraseMemory));
    for (int hz:{44100,48000}) ok&=compare(hz,123,Live,32,true);
    measure(48000,123,Live,256,180,true,true);
    return ok ? 0:1;
  }
  if (argc==2 && !std::strcmp(argv[1],"memory-pair")) {
    // Same live edits, alternating order. No parallel builds during timing.
    for (bool on:{false,true,true,false}) {
      std::printf("memory=%s\n",on ? "on":"off");
      measure(48000,123,Live,256,180,true,on);
    }
    return 0;
  }
  if (argc==2 && !std::strcmp(argv[1],"pitch")) {
    // Reverse the order in each pair to reduce bias from host load.
    for (bool enabled:{false,true,true,false,false,true,true,false}) {
      std::printf("pitch=%s\n",enabled ? "on":"off");
      measure(48000,123,Live,256,180,enabled);
    }
    return 0;
  }
  if (argc==2 && !std::strcmp(argv[1],"edges")) {
    chopStudy();
    dragStudy();
    projectStudy();
    reopenStudy();
    recallStudy();
    return 0;
  }
  if (full) {
    for (int mode:{0,int(Cycle),int(Drift),int(Age),int(Evolve),int(Mix)})
      measure(48000,123,mode,256,60);
    for (int block:{128,256,512,1024}) measure(48000,123,Live,block,120);
    measure(44100,80,Live,256,120);
    measure(48000,123,Live,256,1800);
  } else {
    measure(48000,123,Live,128,16);
  }
  for (int hz:{44100,48000}) {
    for (auto mode:{0,int(Mix),int(Live)}) ok&=compare(hz,123,mode,full ? 32:10);
  }
  clockStudy();
  if (full) { chopStudy(); dragStudy(); projectStudy(); reopenStudy(); recallStudy(); }
  return ok ? 0:1;
}
