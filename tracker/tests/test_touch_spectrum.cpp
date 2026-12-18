#include "doctest.h"
#include "touch_spectrum.h"
#include <vector>

TEST_CASE("Mix spectrum locates stereo tones including signals with reversed polarity") {
  touch::MixSpectrum spectrum;
  std::vector<float> audio(2*kSpectrumFrames);
  for (int rate:{44100,48000}) for (int bin:{8,85,900}) {
    float hz=float(rate)*bin/kSpectrumFrames;
    for (int i=0;i<kSpectrumFrames;i++) {
      audio[2*i]=.5f*std::sin(6.28318530718f*i*bin/kSpectrumFrames);
      audio[2*i+1]=-audio[2*i];
    }
    spectrum.update(audio.data(),rate);
    int peak=int(std::max_element(spectrum.levels,spectrum.levels+spectrum.bins)-spectrum.levels);
    CHECK(peak==int(touch::EQGraph::normalized(hz)*spectrum.bins));
    CHECK(spectrum.levels[peak]==doctest::Approx(1.f-6.02f/72.f).epsilon(.005));
  }
  std::fill(audio.begin(),audio.end(),0.f);
  for (int i=0;i<25;i++) spectrum.update(audio.data(),48000);
  for (float bar:spectrum.levels) CHECK(bar<.003);
}

TEST_CASE("EQ plot matches measured stereo filter response including non-default bandwidth") {
  InstrumentEQ eq;
  instrumentEQDefaults(&eq);
  eq.bands[0]={EQShape::lowShelf,90,13,38};
  eq.bands[1]={EQShape::bell,1520,-21,66};
  eq.bands[2]={EQShape::highShelf,9400,7,50};
  for (int rate:{44100,48000}) {
    for (int hz:{25,90,200,730,1520,3700,9400,15000,19500}) {
      InstrumentEQFilter filter;
      filter.init(rate);
      filter.configure(eq);
      std::vector<float> stereo(2*rate);
      for (int i=0;i<rate;++i) stereo[2*i]=.1*std::sin(6.283185307179586*hz*i/rate);
      filter.process(stereo.data(),rate);
      double sum=0;
      for (int i=rate/2;i<rate;++i) sum+=stereo[2*i]*stereo[2*i];
      double db=10*std::log10(sum/(rate*.0025));
      CAPTURE(rate); CAPTURE(hz);
      CHECK(std::abs(db-instrumentEQResponseDb(eq,hz,rate))<.06);
    }
  }
}

TEST_CASE("EQ extreme edits remain finite and bypass fades to unfiltered input") {
  InstrumentEQFilter filter;
  filter.init(44100);
  InstrumentEQ eq;
  instrumentEQDefaults(&eq);
  uint8_t active=0;
  float signal[512];
  for (int i=0;i<100;i++) {
    auto& band=eq.bands[1];
    band.frequency=(i&1) ? 20:20000;
    band.q=96;
    band.gain=(i&1) ? -30:30;
    filter.update(&eq,active,true);
    CHECK(filter.fading());
    std::fill_n(signal,512,.05f);
    filter.process(signal,70);
    filter.process(signal+140,186);
    CHECK_FALSE(filter.fading());
    for (auto v:signal) REQUIRE(std::isfinite(v));
  }
  filter.update(nullptr,active,true);
  CHECK(filter.fading());
  std::fill_n(signal,512,.05f);
  filter.process(signal,256);
  CHECK_FALSE(active);
  CHECK_FALSE(filter.fading());
  CHECK(signal[511]==.05f);
}
