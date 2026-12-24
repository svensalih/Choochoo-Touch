#include "doctest.h"
#include "chipnomad_lib.h"
#include "project_utils.h"
#include "synth/sample_age.h"
#include "touch_age_print.h"
#include <filesystem>
#include "synth/sample_voice.h"
#include "export/export.h"
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <fstream>
#include <memory>
#include <string>
#include <vector>

namespace {
struct AgeRig {
  std::unique_ptr<ChipNomadState,decltype(&chipnomadDestroy)> s{chipnomadCreate(),chipnomadDestroy};
  Project& p=s->project;
  AgeRig() {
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
    inst.volume=200;
    auto& a=inst.chip.sample;
    a.age={100,0,0};
    a.channels=1; a.sampleRate=48000; a.frameCount=4096;
    a.attack=a.decay=a.release=0; a.sustain=255;
    a.data=static_cast<int16_t*>(std::malloc(a.frameCount*sizeof(int16_t)));
    REQUIRE(a.data);
    std::fill_n(a.data,a.frameCount,8192);
  }
  void trigger(int t,int row,int slice=0) {
    auto& r=p.phrases[t].rows[row];
    r.note=48+slice; r.instrument=0; r.volume=100;
  }
  void begin(int rate=48000) {
    chipnomadInitChips(s.get(),rate,nullptr);
    REQUIRE(chipnomadQueuePlaybackStartSong(s.get(),0,0,1));
  }
  std::vector<float> render(int frames,int block=1500) {
    std::vector<float> out(frames*2);
    for (int i=0;i<frames;i+=block) {
      const int n=std::min(block,frames-i);
      REQUIRE(chipnomadRender(s.get(),out.data()+2*i,n)==n);
    }
    return out;
  }
  float wear(int t=0) const { return s->sampleVoices[t][0]->ageAtAttack(); }
};
constexpr double v=100./127.;
const double first=1.-std::exp(-.52*v*v);

TEST_CASE("Age memory separates every track, instrument and region and recovers in transport time") {
  auto m=std::make_unique<SampleAgeMemory>();
  for (int r=0;r<128;++r) {
    CHECK(m->hit(0,0,r,100,0,0,0)==0);
    CHECK(m->hit(7,0,r,100,0,0,0)==0);
    CHECK(m->hit(0,127,r,100,0,0,0)==0);
  }
  for (int i=0;i<96;++i) m->advance();
  CHECK(m->hit(0,0,127,100,0,0,0)==doctest::Approx(first*.5));
  CHECK(m->hit(7,0,127,100,1,0,0)==doctest::Approx(first*std::exp2(-.5)));
  CHECK(m->hit(7,0,1,100,3,750,1500)==doctest::Approx(first*std::exp2(-96.5/768)));
  CHECK(m->hit(0,127,0,0,0,0,0)==0);
  for (int i=0;i<96;++i) m->advance();
  CHECK(m->hit(0,127,0,100,0,0,0)==doctest::Approx(first*.25));
  m->begin();
  CHECK(m->hit(7,0,127,100,0,0,0)==0);
  CHECK(m->hit(7,0,127,127,0,0,0)==doctest::Approx(first));
}

TEST_CASE_FIXTURE(AgeRig,"Age selects the actual chop independently on T1 and T2") {
  p.instruments[0].chip.sample.slice=sampleEncodeSlice(sliceModeEqual,4);
  trigger(0,0); trigger(0,1); trigger(0,2,1); trigger(0,3,1);
  p.phrases[0].rows[3].fx[0]={fxSLI,1};
  trigger(1,1); trigger(1,3);
  begin();
  render(1500);
  CHECK(wear()==0);
  render(9000);
  const double second=first*std::exp2(-6./96.);
  CHECK(wear()==doctest::Approx(second));
  CHECK(wear(1)==0);
  render(9000);
  CHECK(wear()==0);
  render(9000);
  CHECK(wear()==doctest::Approx((1.-(1.-second)*(1.-first))*std::exp2(-12./96.)));
  CHECK(wear(1)==doctest::Approx(first*std::exp2(-12./96.)));
}

TEST_CASE_FIXTURE(AgeRig,"Age ignores zero levels, counts muted sequences and skips preview") {
  trigger(0,0); trigger(0,1); trigger(0,2);
  SUBCASE("silent notes") {
    p.phrases[0].rows[0].volume=0;
    begin(); render(10500);
    CHECK(wear()==0);
  }
  SUBCASE("mute does not change the pattern") {
    begin();
    uint8_t enabled[PROJECT_MAX_TRACKS]{};
    REQUIRE(chipnomadQueueTrackEnabled(s.get(),enabled));
    render(9000);
    enabled[0]=1;
    REQUIRE(chipnomadQueueTrackEnabled(s.get(),enabled));
    render(1500);
    CHECK(wear()==doctest::Approx(first*std::exp2(-6./96.)));
  }
  SUBCASE("reference audition") {
    chipnomadInitChips(s.get(),48000,nullptr);
    REQUIRE(chipnomadAuditionReference(s.get(),0,true,0));
    render(19500);
    CHECK(wear()==0);
  }
}

TEST_CASE_FIXTURE(AgeRig,"Age keeps history over loops and resets after stop or a new chop layout") {
  auto& a=p.instruments[0].chip.sample;
  a.slice=4;
  trigger(0,0); p.phrases[0].length=1;
  begin(); render(10500);
  CHECK(wear()>0);
  a.age.amount=60;
  REQUIRE(chipnomadQueueProjectRefresh(s.get()));
  render(9000);
  CHECK(wear()>.3f);
  a.slice=8;
  REQUIRE(chipnomadQueueProjectRefresh(s.get()));
  render(9000);
  CHECK(wear()==0);
  render(9000);
  CHECK(wear()>0);
  chipnomadQueuePlaybackStop(s.get());
  REQUIRE(chipnomadQueuePlaybackStartSong(s.get(),0,0,1));
  render(1500);
  CHECK(wear()==0);
}

TEST_CASE("Age renders a clean first attack, wet repetitions and exact bypass") {
  auto render=[](int rate,int size,int amount,bool bypass,bool drift) {
    AgeRig rig;
    auto& a=rig.p.instruments[0].chip.sample;
    a.age={uint8_t(amount),0,uint8_t(bypass)};
    rig.trigger(0,0); rig.trigger(0,1); rig.trigger(0,2);
    if (drift) rig.p.grooveSettings.drift[0]={100,2,0,DriftSettings::Behind,0,DriftSettings::Hold};
    rig.begin(rate);
    auto out=rig.render(rate/2,size);
    CHECK(std::all_of(a.data,a.data+a.frameCount,[](int16_t x){return x==8192;}));
    CHECK(std::all_of(out.begin(),out.end(),[](float x){return std::isfinite(x);}));
    return out;
  };
  for (int rate:{44100,48000}) for (bool drift:{true,false}) {
    CAPTURE(rate); CAPTURE(drift);
    auto dry=render(rate,257,0,false,drift);
    auto aged=render(rate,257,100,false,drift);
    CHECK(dry==render(rate,257,100,true,drift));
    CHECK(std::equal(dry.begin(),dry.begin()+rate/3,aged.begin()));
    CHECK(aged!=dry);
    auto other=render(rate,128,100,false,drift);
    float error=0;
    for (size_t i=0;i<other.size();++i) error=std::max(error,std::abs(aged[i]-other[i]));
    CHECK(error<.00001f);
  }
}

TEST_CASE_FIXTURE(AgeRig,"Age optional instrument settings survive CCT and CNI, never runtime history") {
  const char* cct="build/tests/age.cct";
  const char* cni="build/tests/age.cni";
  trigger(0,0);
  auto& age=p.instruments[0].chip.sample.age;
  age={73,3,1};
  REQUIRE(projectSave(&p,cct)==0);
  REQUIRE(instrumentSave(&p,cni,0)==0);
  AgeRig copy;
  REQUIRE(projectLoad(&copy.p,cct)==0);
  auto& loaded=copy.p.instruments[0].chip.sample.age;
  CHECK(loaded.amount==73); CHECK(loaded.recovery==3); CHECK(loaded.bypass==1);
  loaded={};
  REQUIRE(instrumentLoad(&copy.p,cni,0)==0);
  CHECK(loaded.amount==73); CHECK(loaded.recovery==3); CHECK(loaded.bypass==1);
  age={};
  REQUIRE(projectSave(&p,cct)==0);
  std::ifstream in(cct);
  const std::string text(std::istreambuf_iterator<char>(in),{});
  CHECK(text.find("- AMBR age:")==std::string::npos);
  REQUIRE(projectLoad(&copy.p,cct)==0);
  CHECK(loaded.amount==0);
  in.close();
  std::remove(cct);
  std::remove(cni);
}

TEST_CASE_FIXTURE(AgeRig,"Age displays independent live wear between attacks without changing playback") {
  for (int t=0;t<2;++t) p.phrases[t].length=48;
  for (int i=0;i<16;i+=2) trigger(0,i);
  trigger(1,14);
  trigger(0,46);
  begin();
  render(14*9000+1500);
  const auto* status=chipnomadGetPlaybackStatus(s.get());
  REQUIRE(status);
  CHECK(status->lastAge[0].instrumentPlusOne==1);
  CHECK(status->lastAge[0].chop==0);
  const double after=1.-(1.-wear())*(1.-first);
  CHECK(status->lastAge[0].percent==std::lround(100*after));
  CHECK(status->lastAge[0].wear==doctest::Approx(after));
  CHECK(status->lastAge[1].instrumentPlusOne==1);
  CHECK(wear(1)==0);
  CHECK(status->lastAge[1].wear==doctest::Approx(first));
  render(16*9000);
  status=chipnomadGetPlaybackStatus(s.get());
  CHECK(status->lastAge[0].wear==doctest::Approx(after*.5));
  CHECK(status->lastAge[1].wear==doctest::Approx(first*.5));
  render(16*9000);
  CHECK(wear()==doctest::Approx(after*.25));
  CHECK(chipnomadGetPlaybackStatus(s.get())->lastAge[1].wear==doctest::Approx(first*.25));
}

TEST_CASE_FIXTURE(AgeRig,"Age Hits dense retriggers show the small fall and a full rest halves the meter") {
  auto& inst=p.instruments[0];
  inst.chip.sample.age={65,2,0};
  p.phrases[0].length=128;
  for (int i=0;i<64;i+=2) trigger(0,i);
  trigger(0,126);
  begin();
  render(60*9000+1500);
  auto target=[&]{ return touch::findAgeTarget(inst,0,*chipnomadGetPlaybackStatus(s.get()),0,0,0); };
  const auto peak=target();
  CHECK(peak.tenths()==947);
  render(11*1500);
  const auto falling=target();
  CHECK(falling.wear<peak.wear);
  CHECK_FALSE(peak.sameDisplay(falling));
  CHECK(falling.wear==doctest::Approx(peak.wear*std::exp2(-11./384)));
  render(1500);
  CHECK(wear()==doctest::Approx(.92639).epsilon(.0001));
  const auto rest=target();
  render(192*1500);
  const auto halfway=target();
  CHECK(halfway.wear==doctest::Approx(rest.wear*std::sqrt(.5)));
  touch::AgePrint print;
  REQUIRE(print.prepare(inst.chip.sample,halfway)==nullptr);
  CHECK(print.target.wear==halfway.wear);
  SampleAgeFreeze held{};
  REQUIRE(chipnomadCaptureAge(s.get(),0,held));
  CHECK(std::abs(SampleAgeFreeze::wear(held.hit[0][0])-halfway.wear)<.002f);
  render(192*1500);
  CHECK(wear()==doctest::Approx(rest.wear*.5));
  CHECK(target().wear>wear());
}

TEST_CASE_FIXTURE(AgeRig,"Age Hits changing Recovery holds the current level and resumes from it") {
  auto& age=p.instruments[0].chip.sample.age;
  trigger(0,0);
  p.phrases[0].length=128;
  begin();
  auto meter=[&]{ return chipnomadGetPlaybackStatus(s.get())->lastAge[0].wear; };
  render(97*1500);
  CHECK(meter()==doctest::Approx(first*.5));
  const auto value=meter();
  age.recovery=9;
  REQUIRE(chipnomadQueueProjectRefresh(s.get()));
  render(96*1500);
  CHECK(meter()==value);
  age.recovery=1;
  REQUIRE(chipnomadQueueProjectRefresh(s.get()));
  render(192*1500);
  CHECK(meter()==doctest::Approx(value*.5));
  chipnomadQueuePlaybackStop(s.get());
  render(48000*3/1000); // Stop renders only the three-millisecond transition.
  CHECK(meter()==0);
}

TEST_CASE_FIXTURE(AgeRig,"Age Hits delayed onset and meter reads leave the next chop attack intact") {
  auto memory=std::make_unique<SampleAgeMemory>();
  memory->last[0].instrumentPlusOne=1;
  memory->last[0].chop=128;
  REQUIRE(memory->hit(0,0,127,100,0,750,1500)==0);
  memory->updateReadings(p);
  CHECK(memory->last[0].wear==doctest::Approx(first));
  for (int i=1;i<=96;i++) {
    memory->advance();
    memory->updateReadings(p);
    memory->updateReadings(p);
    CHECK(memory->last[0].wear==doctest::Approx(first*std::exp2(-(i-.5)/96.)));
  }
  CHECK(memory->hit(0,0,127,100,0,750,1500)==doctest::Approx(first*.5));
}

TEST_CASE_FIXTURE(AgeRig,"Age Freeze does not revive fully recovered hits after switching recovery off") {
  auto memory=std::make_unique<SampleAgeMemory>();
  memory->hit(0,0,0,100,0,0,0);
  memory->advance();
  REQUIRE(memory->hit(0,0,0,100,0,0,0)>0);
  for (int i=0;i<160*96;i++) memory->advance();
  auto next=std::make_unique<Project>(p);
  auto& age=next->instruments[0].chip.sample.age;
  age.recovery=9;
  memory->reconcile(p,*next);
  SampleAgeFreeze held{};
  REQUIRE(memory->capture(0,held,&age));
  CHECK(SampleAgeFreeze::wear(held.hit[0][0])==0);
}

TEST_CASE("Age formats live wear at tenths with a stable width and chop number") {
  touch::AgeTarget a{7,128,.9467f,44};
  char line[48];
  a.format(line,sizeof(line),true);
  CHECK(std::string(line)=="> T8 Chop 128 Wear  94.7%");
  auto b=a;
  b.wear=.9471f;
  CHECK(a.sameDisplay(b));
  b.chop=0;
  CHECK_FALSE(a.sameDisplay(b));
  b.wear=1.f;
  b.format(line,sizeof(line),false);
  CHECK(std::string(line)=="T8 Sample Wear 100.0%");
}

TEST_CASE_FIXTURE(AgeRig,"Age renders independent track stems with identical histories identically") {
  p.tracksCount=2;
  p.instruments[0].chip.sample.ageMix={{77,50,48,0}};
  for (int t=0;t<2;++t) {
    trigger(t,0); trigger(t,1); trigger(t,2);
  }
  ExporterWAV out("build/tests/age-stem",&p,0,48000,16,1.f,true);
  int limit=0;
  while (out.next()!=-1) REQUIRE(++limit<20);
  REQUIRE(out.finish()==0);
  std::vector<int16_t> reference;
  for (int t=0;t<2;++t) {
    char path[80];
    snprintf(path,sizeof(path),"build/tests/age-stem-%02d.wav",t+1);
    InstrumentSample wav{};
    char error[128]{};
    REQUIRE(sampleLoadWav16(path,&wav,error,sizeof(error))==0);
    std::remove(path);
    std::unique_ptr<int16_t,decltype(&std::free)> pcm(wav.data,std::free);
    std::vector<int16_t> track(wav.data,wav.data+wav.channels*wav.frameCount);
    REQUIRE(wav.frameCount>18000);
    REQUIRE(*std::max_element(track.begin(),track.end())>0);
    CHECK_FALSE(std::equal(track.begin(),track.begin()+1000,track.begin()+9000*wav.channels));
    if (t==0) reference=track;
    else CHECK(track==reference);
  }
}

TEST_CASE("Age Soft follows its stronger low pass and attack curve at both rates") {
  InstrumentSample sample{};
  sample.ageMix=SampleAgeMix::original();
  for (float rate:{44100.f,48000.f}) for (float wear:{.2f,.74f,1.f}) for (int amount:{25,100}) {
    sample.age.amount=uint8_t(amount);
    SampleAgeDSP dsp;
    dsp.start(sample,wear,rate,0);
    const float cutoff=14000.f*powf(.013f,wear);
    const float pole=expf(-6.28318530718f*cutoff/rate);
    const float decay=expf(-1.f/(.057f*rate));
    const float level=wear*fminf(amount*.01f,1.f);
    const float mix=level*(1.f+.8f*(1.f-level));
    CHECK(mix>=level);
    CHECK(cutoff<14000.f*powf(.026f,wear));
    float attack=.84f*wear,low=0,high=0;
    float error=0;
    for (int i=0;i<8192;++i) {
      float input=i<400 ? .49f:i<4096 ? -.18f:0.f;
      low=low*pole+input*(1.f-pole);
      high=high*pole+low*(1.f-pole);
      const float ref=input+mix*(high*(1.f-attack)-input);
      float frame[2]={input,-input};
      dsp.process(frame);
      error=std::max(error,std::max(std::abs(frame[0]-ref),std::abs(frame[1]+ref)));
      attack=attack>1e-10f ? attack*decay:0.f;
    }
    CHECK(error==0.f);
  }
}

// Non-musical stereo diagnostic vectors. Compare every subset with every
// other subset and every intermediate fader with its two endpoints.
static std::vector<float> ageResponse(SampleAgeMix mix,int rate,uint32_t key=9,bool bypass=false) {
  InstrumentSample sample{};
  sample.ageMix=mix;
  sample.age={100,0,uint8_t(bypass)};
  SampleAgeDSP dsp;
  dsp.start(sample,.87f,float(rate),key);
  std::vector<float> out;
  float peak=0.f;
  bool finite=true;
  for (int i=0;i<4096;++i) {
    const float x=i<40 ? 0.f:i<1057 ? .329f:i<1904 ? -.972f:i<2800 ? .072f:0.f;
    float a[2]={x,-x};
    dsp.process(a);
    finite&=std::isfinite(a[0]) && std::isfinite(a[1]) && a[0]==-a[1];
    peak=std::max(peak,std::abs(a[0]));
    out.push_back(a[0]);
  }
  CHECK(finite);
  CHECK(peak<=1.f);
  return out;
}

TEST_CASE("Age all sixteen combinations are distinct, bounded, bypassable and independently adjustable") {
  for (int rate:{44100,48000,96000}) {
    CAPTURE(rate);
    std::vector<float> responses[16];
    for (int mask=0;mask<16;++mask) {
      CAPTURE(mask);
      SampleAgeMix mix{};
      for (int i=0;i<4;++i) mix.level[i]=(mask&(1<<i)) ? 100:-65;
      responses[mask]=ageResponse(mix,rate);
      CHECK(ageResponse(mix,rate,9,true)==responses[0]);
      for (int earlier=0;earlier<mask;++earlier)
        CHECK(responses[mask]!=responses[earlier]);
      for (int i=0;i<4;++i) if (mask&(1<<i)) {
        auto adjusted=mix;
        adjusted.level[i]=42;
        auto half=ageResponse(adjusted,rate);
        CHECK(half!=responses[mask]);
        CHECK(half!=responses[mask^(1<<i)]);
      }
    }
    SampleAgeMix all={{100,100,100,100}};
    CHECK(ageResponse(all,rate)==responses[15]);
    CHECK(ageResponse(all,rate,70287)!=responses[15]);
  }
}

TEST_CASE("Age live type changes ramp to exact bypass and retriggers cannot leak old audio") {
  InstrumentSample sample{};
  sample.age.amount=100;
  SampleAgeDSP dsp;
  dsp.start(sample,.91f,48000.f,2654435761u);
  sample.ageMix={{85,45,38,77}};
  dsp.update(sample);
  float last=.329f,maxChange=0.f;
  for (int i=0;i<960;++i) {
    if (i==480) { sample.age.bypass=1; dsp.update(sample); }
    float frame[2]={.329f,.329f};
    dsp.process(frame);
    maxChange=std::max(maxChange,std::abs(frame[0]-last));
    last=frame[0];
    if (i>=720) CHECK(frame[0]==.329f);
  }
  CHECK(maxChange<.01f);
  sample.age.bypass=0;
  dsp.start(sample,1.f,48000.f,88);
  for (int i=0;i<1024;++i) {
    float a[2]={.9f,-.2f};
    dsp.process(a);
  }
  dsp.start(sample,1.f,48000.f,34);
  for (int i=0;i<1024;++i) {
    float a[2]={};
    dsp.process(a);
    REQUIRE(a[0]==0.f);
    REQUIRE(a[1]==0.f);
  }
}

TEST_CASE_FIXTURE(AgeRig,"Age mix edits retain per-chop wear and bypass continues accumulating") {
  auto& a=p.instruments[0].chip.sample;
  a.slice=4;
  trigger(0,0); trigger(0,1); trigger(0,2); trigger(0,3,1); trigger(0,4);
  trigger(1,2);
  begin(); render(1500);
  a.ageMix={{-53,70,44,33}};
  a.age.bypass=1;
  REQUIRE(chipnomadQueueProjectRefresh(s.get()));
  render(9000);
  const float before=wear();
  CHECK(before>0);
  a.age.bypass=0;
  a.ageMix.level[0]=53;
  REQUIRE(chipnomadQueueProjectRefresh(s.get()));
  render(9000);
  CHECK(wear()>before);
  CHECK(wear(1)==0);
  render(9000);
  CHECK(wear()==0);
  render(9000);
  CHECK(wear()>before);
}

TEST_CASE_FIXTURE(AgeRig,"Age mix survives CCT and CNI including disabled amounts and defaults safely") {
  const char* cct="build/tests/age-mix.cct";
  const char* cni="build/tests/age-mix.cni";
  trigger(0,0);
  auto& a=p.instruments[0].chip.sample;
  CHECK(a.ageMix.originalSound());
  a.ageMix={{42,-60,100,7}};
  REQUIRE(projectSave(&p,cct)==0);
  REQUIRE(instrumentSave(&p,cni,0)==0);
  AgeRig copy;
  auto& loaded=copy.p.instruments[0].chip.sample;
  REQUIRE(projectLoad(&copy.p,cct)==0);
  for (int i=0;i<4;++i) CHECK(loaded.ageMix.level[i]==a.ageMix.level[i]);
  loaded.ageMix={};
  REQUIRE(instrumentLoad(&copy.p,cni,0)==0);
  for (int i=0;i<4;++i) CHECK(loaded.ageMix.level[i]==a.ageMix.level[i]);
  std::ifstream in(cni);
  std::string source(std::istreambuf_iterator<char>(in),{});
  in.close();
  const std::string line="- AMBR age mix: 42 -60 100 7";
  const auto pos=source.find(line);
  REQUIRE(pos!=std::string::npos);
  for (auto invalid:{"- AMBR age mix: 101 32 52 3","- AMBR age mix: 70 -101 20 30",
                     "- AMBR age mix: 10 5 5","- AMBR age mix: 1 2 3 4 5"}) {
    std::ofstream(cni)<<std::string(source).replace(pos,line.size(),invalid);
    REQUIRE(instrumentLoad(&copy.p,cni,0)==0);
    CHECK(loaded.ageMix.originalSound());
  }
  a.ageMix=SampleAgeMix::original();
  REQUIRE(instrumentSave(&p,cni,0)==0);
  std::ifstream old(cni);
  std::string legacy(std::istreambuf_iterator<char>(old),{});
  CHECK(legacy.find("- AMBR age mix:")==std::string::npos);
  loaded.ageMix={};
  REQUIRE(instrumentLoad(&copy.p,cni,0)==0);
  CHECK(loaded.ageMix.originalSound());
  CHECK(loaded.age.amount==100);
  old.close();
  std::remove(cni);
  std::remove(cct);
}

TEST_CASE_FIXTURE(AgeRig,"Age Freeze pins independent hits and phases across loops, releases and resets") {
  auto& inst=p.instruments[0];
  auto& a=inst.chip.sample;
  a.slice=4;
  a.ageMix={{100,70,50,80}};
  trigger(0,0); trigger(0,1); trigger(0,2,1); trigger(0,3,1);
  trigger(1,3);
  trigger(0,4); trigger(0,5,1); trigger(0,6); trigger(0,7); trigger(0,8);
  trigger(1,4);
  begin();
  render(3*9000+1500);
  const auto status=*chipnomadGetPlaybackStatus(s.get());
  auto current=touch::findAgeTarget(inst,0,status,1,0,0);
  CHECK(current.track==1); CHECK(current.chop==1); CHECK(current.wear==doctest::Approx(first));
  const auto second=touch::findAgeTarget(inst,0,status,1,0,1);
  CHECK(second.track==0); CHECK(second.chop==2);
  CHECK(second.wear>0);
  SampleAgeFreeze held{};
  REQUIRE(chipnomadCaptureAge(s.get(),0,held));
  CHECK_FALSE(chipnomadCaptureAge(s.get(),-1,held));
  CHECK(held.active(a));
  inst.ageFreeze=held;
  const auto choice=touch::findAgeTarget(inst,0,status,0,0,0);
  CHECK(choice.track==0); CHECK(choice.chop==2);
  CHECK(std::abs(choice.wear-second.wear)<.002f);
  CHECK(choice.key==second.key);
  CHECK(touch::nextHeldChop(inst,choice)==1);
  const auto one=touch::findAgeTarget(inst,0,status,0,1,0);
  CHECK(one.chop==1);
  REQUIRE(chipnomadQueueProjectRefresh(s.get()));
  render(9000);
  CHECK(wear()==one.wear); CHECK(std::abs(wear(1)-current.wear)<.002f);
  render(9000);
  CHECK(wear()==choice.wear);
  CHECK(chipnomadGetPlaybackStatus(s.get())->lastAge[0].phaseKey==choice.key);
  inst.ageFreeze={};
  REQUIRE(chipnomadQueueProjectRefresh(s.get()));
  render(9000);
  CHECK(wear()>0);
  render(9000);
  CHECK(wear()>one.wear);
  inst.ageFreeze.reset++;
  REQUIRE(chipnomadQueueProjectRefresh(s.get()));
  render(9000);
  CHECK(wear()==0);
  inst.ageFreeze=held;
  REQUIRE(chipnomadQueueProjectRefresh(s.get()));
  chipnomadQueuePlaybackStop(s.get());
  REQUIRE(chipnomadQueuePlaybackStartSong(s.get(),0,0,1));
  render(1500);
  CHECK(wear()==one.wear);
  a.slice=8;
  CHECK_FALSE(inst.ageFreeze.active(a));
  REQUIRE(chipnomadQueueProjectRefresh(s.get()));
  render(9000);
  CHECK(wear()==0);
}

TEST_CASE("Age Freeze captures the full 8 by 128 grid with no instrument leakage") {
  auto m=std::make_unique<SampleAgeMemory>();
  const SampleAgeSettings age{100,2,0};
  for (int pass=0;pass<2;++pass) {
    for (int t=0;t<8;++t) for (int c=0;c<128;++c) {
      m->hit(t,127,c,100,2,0,1500);
    }
    m->advance();
  }
  SampleAgeFreeze f{};
  CHECK_FALSE(m->capture(126,f,&age));
  REQUIRE(m->capture(127,f,&age));
  const double decay=std::exp2(-1./384);
  const double expected=(1.-(1.-first*decay)*(1.-first))*decay;
  for (int t=0;t<8;++t) {
    CHECK(f.last[t]==128);
    for (int c=0;c<128;++c)
      CHECK(std::abs(SampleAgeFreeze::wear(f.hit[t][c])-expected)<.002);
  }
  m->begin();
  CHECK_FALSE(m->capture(127,f,&age));
}

TEST_CASE_FIXTURE(AgeRig,"Age held state survives CCT and CNI with region 128 and a real WAV") {
  auto& inst=p.instruments[0];
  auto& a=inst.chip.sample;
  const char* wav="build/tests/age-source.wav";
  const char* song="build/tests/age-held.cct";
  const char* patch="build/tests/age-held.cni";
  a.slice=sampleEncodeSlice(sliceModeEqual,128);
  snprintf(a.path,sizeof(a.path),"%s",wav);
  char error[128]{};
  REQUIRE(sampleSaveWav16(&a,wav,error,sizeof(error))==0);
  trigger(0,0);
  auto& f=inst.ageFreeze;
  f.layout=SampleAgeFreeze::identify(a);
  f.hit[0][0]=SampleAgeFreeze::pack(333,.68f);
  f.hit[7][127]=SampleAgeFreeze::pack(0xffffffu,1.f);
  f.returning[7][3]=1u<<31;
  a.age={100,9,0,1,6,8};
  f.last[7]=128;
  f.last[0]=1;
  REQUIRE(projectSave(&p,song)==0);
  REQUIRE(instrumentSave(&p,patch,0)==0);
  AgeRig copy;
  for (int mode:{0,1}) {
    REQUIRE((mode ? instrumentLoad(&copy.p,patch,0):projectLoad(&copy.p,song))==0);
    auto& other=copy.p.instruments[0];
    CHECK(other.chip.sample.data!=nullptr);
    CHECK(other.ageFreeze.active(other.chip.sample));
    CHECK(other.ageFreeze.hit[7][127]==0xffffffffu);
    CHECK(other.ageFreeze.hit[0][0]==f.hit[0][0]);
    CHECK(other.ageFreeze.last[7]==128);
    CHECK(other.ageFreeze.returning[7][3]==(1u<<31));
    CHECK(other.chip.sample.age.timed==1);
    CHECK(other.chip.sample.age.duration==6);
    CHECK(other.chip.sample.age.back==8);
    CHECK(other.chip.sample.age.recovery==9);
    CHECK(other.ageFreeze.last[0]==1);
    auto target=touch::findAgeTarget(other,0,*chipnomadGetPlaybackStatus(copy.s.get()),7,0,0);
    CHECK(target.chop==128); CHECK(target.wear==1.f);
    other.ageFreeze={};
  }
  std::remove(wav); std::remove(song); std::remove(patch);
}

TEST_CASE_FIXTURE(AgeRig,"Age Print renders only the selected manual chop and leaves the source intact") {
  auto& inst=p.instruments[0];
  auto& a=inst.chip.sample;
  a.slice=sampleEncodeSlice(sliceModeAuto,3);
  a.sliceBounds[1]=317;
  a.sliceBounds[2]=1307;
  a.ageMix={{64,37,48,57}};
  std::fill_n(a.data+317,990,12345);
  const std::vector<int16_t> original(a.data,a.data+a.frameCount);
  touch::AgePrint print;
  print.source=0;
  REQUIRE(print.prepare(a,{0,2,.81f,4321})==nullptr);
  CHECK(print.audio.frameCount==990);
  REQUIRE(print.audio.data!=a.data);
  CHECK(std::all_of(print.audio.data,print.audio.data+990,[](auto x){return x==12345;}));
  const char* root="build/tests";
  std::filesystem::create_directories("build/tests/samples/Recordings");
  REQUIRE(print.write(root));
  CHECK_FALSE(print.install(inst));
  auto& dest=p.instruments[7];
  REQUIRE(dest.type==InstrumentType::none);
  REQUIRE(print.install(dest));
  CHECK(dest.type==InstrumentType::Sample);
  auto& b=dest.chip.sample;
  REQUIRE(b.frameCount==990);
  CHECK(b.sampleRate==a.sampleRate); CHECK(b.channels==a.channels);
  CHECK(b.age.amount==0); CHECK(b.slice==0);
  CHECK(dest.volume==201);
  CHECK_FALSE(std::equal(b.data,b.data+b.frameCount,original.begin()+317));
  CHECK(std::equal(original.begin(),original.end(),a.data));
  InstrumentSample loaded{};
  char error[128]{};
  REQUIRE(sampleLoadWav16(print.path,&loaded,error,sizeof(error))==0);
  std::unique_ptr<int16_t,decltype(&std::free)> decoded(loaded.data,std::free);
  CHECK(loaded.frameCount==b.frameCount);
  CHECK(std::equal(b.data,b.data+b.frameCount,decoded.get()));
  CHECK(std::string(root)+"/"+b.path==print.path);
  std::remove(print.path);
}

TEST_CASE_FIXTURE(AgeRig,"Age Print honors trims, stereo, equal slice 128, guards and phase repeatability") {
  auto& a=p.instruments[0].chip.sample;
  a.frameCount/=2; a.channels=2; a.sampleRate=44100;
  a.trimFirst=64; a.trimLast=1984;
  a.ageMix={{35,10,5,100}};
  for (unsigned i=0;i<a.frameCount;i++) a.data[i*2+1]=-2000;
  touch::AgePrint left,right;
  touch::AgeTarget hit{7,0,.79f,811};
  CHECK(left.prepare(a,{7,0,0,811})!=nullptr);
  a.age.bypass=1;
  CHECK(left.prepare(a,hit)!=nullptr);
  a.age.bypass=0;
  REQUIRE(left.prepare(a,hit)==nullptr);
  CHECK(left.audio.frameCount==1920);
  REQUIRE(right.prepare(a,hit)==nullptr);
  REQUIRE(samplePrintAge(left.audio,hit.wear,hit.key));
  REQUIRE(samplePrintAge(right.audio,hit.wear,hit.key));
  CHECK(std::equal(left.audio.data,left.audio.data+3840,right.audio.data));
  CHECK(left.audio.data[95]!=left.audio.data[94]);
  a.slice=sampleEncodeSlice(sliceModeEqual,128);
  CHECK(left.prepare(a,hit)!=nullptr);
  hit.chop=128;
  REQUIRE(left.prepare(a,hit)==nullptr);
  CHECK(left.audio.frameCount==15);
  a.sliceBounds[127]=3000;
  a.sliceBounds[1]=32;
  CHECK(left.prepare(a,hit)!=nullptr);
  a.ageMix={};
  CHECK(left.prepare(a,hit)!=nullptr);
}

TEST_CASE("Age Time reaches 64 bars independently of hit count and can return") {
  auto m=std::make_unique<SampleAgeMemory>();
  SampleAgeSettings a{100,0,0,1,6,0};
  REQUIRE(m->timeHit(0,0,0,a)==0);
  REQUIRE(m->timeHit(7,127,127,a)==0);
  for (int tick=1;tick<=96*64;++tick) {
    m->advance();
    if (tick==96*32) REQUIRE(m->timeHit(0,0,1,a)==0);
    if (tick%6==0)
      REQUIRE(m->timeHit(0,0,0,a)==doctest::Approx(tick/(96.*64)));
    if (tick%384==0)
      REQUIRE(m->timeHit(7,127,127,a)==doctest::Approx(tick/(96.*64)));
  }
  CHECK(m->timeWear(0,0,1,a)==.5f);
  for (int i=0;i<96;++i) m->advance();
  CHECK(m->timeWear(0,0,0,a)==1.f);
  m->begin();
  CHECK(m->timeWear(0,0,0,a)==0.f);
  a.duration=0; a.back=2;
  m->timeHit(0,0,0,a);
  for (int i=0;i<192;++i) m->advance();
  CHECK(m->timeWear(0,0,0,a)==.5f);
  SampleAgeFreeze held{};
  REQUIRE(m->capture(0,held,&a));
  CHECK(held.returning[0][0]==1);
  m->resume(0,held,&a);
  for (int i=0;i<96;++i) m->advance();
  CHECK(m->timeWear(0,0,0,a)==0.f);
  for (int i=0;i<48;++i) m->advance();
  CHECK(m->timeWear(0,0,0,a)==.5f);
}

TEST_CASE("Age Hits recovery can be disabled or take 256 bars") {
  auto m=std::make_unique<SampleAgeMemory>();
  m->hit(0,0,0,100,8,0,0);
  m->hit(0,0,1,100,9,0,0);
  for (int i=0;i<96*256;++i) m->advance();
  CHECK(m->hit(0,0,0,100,8,0,0)==doctest::Approx(first*.5));
  CHECK(m->hit(0,0,1,100,9,0,0)==doctest::Approx(first));
}

TEST_CASE_FIXTURE(AgeRig,"Age Time advances across sixteen loops of a four bar phrase") {
  auto& a=p.instruments[0].chip.sample.age;
  a={100,0,0,1,6,0};
  p.tickRate=64;
  for (int t=0;t<2;++t) {
    p.phrases[t].length=64;
    trigger(t,0);
  }
  for (int row=8;row<64;row+=8) trigger(1,row);
  begin(8000);
  render(125);
  for (int lap=1;lap<=16;++lap) {
    CAPTURE(lap);
    render(384*125,500);
    auto* status=chipnomadGetPlaybackStatus(s.get());
    for (int t=0;t<2;t++) {
      CHECK(wear(t)==doctest::Approx(lap/16.));
      CHECK(status->lastAge[t].wear==doctest::Approx(lap/16.));
    }
  }
  chipnomadQueuePlaybackStop(s.get());
  REQUIRE(chipnomadQueuePlaybackStartSong(s.get(),0,0,1));
  render(125);
  CHECK(wear()==0.f);
}

TEST_CASE_FIXTURE(AgeRig,"Age Time changes a sustained voice without another attack and Freeze holds it") {
  auto& inst=p.instruments[0];
  auto& a=inst.chip.sample;
  a.age={100,0,0,1,0,0};
  a.loopMode=1;
  for (unsigned i=0;i<a.frameCount;i++) a.data[i]=(i&4) ? 8192:-8192;
  trigger(0,0);
  p.phrases[0].length=64;
  begin();
  auto energy=[](const std::vector<float>& frames) {
    double sum=0;
    for (auto v:frames) sum+=v*v;
    return sum/frames.size();
  };
  render(1500);
  double dry=energy(render(6*1500));
  render(42*1500);
  auto reading=[&]{ return chipnomadGetPlaybackStatus(s.get())->lastAge[0].wear; };
  CHECK(reading()==doctest::Approx(.5));
  CHECK(wear()==0.f);
  REQUIRE(chipnomadCaptureAge(s.get(),0,inst.ageFreeze));
  const float frozen=SampleAgeFreeze::wear(inst.ageFreeze.hit[0][0]);
  CHECK(frozen==doctest::Approx(.5).epsilon(.005));
  REQUIRE(chipnomadQueueProjectRefresh(s.get()));
  render(24*1500);
  CHECK(reading()==doctest::Approx(.5).epsilon(.005));
  inst.ageFreeze={};
  REQUIRE(chipnomadQueueProjectRefresh(s.get()));
  render(48*1500);
  CHECK(reading()>.98f);
  double aged=energy(render(6*1500));
  CHECK(dry>0.000001);
  CHECK(aged<dry*.05);
  CHECK(wear()==0.f);
  a.age.bypass=1;
  REQUIRE(chipnomadQueueProjectRefresh(s.get()));
  render(3000);
  CHECK(energy(render(6*1500))>dry*.90);
  a.age.bypass=0;
  ++inst.ageFreeze.reset;
  REQUIRE(chipnomadQueueProjectRefresh(s.get()));
  render(1500);
  CHECK(reading()<.02f);
}

TEST_CASE_FIXTURE(AgeRig,"Age Time loads older instruments and stores duration and recovery") {
  const char* file="build/tests/time-age.cni";
  auto& a=p.instruments[0].chip.sample.age;
  a={78,9,1,1,8,9};
  REQUIRE(instrumentSave(&p,file,0)==0);
  AgeRig copy;
  auto& loaded=copy.p.instruments[0].chip.sample.age;
  REQUIRE(instrumentLoad(&copy.p,file,0)==0);
  CHECK(loaded.timed==1);
  CHECK(loaded.duration==8);
  CHECK(loaded.recovery==9);
  CHECK(loaded.back==9);
  CHECK(loaded.bypass==1);
  std::ifstream in(file);
  std::string text(std::istreambuf_iterator<char>(in),{});
  in.close();
  const std::string line="- AMBR clock: 1 8 9 9";
  auto pos=text.find(line);
  REQUIRE(pos!=std::string::npos);
  for (auto replacement:{"","- AMBR clock: 1 9 9 9","- AMBR clock: 1 8 20 9","- AMBR clock: 1 8"}) {
    auto other=text;
    other.replace(pos,line.size(),replacement);
    std::ofstream(file)<<other;
    REQUIRE(instrumentLoad(&copy.p,file,0)==0);
    CHECK(loaded.timed==0);
    CHECK(loaded.duration==6);
    CHECK(loaded.back==0);
    CHECK(loaded.recovery==3);
  }
  std::remove(file);
}

TEST_CASE("Age Digital has a finer low range and preserves the strongest setting") {
  const auto dry=ageResponse({{0,0,0,0}},48000);
  const auto half=ageResponse({{0,0,50,0}},48000);
  const auto full=ageResponse({{0,0,100,0}},48000);
  double d=0,f=0;
  for (size_t i=0;i<dry.size();++i) {
    d+=std::abs(half[i]-dry[i]);
    f+=std::abs(full[i]-dry[i]);
  }
  CHECK(f>1.);
  CHECK(d/f==doctest::Approx(.25).epsilon(.002));
}

TEST_CASE("Age Unstable increases delay movement while limiting dips") {
  SampleAgeDSP fx;
  InstrumentSample sample{};
  sample.age.amount=100;
  sample.ageMix={{0,0,0,100}};
  fx.start(sample,1.f,48000.f,888);
  float low=1.f,high=0.f;
  // Channel ratio measures fractional delay independently of level changes.
  float shortest=1000.f,longest=0.f;
  for (int i=0;i<144000;++i) {
    float x[2]={1.f,i/144000.f};
    fx.process(x);
    if (i<5000) continue;
    low=std::min(low,x[0]); high=std::max(high,x[0]);
    float delay=i-x[1]/x[0]*144000.f;
    shortest=std::min(shortest,delay); longest=std::max(longest,delay);
  }
  CHECK(low>.60f); CHECK(high<=1.f);
  CHECK(longest-shortest>240.f);
}
} // namespace

