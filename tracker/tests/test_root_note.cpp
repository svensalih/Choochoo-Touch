#include "doctest.h"
#include "project.h"
#include "project_utils.h"
#include "synth/sample_voice.h"
#include "touch_root.h"
#include <cstdio>
#include <cstring>
#include <fstream>
#include <memory>
#include <thread>

namespace {
using namespace touch::root;
struct RootPCM {
  std::vector<int16_t> pcm;
  InstrumentSample s{};
  explicit RootPCM(int rate=44100,int channels=1,int ms=500):pcm(rate*ms/1000*channels) {
    s.channels=channels;
    s.frameCount=pcm.size()/channels;
    s.sampleRate=rate;
    s.data=pcm.data();
    s.end=255;
    s.speedPercent=100;
    s.sustain=255;
  }
  template<class Wave> void fill(Wave wave) {
    for (unsigned i=0;i<s.frameCount;++i)
      for (int c=0;c<s.channels;++c)
        pcm[i*s.channels+c]=int16_t(wave(double(i)/s.sampleRate,c));
  }
  void tone(double hz) {
    fill([=](double t,int c) { return (c ? -1:1)*15000*std::sin(6.28318530718*t*hz); });
  }
  Estimate analyze() { return detect(Input::copy(s),std::atomic<bool>(false)); }
};

bool finish(Editor& editor) {
  for (int i=0;i<5000 && editor.status==Editor::working;++i) {
    if (editor.poll()) return true;
    std::this_thread::sleep_for(std::chrono::milliseconds(1));
  }
  return false;
}
}

TEST_CASE("Root Note uses file rate for bass, piano range, high notes and anti-phase stereo") {
  for (int rate:{8000,16000,22050,44100,48000,96000,192000}) {
    RootPCM x(rate,rate==48000 ? 2:1,220);
    for (int midi:{21,28,33,48,60,65,69,81,90,96}) {
      double f=440*std::exp2((midi-69)/12.);
      if (f>rate/5) continue;
      CAPTURE(rate); CAPTURE(midi);
      x.tone(f);
      auto found=x.analyze();
      CHECK(found.midi==midi);
      CHECK(std::abs(found.cents)<=3);
    }
  }
}

TEST_CASE("Root Note checks actual fundamental, tuning uncertainty and a fading harmonic sound") {
  RootPCM x;
  x.fill([](double t,int) {
    double phase=t*6.28318530718*130.81278;
    return (4500*std::sin(phase)+15000*std::sin(2*phase)+3500*std::sin(3*phase))*std::exp(-4*t);
  });
  CHECK(x.analyze().midi==48);
  for (int cents:{-42,35}) {
    x.tone(440*std::exp2(cents/1200.));
    auto value=x.analyze();
    CHECK(value.midi==69);
    CHECK(std::abs(value.cents-cents)<=2);
    CHECK(value.uncertain);
  }
  RootPCM right(48000,2);
  right.fill([](double t,int c){ return c ? 12000*std::sin(6.28318530718*55*t):0.; });
  CHECK(right.analyze().midi==33);
}

TEST_CASE("Root Note ignores silence, noise, short hits, chords and conflicting channels") {
  RootPCM x(44100,2);
  CHECK(x.analyze().midi==0);
  uint32_t seed=313;
  x.fill([&](double,int){ seed=seed*1664525u+1013904223u; return int(seed>>17)-16384; });
  CHECK(x.analyze().midi==0);
  x.fill([](double t,int){return t<.009 ? 16000*std::exp(-100*t):0.;});
  CHECK(x.analyze().midi==0);
  x.fill([](double t,int c){return 9000*std::sin(6.28318530718*(c?440:330)*t);});
  CHECK(x.analyze().midi==0);
  x.fill([](double t,int) {
    const double a=t*6.28318530718;
    return 6500*(std::sin(a*261.63)+std::sin(a*329.63)+std::sin(a*392));
  });
  CHECK(x.analyze().midi==0);
  x.fill([](double t,int) { return 8000*(std::sin(t*6.28318530718*440)+std::sin(t*6.28318530718*660)); });
  CHECK(x.analyze().midi==0);
  x.s.trimLast=100;
  CHECK(x.analyze().midi==0);
  x.s.data=nullptr;
  CHECK(x.analyze().midi==0);
}

