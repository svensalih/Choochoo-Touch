// Linux host diagnostics for Preview 36. No device or external sample files.
// Exit status covers setup and required invariants. Differences observed in
// the compared signals and markers are reported for diagnosis, not asserted.
#include "chipnomad_lib.h"
#include "project_utils.h"
#include "touch_batch.h"
#include "touch_length.h"
#include "touch_note.h"
#include "touch_evolve_view.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <memory>
#include <string>
#include <vector>
#include <unistd.h>

namespace {
void check(bool ok, const char* text) {
  if (!ok) { std::fprintf(stderr,"Probe setup failed: %s\n",text); std::exit(1); }
}
using Audio=std::vector<float>;
double difference(const Audio& a,const Audio& b) {
  check(a.size()==b.size(),"length");
  double maximum=0;
  for (size_t i=0;i<a.size();++i) {
    check(std::isfinite(a[i]) && std::isfinite(b[i]),"PCM");
    maximum=std::max(maximum,std::abs(double(a[i])-b[i]));
  }
  return maximum;
}
using E=EvolveSettings;
struct Rig {
  std::unique_ptr<ChipNomadState,decltype(&chipnomadDestroy)> s{chipnomadCreate(),chipnomadDestroy};
  Project& p=s->project;
  Phrase& ph=p.phrases[0];
  Rig() {
    projectInitTouchSong(&p);
    p.tickRate=32;
    for (auto& row:p.song) for (auto& cell:row) cell=EMPTY_VALUE_16;
    for (int t=0;t<2;++t) {
      p.song[0][t]=t;
      chainClear(&p.chains[t]);
      p.chains[t].rows[0].phrase=t;
      phraseClear(&p.phrases[t]);
      p.trackVolume[t]=100;
    }
    auto& inst=p.instruments[0];
    getInstrumentFunctions(InstrumentType::Sample).init(&inst);
    inst.volume=160;
    inst.transposeEnabled=1;
    auto& a=inst.chip.sample;
    a.channels=1; a.sampleRate=8000; a.frameCount=8192;
    a.attack=a.decay=a.release=0; a.sustain=255; a.rootMidi=45;
    a.data=static_cast<int16_t*>(std::malloc(a.frameCount*sizeof(int16_t)));
    check(a.data,"sample");
    for (unsigned j=0;j<a.frameCount;++j) a.data[j]=int16_t((j%64)*150);
    p.grooveSettings.pitchKey={9,EvolveKey::Minor,0};
    auto& e=ph.evolve;
    e.seed=2; e.activity=50;
    e.fill={StepMask(65535),4,0,25,25,0,1,1,50,5,0,0};
    for (int i=0;i<16;i+=4) {
      auto& row=ph.rows[i];
      row.note=48; row.instrument=0; row.volume=100;
      e.select(i,true);
    }
  }
  void begin() {
    chipnomadInitChips(s.get(),8000,nullptr);
    check(chipnomadQueuePlaybackStartSong(s.get(),0,0,1),"start");
  }
  Audio run(int ticks,int block=250) {
    const int frames=250*ticks;
    Audio out(frames*2);
    for (int i=0;i<frames;i+=block) {
      int n=std::min(block,frames-i);
      check(chipnomadRender(s.get(),out.data()+2*i,n)==n,"render");
    }
    return out;
  }
  unsigned time(int track) { return chipnomadGetPlaybackStatus(s.get())->evolve[track].ticks; }
  void preview(const Phrase& draft) {
    check(chipnomadQueueRhythmPreview(s.get(),0,draft,p.grooveSettings),"preview");
  }
  void cancel() { check(chipnomadQueueProjectRefresh(s.get()),"refresh"); }
};
struct Observation { unsigned t1,t2; Audio pcm; };
Observation audition(int mode,bool shared=true,int block=250,bool full=false) {
  Rig x;
  if (shared) for (int i=1;i<=3;++i) x.p.chains[1].rows[i].phrase=0;
  auto send=[&](const Phrase& phrase) {
    if (full) check(chipnomadAuditionPhrase(x.s.get(),0,phrase,&x.p.grooveSettings),"audition");
    else x.preview(phrase);
  };
  x.begin();
  x.run(133,block);
  auto draft=x.ph;
  if (mode==1) draft.evolve.fill.scaleWide=1;
  if (mode==2 || mode==3) {
    draft.evolve.frozen=1;
    draft.evolve.frozenTick=x.time(0);
  }
  if (mode==4) draft.evolve.bypass=1;
  if (mode) send(draft);
  x.run(72,block);
  if (mode==3) send(x.ph);
  x.run(12,block);
  x.cancel();
  // Wait half a bar after Cancel, then compare the next full bar.
  x.run(48,block);
  return {x.time(0),x.time(1),x.run(96,block)};
}
void cancelChecks() {
  auto control=audition(0);
  int mode=0;
  for (auto name:{"control","wide","freeze","freeze-unfreeze","bypass"}) {
    auto result=audition(mode++);
    std::printf("cancel %-17s t1=%u t2=%u pcm_delta=%.8f\n",name,result.t1,result.t2,
                difference(control.pcm,result.pcm));
  }
  for (bool shared:{false,true}) for (bool full:{false,true}) for (int block:{117,512}) {
    auto before=audition(0,shared,block,full);
    auto after=audition(3,shared,block,full);
    std::printf("unfreeze shared=%d full=%d block=%d ref=%u,%u after=%u,%u delta=%.8f\n",
       shared,full,block,before.t1,before.t2,after.t1,after.t2,difference(before.pcm,after.pcm));
  }
}
Audio pattern(int source,int settings,bool print,int block) {
  Rig x;
  auto& ph=x.ph;
  auto& e=ph.evolve;
  e.frozen=1; e.frozenTick=288;
  e.fill.ghost=1;
  for (int i=0;i<16;i+=4) ph.rows[i].note+=i/2;
  if (source!=2) e.fill.scaleRange=0;
  if (source==1) e.fill.existing=1;
  if (!source) e.fill.mutation=e.fill.every=e.fill.returnPercent=0;
  if (source==3) {e.fill={};e.activityMode=E::RestRotate;e.protect(0,true);}
  if (settings&1) {
    e.velocity=70;e.velocityMode=E::Rotate;
    e.memory=60;e.healing=2;
    for (int i=0;i<16;i+=4) e.heldLoad[i]=120;
  }
  if (settings&2) {e.timing=80;e.timingMode=E::Turn;}
  if (settings&4) {e.pitchCents=500;e.pitchMode=E::Turn;e.startMs=15;}
  if (settings&8) {ph.cycle=11;ph.continueCycle=true;x.p.grooveSettings.global=62;}
  if (settings&16) x.p.grooveSettings.drift[0]={14,1,0,DriftSettings::Ahead,0,DriftSettings::Hold};
  if (print) {
    Phrase copy;
    check(renderFrozenPhrase(x.p,0,e,copy,0,nullptr,0),"print");
    ph=copy;
  }
  x.begin();
  return x.run(192,block);
}
void copyChecks() {
  constexpr const char* names[]={"Repeat","Existing","Scale","Thin"};
  for (int source=0;source<4;++source) {
    int diff=0,blockDiff=0;
    double worst=0;
    unsigned mask=0;
    for (int k=0;k<32;++k) {
      const auto a=pattern(source,k,false,117);
      check(*std::max_element(a.begin(),a.end())>.001f,"audible reference");
      const auto b=pattern(source,k,false,512);
      const auto c=pattern(source,k,true,117);
      if (difference(a,b)>0) ++blockDiff;
      const double delta=difference(a,c);
      if (delta>.00002) { ++diff;mask|=1u<<k; }
      worst=std::max(worst,delta);
    }
    std::printf("source=%s n=32 block_diff=%d printed_diff=%d mask=%08x max=%.8f\n",
                names[source],blockDiff,diff,mask,worst);
  }
}

// Compare the real marker logic on two tracks with different quantization.
void pitchMarks() {
  Rig x;
  x.p.chains[1].rows[0].phrase=0;
  auto& e=x.ph.evolve;
  e={};e.seed=1;e.frozen=1;e.frozenTick=96;
  e.pitchCents=100;e.semitones=1;e.pitchMode=E::Together;e.select(0,true);
  x.ph.rows[0].note=49;
  x.p.scaleApply=1;x.p.scaleTracksMask=2;x.p.scaleMode=0;
  x.p.scalePreset=scaleMajor;x.p.scaleRoot=0;
  x.p.instruments[0].chip.sample.rootMidi=60;
  x.p.grooveSettings.pitchKey={0,EvolveKey::Custom,1};
  touch::EvolveMarks view, fresh;
  PlaybackStatus stopped{};
  view.update(x.p,0,0,stopped,1);
  bool a=view.changed.has(0);
  view.update(x.p,0,1,stopped,1);
  fresh.update(x.p,0,1,stopped,1);
  Phrase first{},second{};
  check(renderFrozenPhrase(x.p,0,e,first,0,nullptr,0),"first pitch");
  check(renderFrozenPhrase(x.p,0,e,second,0,nullptr,1),"second pitch");
  std::printf("pitch mark t1=%d switched_t2=%d fresh_t2=%d printed_offsets=%d,%d\n",
      a,view.changed.has(0),fresh.changed.has(0),first.rows[0].dynamics.pitchCents,
      second.rows[0].dynamics.pitchCents);
}
void restMarks() {
  constexpr const char* inheritance[]={"none","volume","instrument"};
  for (int kind=0;kind<=2;++kind) for (int printed=0;printed<2;++printed) {
    Rig x;
    auto& e=x.ph.evolve;
    e.fill={};e.frozen=1;e.frozenTick=96;
    e.activity=100;
    e.protect(0,true);e.protect(8,true);e.protect(12,true);
    auto& row=x.ph.rows[8];
    if (kind==1) row.volume=EMPTY_VALUE_16;
    if (kind==2) row.instrument=EMPTY_VALUE_8;
    touch::EvolveMarks marks;
    PlaybackStatus stopped{};
    marks.update(x.p,0,0,stopped,1);
    Phrase copy{};
    check(renderFrozenPhrase(x.p,0,e,copy),"rest");
    if (printed) x.ph=copy;
    x.p.instruments[0].chip.sample.frameCount=100;
    x.begin();
    auto out=x.run(96);
    float peak=0;
    for (int i=4*1500;i<5*1500;++i) peak=std::max(peak,std::abs(out[i*2]));
    std::printf("rest inherit=%s copy=%d mark05=%d printed05=%d peak05=%.8f\n",
      inheritance[kind],printed,marks.resting.has(4),copy.rows[4].dynamics.rest,peak);
  }
}
void chopClock() {
  for (int mode=0;mode<3;++mode) {
    Rig x;
    auto& e=x.ph.evolve;
    e={};e.velocity=90;e.velocityMode=E::Rotate;e.duration=2;e.seed=2;
    e.select(0,true);e.select(4,true);
    auto& a=x.p.instruments[0].chip.sample;
    check(sampleSliceInitEven(&a,sliceModeLazy,128)==128,"slices");
    for(int i:{0,4}) check(touch::writeChop(x.ph.rows[i],127,0,x.p.pitchTable.length),"chop");
    touch::Batch b{};
    b.op=touch::BatchOp::evolve;
    b.prepareEvolve(x.p,0,false);
    if (mode==1) b.evolveBypass=true;
    if (mode==2) b.evolveVelocity=0;
    touch::RhythmPreview edit(x.p,0,0,b);
    x.begin();
    x.run(133);
    if (mode) x.preview(edit.phrase);
    x.run(72);
    x.cancel();
    x.run(48);
    std::printf("chop mode=%d preview_enabled=%d time=%u\n",mode,edit.phrase.evolve.enabled(),x.time(0));
  }
}

// Exercise 128 rows, mask boundaries, the latest extensions and printed notes.
// The saver writes into the probe's disposable working directory.
void reloads() {
  Rig x, loaded;
  auto& ph=x.ph;
  touch::LengthEdit length{16,128,0};
  length.repeat=true;
  check(length.apply(ph),"length");
  for(int i=0;i<128;i+=4) ph.rows[i].note+=i%7;
  auto& e=ph.evolve;
  e.frozen=1;e.frozenTick=1135;
  e.velocityMode=E::Random;e.velocity=97;
  e.timing=5;e.timingBeats=1;e.timingMode=E::Wave;e.timingDirection=E::Ahead;
  e.memory=75;e.healing=4;e.pitchCents=1200;e.pitchMode=E::Turn;
  e.activityMode=E::RestWander;e.startMs=15;
  for (int i=0;i<128;i+=4) { e.protect(i,i%16==0);e.heldLoad[i]=uint8_t(i*3%241); }
  const auto range=e.fill.range;
  char path[]="audit36-XXXXXX.cct";
  const int fd=mkstemps(path,4);
  check(fd>=0,"scratch file");
  close(fd);
  for(int format:{38,39,40,41,42,41,40,39,38}) {
    e.fill={};
    if (format>=39) e.fill={range,96,1,1,99,uint8_t(format>=40 && format<42)};
    if (format>=41) {e.fill.mutation=4;e.fill.every=8;e.fill.returnPercent=100;}
    if (format==42) {e.fill.scaleRange=12;e.fill.scaleWide=1;}
    e.ownKey=format==42;e.pitchKey=e.ownKey ? EvolveKey{5,EvolveKey::Custom,1365}:EvolveKey{};
    check(renderFrozenPhrase(x.p,0,e,x.p.phrases[2]),"make copy");
    check(projectSave(&x.p,path)==0,"save");
    std::ifstream f(path,std::ios::binary);
    const std::string bytes(std::istreambuf_iterator<char>(f),{});
    const auto tag="# ChooChooTracker Module "+std::to_string(format)+".0";
    check(bytes.find(tag)!=std::string::npos,"format selection");
    check(projectLoad(&loaded.p,path)==0,"open");
    const auto& r=loaded.ph.evolve;
    check(r.fill==e.fill && r.activityMode==e.activityMode && r.ownKey==e.ownKey &&
        r.pitchKey==e.pitchKey && r.pitchMode==e.pitchMode && r.pitchCents==e.pitchCents &&
        r.healing==e.healing && r.memory==e.memory && r.velocityMode==e.velocityMode &&
        r.velocity==e.velocity && r.timingMode==e.timingMode && r.timingDirection==e.timingDirection &&
        r.timingBeats==e.timingBeats && r.timing==e.timing && r.startMs==e.startMs &&
        r.seed==e.seed && r.activity==e.activity && r.buildActivity==e.buildActivity &&
        r.recovery==e.recovery && r.duration==e.duration && r.frozen && r.frozenTick==e.frozenTick &&
        loaded.ph.steps()==128 && loaded.p.phrases[2].steps()==128 &&
        loaded.p.grooveSettings.pitchKey==x.p.grooveSettings.pitchKey,"settings");
    int changed=0;
    for(int i=0;i<128;++i) {
      check(e.selected(i)==r.selected(i) && e.protectedHit(i)==r.protectedHit(i) &&
        r.heldLoad[i]==e.heldLoad[i],"mask or memory");
      auto& a=x.p.phrases[2].rows[i];
      auto& b=loaded.p.phrases[2].rows[i];
      if (a.note!=b.note || a.instrument!=b.instrument || a.volume!=b.volume ||
          a.dynamics.pitchCents!=b.dynamics.pitchCents || a.dynamics.gain!=b.dynamics.gain ||
          a.dynamics.sourceGain!=b.dynamics.sourceGain || a.dynamics.startMicros!=b.dynamics.startMicros ||
          a.dynamics.micros!=b.dynamics.micros || a.dynamics.rest!=b.dynamics.rest) ++changed;
    }
    std::printf("CCT=%d settings=ok printed_row_diffs=%d\n",format,changed);
  }
  check(std::remove(path)==0,"clean up scratch file");
}
}
int main() {
  std::setvbuf(stdout,nullptr,_IOLBF,0);
  pitchMarks();
  restMarks();
  chopClock();
  reloads();
  cancelChecks();
  copyChecks();
}
