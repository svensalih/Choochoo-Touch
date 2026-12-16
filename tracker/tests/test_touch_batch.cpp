#include "doctest.h"
#include "touch_batch.h"
TEST_CASE("Batch fill, humanize, timing and EQ respect noncontiguous selection") {
  Phrase ph; phraseClear(&ph);
  touch::Batch b;
  b.range(15,0); b.mask^=1<<4;
  b.op=touch::BatchOp::fill;
  b.apply(ph.rows,120);
  for (int i=0;i<16;++i) CHECK(ph.rows[i].note==(i%4 || i==4 ? 255:48));
  b.op=touch::BatchOp::timing; b.delta=-2; b.apply(ph.rows,120);
  b.op=touch::BatchOp::humanize; b.jitter=2; b.velocity=0; b.apply(ph.rows,120);
  CHECK(ph.rows[8].timing>=-4); CHECK(ph.rows[8].timing<=0);
  CHECK(ph.rows[8].volume==100);
  CHECK(ph.rows[4].timing==0);
  b.op=touch::BatchOp::eq;
  instrumentEQDefaults(&b.eq); b.eq.bands[1].gain=8;
  b.apply(ph.rows,120);
  CHECK(ph.rows[8].noteEQ.gain[1]==8);
  CHECK(ph.rows[4].noteEQ.gain[1]==0);
  b.op=touch::BatchOp::fill; b.fill=5; b.fx={fxSPT,244};
  ph.rows[8].fx[0]={fxPAN,22}; b.apply(ph.rows,120);
  CHECK(ph.rows[8].fx[0].command==fxPAN);
  CHECK(ph.rows[12].fx[0].value==244);
}

#include "touch_stems.h"
TEST_CASE("Batch stem masks reconstruct unaligned mono and stereo clips") {
  for (int channels:{1,2}) {
    int frames=16037;
    std::vector<int16_t> input(frames*channels);
    for (int i=0;i<frames;i++) {
      int v=8000*std::sin(i*.009)+4000*std::sin(i*.13);
      input[i*channels]=v;
      if (channels==2) input[i*channels+1]=v+3000*std::sin(i*.88);
    }
    touch::StemSplit result(input.data(),frames,channels,48000);
    double energy[4]{};
    int worst=0;
    for (size_t i=0;i<input.size();i++) {
      int sum=0;
      for (int b=0;b<4;b++) {
        int value=result.pcm[b][i];
        sum+=value; energy[b]+=double(value)*value;
      }
      worst=std::max(worst,std::abs(input[i]-sum));
    }
    CHECK(worst==0);
    for (auto v:energy) CHECK(v>0);
    CHECK(energy[1]>energy[2]);
  }
}