TEST_CASE("Root Note uses trimmed audio even with pitch, slice and speed settings") {
  RootPCM x(48000,1,3000);
  x.fill([](double t,int){return 11000*std::sin(t*6.28318530718*(t>=1 && t<2 ? 349.228:220));});
  CHECK(x.analyze().midi==0);
  x.s.trimFirst=48000;
  x.s.trimLast=96000;
  x.s.pitch=17;
  x.s.fineTune=-30;
  x.s.slice=32;
  x.s.speedPercent=175;
  auto snapshot=Input::copy(x.s);
  CHECK(snapshot.pcm.size()<=5*48000*220/1000);
  CHECK(x.analyze().midi==65);
  x.s.trimFirst=x.s.trimLast=0;
  x.s.start=92; x.s.end=154;
  x.tone(220);
  CHECK(detect(snapshot,std::atomic<bool>(false)).midi==65);
  CHECK(detect(snapshot,std::atomic<bool>(true)).midi==0);
  CHECK(x.analyze().midi==57);
}

TEST_CASE("Root Note does not commit guesses, Cancel, unclear audio or stale results") {
  RootPCM x;
  Editor ed;
  x.s.rootMidi=42;
  ed.open(7,x.s);
  ed.start(7,x.s);
  REQUIRE(finish(ed));
  CHECK(ed.status==Editor::unclear);
  CHECK(ed.draft==42);
  CHECK_FALSE(ed.apply(7,x.s));
  x.tone(440);
  ed.open(7,x.s);
  ed.start(7,x.s);
  CHECK_FALSE(ed.apply(7,x.s));
  REQUIRE(finish(ed));
  CHECK(ed.draft==69);
  CHECK(ed.octave==4);
  CHECK(x.s.rootMidi==42);
  ed.close();
  CHECK_FALSE(ed.apply(7,x.s));
  ed.open(7,x.s);
  ed.start(7,x.s);
  ed.choose(7,5);
  ed.choose(10,4);
  CHECK(ed.selected(7,5));
  CHECK(ed.selected(10,4));
  CHECK_FALSE(ed.apply(3,x.s));
  x.s.trimFirst=100; x.s.trimLast=4000;
  CHECK_FALSE(ed.apply(7,x.s));
  x.s.trimFirst=x.s.trimLast=0;
  x.s.path[0]='x';
  CHECK_FALSE(ed.apply(7,x.s));
  x.s.path[0]=0;
  RootPCM replacement;
  replacement.s.rootMidi=42;
  CHECK_FALSE(ed.apply(7,replacement.s));
  CHECK(ed.apply(7,x.s));
  CHECK(x.s.rootMidi==65);
  ed.open(7,x.s);
  ed.choose(12,1);
  CHECK(ed.apply(7,x.s));
  CHECK(x.s.rootMidi==0);
}

TEST_CASE("Root Note retains octave and note in project and standalone instrument with legacy fallback") {
  auto p=std::make_unique<Project>();
  auto q=std::make_unique<Project>();
  projectInitTouchSong(p.get());
  projectInitTouchSong(q.get());
  auto& inst=p->instruments[7];
  REQUIRE(getInstrumentFunctions(InstrumentType::Sample).init(&inst)==0);
  auto& sample=inst.chip.sample;
  CHECK(sample.rootMidi==0);
  sample.rootMidi=65;
  sample.fineTune=8;
  sample.pitch=-2;
  const char* project="root_note_test.cct";
  const char* instrument="root_note_test.cni";
  REQUIRE(projectSave(p.get(),project)==0);
  REQUIRE(projectLoad(q.get(),project)==0);
  const auto& loaded=q->instruments[7].chip.sample;
  CHECK(loaded.rootMidi==65);
  CHECK(int(loaded.fineTune)==8);
  CHECK(int(loaded.pitch)==-2);
  REQUIRE(instrumentSave(p.get(),instrument,7)==0);
  REQUIRE(instrumentLoad(q.get(),instrument,9)==0);
  CHECK(q->instruments[9].chip.sample.rootMidi==65);
  std::ifstream input(instrument);
  std::string contents((std::istreambuf_iterator<char>(input)),{});
  input.close();
  const std::string tag="- AMBR root: 65";
  const auto position=contents.find(tag);
  REQUIRE(position!=std::string::npos);
  for (std::string key:{"-1","11","120","65bad","1234567890123456"}) {
    auto data=contents;
    data.replace(position,tag.size(),"- AMBR root: "+key);
    std::ofstream(instrument)<<data;
    REQUIRE(instrumentLoad(q.get(),instrument,9)==0);
    CHECK(q->instruments[9].chip.sample.rootMidi==0);
  }
  sample.rootMidi=0;
  REQUIRE(instrumentSave(p.get(),instrument,7)==0);
  REQUIRE(instrumentLoad(q.get(),instrument,9)==0);
  CHECK(q->instruments[9].chip.sample.rootMidi==0);
  std::remove(project);
  std::remove(instrument);
  projectFree(p.get());
  projectFree(q.get());
}

