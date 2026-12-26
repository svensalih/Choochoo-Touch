#include "doctest.h"
#include "touch_tempo.h"
#include "touch_tempo_detect.h"
#include "tempo_fixture.h"
#include "project.h"
#include "project_utils.h"
#include <cstdio>
#include <memory>

namespace {
using namespace touch::tempo;
using tempo_fixture::Signal;
const std::atomic<bool> running(false);
Result analyze(const Signal& signal) { return detect(Input::copy(signal.s),running); }

TEST_CASE("Sample BPM measures regular impulses from 40 to 220 BPM at different sample rates") {
  for (int rate:{8000,11025,22050,44100,48000,96000,192000}) {
    CAPTURE(rate);
    for (double bpm:{40.,60.,80.,86.4,120.,137.5,160.,192.,220.}) {
      CAPTURE(bpm);
      Signal signal(rate,8,2);
      signal.pulses(bpm,.08);
      // The two channels have opposite polarity. Adding PCM would erase every hit.
      const auto result=analyze(signal);
      CHECK(result.state==State::found);
      CHECK(std::abs(result.bpm-bpm)<.1);
    }
  }
}

TEST_CASE("Sample BPM rejects silence, featureless noise, held pitch and insufficient evidence") {
  for (int rate:{8000,44100,96000}) {
    Signal signal(rate,2);
    CHECK(analyze(signal).bpm==0);
    signal.noise(12000);
    CHECK(analyze(signal).bpm==0);
    for (double freq:{55.,110.,440.}) {
      for (size_t i=0;i<signal.pcm.size();++i)
        signal.pcm[i]=int16_t(20000*std::sin(6.28318530718*freq*i/rate));
      CHECK(analyze(signal).bpm==0);
    }
    std::fill(signal.pcm.begin(),signal.pcm.end(),0);
    signal.pulses(80,.02);
    CHECK(analyze(signal).bpm==0); // three pulses
    signal.s.trimLast=rate;
    CHECK(analyze(signal).state==State::shortClip);
    signal.s.data=nullptr;
    CHECK_FALSE(Input::copy(signal.s).rate);
  }
}

TEST_CASE("Sample BPM uses exact frame trim and rejects inconsistent sections and stale PCM") {
  Signal signal(44100,12);
  signal.pulses(80,.03,6);
  signal.pulses(120,6.03);
  CHECK(analyze(signal).state==State::varies);
  auto& s=signal.s;
  s.trimFirst=17; s.trimLast=s.frameCount/2;
  s.pitch=7; s.speedPercent=50;
  CHECK(tenths(analyze(signal).bpm)==800);
  s.trimFirst=s.frameCount/2+27; s.trimLast=s.frameCount-3;
  const auto snapshot=Input::copy(s);
  CHECK(snapshot.matches(s));
  CHECK(tenths(detect(snapshot,running).bpm)==1200);
  signal.pcm[0]^=1;
  CHECK(snapshot.matches(s));
  signal.pcm[s.trimLast-1]^=1;
  CHECK_FALSE(snapshot.matches(s));
  CHECK(tenths(detect(snapshot,running).bpm)==1200);
  signal.pcm[s.trimLast-1]^=1;
  ++s.trimFirst;
  CHECK_FALSE(snapshot.matches(s));
  --s.trimFirst;
  CHECK(snapshot.matches(s));
  const std::atomic<bool> cancelled(true);
  CHECK_FALSE(detect(snapshot,cancelled).bpm);
}

TEST_CASE("Sample BPM separates excerpts, keeps bounded storage and tolerates timing variation") {
  Signal signal(48000,43);
  signal.pulses(86.4,.11,43,5000,.010);
  signal.noise(700);
  auto input=Input::copy(signal.s);
  REQUIRE(input.parts==3);
  CHECK(input.frames==8*48000);
  CHECK(input.start[2]+input.frames==signal.s.frameCount);
  CHECK(input.pcm.size()==24*48000);
  CHECK(std::abs(detect(input,running).bpm-86.4)<.15);
  input.pcm.pop_back();
  CHECK(detect(input,running).bpm==0);
  Signal high(192000,14,2);
  const auto bounded=Input::copy(high.s);
  CHECK(bounded.pcm.size()==4608000);
  for (int i=1;i<bounded.parts;++i) CHECK(bounded.start[i]>=bounded.start[i-1]+bounded.frames);
  for (double bpm:{60.,80.,120.,160.}) {
    Signal loop(44100,240/bpm);
    loop.pulses(bpm);
    CHECK(std::abs(analyze(loop).bpm-bpm)<.15);
  }
}

TEST_CASE("Sample BPM half, auto, double and 4/4 bars are independent non-accumulating drafts") {
  Draft d{86.4,12.};
  CHECK(d.value()==864);
  for (int i=0;i<3;++i) {
    d.confirm=true;
    d.choose(6,0);
    CHECK_FALSE(d.confirm);
    CHECK(d.value()==432);
  }
  d.choose(6,2);
  CHECK(d.value()==1728);
  d.choose(6,1);
  CHECK(d.value()==864);
  for (int c=0;c<5;++c) {
    d.choose(8,c);
    CHECK(d.value()==200*(1<<c));
  }
  d.choose(6,1);
  CHECK(d.value()==864);
  d={0.,2.};
  CHECK_FALSE(d.value());
  d.choose(8,0);
  CHECK(d.value()==1200);
  d.choose(8,4);
  CHECK(d.value()==1200); // out of range
  d.choose(6,1);
  CHECK(d.value()==1200); // no pulse available
  d={0.,240./86.4};
  d.choose(8,0);
  CHECK(d.value()==864);
}

TEST_CASE("Sample BPM round trips a fractional tempo in a normal project without new fields") {
  auto p=std::make_unique<Project>();
  auto q=std::make_unique<Project>();
  projectInitTouchSong(p.get());
  projectInitTouchSong(q.get());
  const auto old=p->tickRate;
  CHECK_FALSE(update(p->tickRate,0));
  CHECK_FALSE(update(p->tickRate,5001));
  CHECK(p->tickRate==old);
  REQUIRE(update(p->tickRate,864));
  CHECK_FALSE(update(p->tickRate,864));
  CHECK(std::abs(p->tickRate-34.56)<.00001);
  const char* path="touch_bpm_test.cct";
  REQUIRE(projectSave(p.get(),path)==0);
  REQUIRE(projectLoad(q.get(),path)==0);
  CHECK(projectValue(q->tickRate)==864);
  CHECK(std::abs(q->tickRate-p->tickRate)<.00001);
  std::remove(path);
  projectFree(p.get()); projectFree(q.get());
}
}

TEST_CASE("Sample BPM recovers masked pulse as an estimate without changing confident results") {
  for (double bpm:{72.,83.,86.4,97.,111.,130.,164.,186.}) {
    CAPTURE(bpm);
    for (int strength:{900,2250,6000,15000}) {
      CAPTURE(strength);
      Signal signal(24000,14,2);
      signal.bed();
      signal.pulses(bpm,.08,14,strength,.004);
      const auto result=analyze(signal);
      CHECK(result.state==(strength<6000 ? State::estimate:State::found));
      CHECK(std::abs(result.bpm-bpm)<.3);
    }
  }
}
