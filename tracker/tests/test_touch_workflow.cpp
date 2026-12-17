#include <initializer_list>
#include "doctest.h"
#include "touch_export.h"
#include "touch_instrument_return.h"

TEST_CASE("Sample return requires the same track, song row, chain row and phrase") {
  touch::InstrumentReturn target{12,7,1,3,2,8};
  CHECK(target.matches(1,3,2,7));
  CHECK_FALSE(target.matches(0,3,2,7));
  CHECK_FALSE(target.matches(1,4,2,7));
  CHECK_FALSE(target.matches(1,3,1,7));
  CHECK_FALSE(target.matches(1,3,2,8));
  CHECK_FALSE(touch::InstrumentReturn{}.matches(1,3,2,7));
}

TEST_CASE("Trim export borrows the correct interleaved frames and leaves the source intact") {
  int16_t pcm[512]{};
  for (int channels:{1,2}) {
    InstrumentSample sample{};
    sample.data=pcm;
    sample.channels=channels;
    sample.frameCount=256;
    sample.start=20;
    sample.end=99;
    auto view=sample;
    REQUIRE(touch::wavRegion(view));
    CHECK(view.data==pcm+20*channels);
    CHECK(view.frameCount==80);
    CHECK(sample.frameCount==256);
    CHECK(sample.data==pcm);
    view=sample;
    view.start=0;
    view.end=255;
    CHECK(touch::wavRegion(view));
    CHECK(view.frameCount==256);
    view.start=128;
    view.end=50;
    CHECK_FALSE(touch::wavRegion(view));
    view=sample;
    view.data=nullptr;
    CHECK_FALSE(touch::wavRegion(view));
  }
}