TEST_CASE_FIXTURE(AgeRig,"Age Hits stays recovered at the old 24-bit wrap, including Freeze and recovery edits") {
  auto m=std::make_unique<SampleAgeMemory>();
  m->begin();
  auto& sample=p.instruments[0].chip.sample;
  sample.age={100,8,0}; // even the longest half-life has elapsed many times
  m->last[0].instrumentPlusOne=1;
  for (int region=0;region<5;++region) m->hit(0,0,region,100,8,0,1000);
  m->hit(7,0,127,100,9,0,1000);
  const unsigned wrap=1u<<24;
  for (unsigned i=0;i<wrap-2;++i) m->advance();
  for (int i=0;i<4;++i) {
    m->updateReadings(p);
    CHECK(m->last[0].wear==0.f);
    CHECK(m->hit(0,0,i+1,100,8,0,1000)==0.f);
    if (i==1) {
      SampleAgeFreeze held{};
      REQUIRE(m->capture(0,held,&sample.age));
      CHECK(SampleAgeFreeze::wear(held.hit[0][0])==0.f);
      CHECK(m->hit(0,0,5,100,0,750,1000)==0.f);
    }
    if (i==2) {
      // A new hit just before wrap still recovers from its exact Drift offset.
      CHECK(m->hit(0,0,5,100,0,0,1000)==doctest::Approx(first*std::exp2(-.25/96.)));
    }
    m->advance();
  }
  CHECK(m->hit(7,0,127,100,9,0,1000)==doctest::Approx(first));
  auto next=std::make_unique<Project>(p);
  next->instruments[0].chip.sample.age.recovery=9;
  m->reconcile(p,*next);
  CHECK(m->hit(0,0,0,100,9,0,1000)==0.f);
}
