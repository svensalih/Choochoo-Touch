#include "doctest.h"
#include "touch_root.h"
#include "key_fixture.h"
#include <thread>

namespace {
using namespace touch::music;
using namespace key_fixture;
const std::atomic<bool> running{false};

TEST_CASE("Musical Key offers the matching pair or declines a large tuning offset") {
  for (auto kind:{base,detuned,overtones,noise,anti,weakTonic,dominant,relative,shifted}) {
    PCM sample(12000,kind==anti ? 2:1);
    for (int ref=0;ref<24;++ref) {
      CAPTURE(int(kind));
      CAPTURE(ref);
      sample.fill(ref,kind);
      const auto result=detect(Input::copy(sample.s),running);
      if (kind==shifted) {
        CHECK(result.state==State::tuning);
        CHECK(result.count==0);
        continue;
      }
      const int major=ref<12 ? ref:(ref+3)%12;
      REQUIRE(result.count>=2);
      CHECK(result.choices[0].root==major);
      CHECK(result.choices[0].scale==EvolveKey::Major);
      CHECK(result.choices[1].root==(major+9)%12);
      CHECK(result.choices[1].scale==EvolveKey::Minor);
      if (result.count==3) {
        CHECK(result.state==State::uncertain);
        CHECK(result.choices[2]!=result.choices[0]);
        CHECK(result.choices[2]!=result.choices[1]);
      }
    }
  }
}

TEST_CASE("Musical Key uses only the exact trim and rejects split keys, silence, noise and stationary pitch") {
  PCM sample(12000,1,40),other;
  const auto analyze=[&] { return detect(Input::copy(sample.s),running); };
  CHECK(analyze().state==State::weak);
  uint32_t seed=720;
  for (auto& v:sample.pcm) { seed=1664525u*seed+1013904223u; v=int16_t((seed>>17)-16384); }
  CHECK(analyze().count==0);
  for (size_t i=0;i<sample.pcm.size();++i)
    sample.pcm[i]=int16_t(20000*std::sin(6.28318530718*440*i/sample.s.sampleRate));
  CHECK(analyze().state==State::sparse);
  sample.fill(0); other.fill(6);
  std::copy(other.pcm.begin(),other.pcm.end(),sample.pcm.begin()+other.pcm.size());
  CHECK(analyze().state==State::split);
  sample.s.trimFirst=other.pcm.size();
  sample.s.trimLast=sample.s.frameCount;
  sample.s.pitch=-12; sample.s.speedPercent=50;
  auto input=Input::copy(sample.s);
  REQUIRE(input.count==20);
  CHECK(input.matches(sample.s));
  CHECK(analyze().choices[0].root==6);
  sample.pcm[0]^=1;
  CHECK(input.matches(sample.s));
  sample.pcm[input.start[input.count-1]+input.frames-1]^=1;
  CHECK_FALSE(input.matches(sample.s));
  sample.s.trimLast=sample.s.trimFirst+19199;
  CHECK(analyze().state==State::shortClip);
  sample.s.trimLast++;
  CHECK(Input::copy(sample.s).count==8);
}
TEST_CASE("Musical Key analysis bounds work and PCM ownership across sample rates") {
  for (int rate:{8000,44100,48000,96000,192000}) {
    PCM sample(rate,2,60);
    sample.fill(5,anti);
    auto input=Input::copy(sample.s);
    REQUIRE(input.count==40);
    CHECK(input.pcm.size()<=3072000);
    for (int i=0;i<input.count;++i) {
      CHECK(input.start[i]+input.frames<=input.last);
      if (i) CHECK(input.start[i]>=input.start[i-1]+input.frames);
    }
    const std::atomic<bool> stop{true};
    CHECK(detect(input,stop).count==0);
    std::fill(sample.pcm.begin(),sample.pcm.end(),0);
    CHECK_FALSE(input.matches(sample.s));
    const auto result=detect(input,running);
    CHECK(result.count>=2);
    CHECK(result.choices[0].root==5);
    input.pcm.pop_back();
    CHECK(detect(input,running).count==0);
  }
}

TEST_CASE("Musical Key quick close, reopen and manual override suppress stale analysis") {
  PCM sample,other;
  sample.fill(5); other.fill(7);
  touch::root::Editor ed;
  ed.open(0,sample.s); ed.start(0,sample.s);
  ed.close();
  ed.open(1,other.s); ed.start(1,other.s);
  for (int i=0;i<5000 && ed.status==ed.working;++i) {
    std::this_thread::sleep_for(std::chrono::milliseconds(1));
    ed.poll();
  }
  REQUIRE(ed.keyView);
  CHECK(ed.pick==-1);
  CHECK(ed.keys.choices[0].root==7);
  CHECK_FALSE(ed.apply(1,other.s));
  ed.start(1,other.s);
  ed.choose(7,2);
  CHECK(ed.apply(1,other.s));
  CHECK(other.s.rootMidi==62);
  CHECK_FALSE(ed.poll());
  CHECK_FALSE(ed.keyView);
}
}
