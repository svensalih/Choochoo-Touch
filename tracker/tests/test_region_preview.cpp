#include "doctest.h"
#include "region_preview.h"
#include <vector>
#include <cmath>

namespace {
struct RegionFixture {
  std::vector<int16_t> pcm=std::vector<int16_t>(16384,12000);
  InstrumentSample s{};
  SampleVoice voice{};
  RegionPreview preview;
  RegionFixture() {
    voice.init(48000);
    s.frameCount=8192; s.sampleRate=48000; s.channels=1; s.data=pcm.data(); s.end=255;
  }
  int run(int frames) {
    std::vector<float> out(frames*2);
    return preview.render(voice,out.data(),frames);
  }
};

TEST_CASE_FIXTURE(RegionFixture,"Region plays untrimmed audio at source rate and stays stopped after edits") {
  s.sampleRate=24000;
  s.loopMode=1; s.loopStart=150; s.stretchMode=1;
  sampleSliceInitEven(&s,sliceModeEqual,4);
  REQUIRE(preview.begin(s,48000,false));
  CHECK(run(256)==128);
  CHECK(run(16127)==8191);
  CHECK(run(1)==-1);
  REQUIRE(preview.update(s,true));
  CHECK(run(128)==-1);
}

TEST_CASE_FIXTURE(RegionFixture,"Region repeats only selected stereo frames and preserves period across buffers") {
  s.channels=2; s.start=64; s.end=127; s.loopStart=110;
  const int a=sampleMarkerToStartFrame(s.frameCount,s.start);
  const int b=sampleMarkerToEndFrame(s.frameCount,s.end);
  std::fill(pcm.begin(),pcm.end(),0);
  for (int i=a;i<b;++i) {
    pcm[2*i]=i<(a+b)/2 ? 12000:-12000;
    pcm[2*i+1]=-pcm[2*i];
  }
  REQUIRE(preview.begin(s,48000,true));
  std::vector<float> out(2*(b-a));
  CHECK(preview.render(voice,out.data(),b-a)==a);
  CHECK(out[600]>.25f);
  CHECK(out[601]<-.25f);
  CHECK(out[out.size()-2]>.25f);
  for (int i=1;i<=53;++i)
    CHECK(run(233)==a+(233*i)%(b-a));
  REQUIRE(preview.update(s,false));
  CHECK(run(b-a)==-1);
}

TEST_CASE_FIXTURE(RegionFixture,"Region moves only if the cursor falls outside the latest live boundaries") {
  REQUIRE(preview.begin(s,48000,true));
  CHECK(run(800)==800);
  s.start=10;
  REQUIRE(preview.update(s,true));
  CHECK(run(300)==1100);
  for (int i=0;i<100;++i) {
    s.start=i;
    REQUIRE(preview.update(s,true));
  }
  int a=sampleMarkerToStartFrame(s.frameCount,s.start);
  CHECK(run(1000)==a+1000);
  s.end=106;
  REQUIRE(preview.update(s,true));
  CHECK(run(32)==a+32);
  s.start=0; s.end=64;
  REQUIRE(preview.update(s,false));
  CHECK(run(32)==-1);
}

TEST_CASE_FIXTURE(RegionFixture,"Region rejects invalid audio and cannot follow an unrelated sample") {
  s.start=s.end;
  CHECK_FALSE(preview.begin(s,48000,false));
  s.start=0;
  CHECK_FALSE(preview.begin(s,0,true));
  s.frameCount=1;
  REQUIRE(preview.begin(s,48000,true));
  CHECK(run(64)==0);
  ++s.data;
  CHECK_FALSE(preview.update(s,false));
  CHECK(run(64)==0);
  preview.clear();
  CHECK_FALSE(preview.matches(pcm.data()));
}
}

TEST_CASE_FIXTURE(RegionFixture,"Frame-exact selection shorter than one legacy step loops at its real length") {
  s.trimFirst=4102; s.trimLast=4109;
  REQUIRE(preview.begin(s,48000,true));
  CHECK(run(703)==4105);
  ++s.trimFirst;
  REQUIRE(preview.update(s,true));
  CHECK(run(603)==4108);
}
