#include "doctest.h"
#include "chipnomad_lib.h"
#include "project_utils.h"
#include "synth/sample_age.h"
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

TEST_CASE_FIXTURE(AgeRig,"Age displays independent last attacks and recovery after two bars") {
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
  CHECK(status->lastAge[0].percent==std::lround(100*wear()));
  CHECK(status->lastAge[0].percent>=65);
  CHECK(status->lastAge[1].instrumentPlusOne==1);
  CHECK(status->lastAge[1].percent==0);
  const double after=1.-(1.-wear())*(1.-first);
  render(32*9000);
  CHECK(wear()==doctest::Approx(after*.25));
}

TEST_CASE_FIXTURE(AgeRig,"Age renders independent track stems with identical histories identically") {
  p.tracksCount=2;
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
} // namespace
