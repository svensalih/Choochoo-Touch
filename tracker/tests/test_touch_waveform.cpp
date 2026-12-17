#include "doctest.h"
#include "waveform_display.h"
#include "touch_waveform.h"

TEST_CASE("Sample waveform includes right-only, left-only and opposite-phase stereo peaks") {
  uint8_t pixels[4*33]{};
  Bitmap bitmap{1,1,4,33,pixels,nullptr};
  touch::WaveLayers layers{}; layers.wave=&bitmap;
  const int16_t pcm[]={
    0,32767, 0,-32768,
    32767,0, -32768,0,
    32767,-32768, -32768,32767,
    0,0, 0,0
  };
  renderPCM16Preview(&bitmap,pcm,0,8,2);
  for (int x=0;x<3;++x) {
    auto col=layers.column(x);
    CHECK(col.first==0);
    CHECK(col.last==33);
    CHECK(col.active);
  }
  auto silent=layers.column(3);
  CHECK(silent.last-silent.first==1);
  // Inspect the last two frames only. Full-scale peaks must not survive zoom.
  renderPCM16Preview(&bitmap,pcm,6,8,2);
  for (int x=0;x<4;++x) CHECK(layers.column(x).last-layers.column(x).first==1);
}

TEST_CASE("Sample waveform refresh replaces a live capture and clears between slots") {
  uint8_t pixels[8*32]{};
  Bitmap bitmap{1,1,8,32,pixels,nullptr};
  touch::WaveLayers layers{}; layers.wave=&bitmap;
  const float live[]={1,-1,1,-1};
  renderFloatPreview(&bitmap,live,4);
  CHECK(layers.column(0).active);
  const int16_t take[]={32767,-32768};
  renderPCM16Preview(&bitmap,take,0,2,1);
  CHECK(layers.column(0).first==0);
  CHECK(layers.column(7).last==32);
  renderPCM16Preview(&bitmap,nullptr,0,0,1);
  for (int x=0;x<8;++x) {
    auto col=layers.column(x);
    CHECK(col.first==col.last);
    CHECK_FALSE(col.active);
  }
  renderPCM16Preview(&bitmap,take,1,2,1);
  CHECK(layers.column(0).first==31);
  CHECK(layers.column(0).active);
  pixels[31*8]=48;
  CHECK_FALSE(layers.column(0).active);
  CHECK(layers.column(0).last==32);
  CHECK(layers.mask(nullptr,0)==0);
}

TEST_CASE("Sample playhead tracks the visible source interval and hides on stop") {
  touch::WaveLayers layers{};
  layers.begin=48000;
  layers.endFrame=96000;
  CHECK(layers.playhead(1080)==-1);
  layers.frame=47999;
  CHECK(layers.playhead(1080)==-1);
  layers.frame=48000;
  CHECK(layers.playhead(1080)==0);
  layers.frame=72000;
  CHECK(layers.playhead(1080)==540);
  layers.frame=95999;
  CHECK(layers.playhead(1080)==1079);
  layers.frame=96000;
  CHECK(layers.playhead(1080)==-1);
  layers.begin=0;
  layers.endFrame=48000000;
  layers.frame=24000000;
  CHECK(layers.playhead(1440)==720);
  layers.frame=-1;
  CHECK(layers.playhead(1440)==-1);
}