TEST_CASE("Root Note leaves original audio, cursor and playback rate unchanged") {
  RootPCM x(44100);
  x.tone(349.228);
  auto pcm=x.pcm;
  auto render=[&] {
    SampleVoice voice;
    voice.init(48000.f);
    voice.configure(&x.s,0,1,100,0,255,0,16000,0);
    voice.noteOn();
    std::vector<float> output(2400*2);
    voice.render(output.data(),2400);
    CHECK(std::abs(voice.playbackFrame()-2205.)<1.);
    return output;
  };
  auto before=render();
  REQUIRE(*std::max_element(before.begin(),before.end())>.01f);
  x.s.rootMidi=65;
  CHECK(render()==before);
  CHECK(x.pcm==pcm);
}

TEST_CASE("Sample music optional fields round trip CCT and CNI, rejecting malformed metadata") {
  auto p=std::make_unique<Project>(),q=std::make_unique<Project>();
  projectInitTouchSong(p.get());
  projectInitTouchSong(q.get());
  auto& inst=p->instruments[7];
  REQUIRE(getInstrumentFunctions(InstrumentType::Sample).init(&inst)==0);
  auto& s=inst.chip.sample;
  CHECK_FALSE(s.music.valid());
  s.rootMidi=54;
  s.music={4096222333u,740,86425,15};
  const char* cct="test_source_music.cct";
  const char* cni="test_source_music.cni";
  REQUIRE(projectSave(p.get(),cct)==0);
  REQUIRE(projectLoad(q.get(),cct)==0);
  const auto& loaded=q->instruments[7].chip.sample;
  CHECK(loaded.rootMidi==54);
  CHECK(loaded.music.source==s.music.source);
  CHECK(loaded.music.first==740);
  CHECK(loaded.music.milliBpm==86425);
  CHECK(loaded.music.key==15);
  REQUIRE(instrumentSave(p.get(),cni,7)==0);
  REQUIRE(instrumentLoad(q.get(),cni,9)==0);
  CHECK(q->instruments[9].chip.sample.music.milliBpm==86425);
  CHECK(q->instruments[9].chip.sample.music.key==15);
  std::ifstream in(cni);
  std::string contents((std::istreambuf_iterator<char>(in)),{});
  in.close();
  const std::string text="- AMBR music: 4096222333 740 86425 15";
  auto at=contents.find(text);
  REQUIRE(at!=std::string::npos);
  for (auto bad:{"1 0 0 25","123 0 2999 2","0 0 120000 0","123 5 100000 2x",
                 "123 0 500001 0","4294967296 0 90000 0","-1 0 0 1"}) {
    auto copy=contents;
    copy.replace(at,text.size(),std::string("- AMBR music: ")+bad);
    std::ofstream(cni)<<copy;
    REQUIRE(instrumentLoad(q.get(),cni,9)==0);
    CHECK_FALSE(q->instruments[9].chip.sample.music.valid());
    CHECK(q->instruments[9].chip.sample.rootMidi==54);
  }
  s.music={};
  REQUIRE(instrumentSave(p.get(),cni,7)==0);
  REQUIRE(instrumentLoad(q.get(),cni,9)==0);
  CHECK_FALSE(q->instruments[9].chip.sample.music.valid());
  std::remove(cni);
  std::remove(cct);
  projectFree(p.get());
  projectFree(q.get());
}
