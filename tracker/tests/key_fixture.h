#pragma once
#include "project_instruments.h"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

// The same independent banks of simultaneous test frequencies as
// tools/ambr_key_study/probe.cjs. No files, songs or audio device needed.
namespace key_fixture {
enum Kind { base,detuned,overtones,noise,anti,weakTonic,dominant,relative,shifted };
struct PCM {
  InstrumentSample s{};
  std::vector<int16_t> pcm;
  explicit PCM(int rate=12000,int channels=1,int windows=20):
      pcm(size_t((rate+2)/5)*windows*channels) {
    s.channels=channels;
    s.frameCount=pcm.size()/channels;
    s.sampleRate=rate;
    s.end=255;
    s.data=pcm.data();
    s.speedPercent=100;
  }
  void fill(int id,Kind kind=base) {
    const int size=(s.sampleRate+2)/5;
    const int major[]={0,2,4,5,7,9,11},minor[]={0,2,3,5,7,8,10};
    const double level[]={1.7,.48,1,.6,1.18,.5,.32},weak[]={1,.9,.95,1,1.1,.95,.9},
                 strong[]={1,.5,.75,.35,1.9,.45,.3},harmonics[]={1,.7,.44,.22};
    const double tune=kind==detuned ? .28:kind==shifted ? .56:0.;
    std::vector<float> x(size);
    for (int i=0;i<int(s.frameCount)/size;++i) {
      uint32_t seed=id*10000+i;
      const auto random=[&] { seed=1664525u*seed+1013904223u; return seed/4294967296.; };
      for (auto& v:x) v=kind==noise ? float(.16*(2*random()-1)):0;
      seed=(id+1)*3571+i*271+29;
      for (int j=0;j<7;++j) {
        double gain=kind==weakTonic ? weak[j]:kind==dominant ? strong[j]:level[j];
        if (kind==relative) gain=j==(id>=12 ? 2:5) ? 2.4:.6;
        const double amplitude=.085*gain*(.12+std::pow(random(),1.3));
        const int degree=id>=12 ? minor[j]:major[j];
        const double hz=220*std::exp2((id%12+degree-9+tune)/12.);
        for (int k=0;k<(kind==overtones ? 4:1);++k) {
          const double w=6.283185307179586*hz*(k+1)/s.sampleRate,coeff=2*std::cos(w);
          double v=amplitude*harmonics[k]*std::sin(w),u=0;
          for (auto& value:x) {
            value+=v;
            const double next=coeff*v-u;
            u=v; v=next;
          }
        }
      }
      for (int k=0;k<size;++k) {
        const auto v=int16_t(std::lround(32767*std::clamp(x[k],-1.f,1.f)));
        const auto n=(i*size+k)*s.channels;
        pcm[n]=v;
        if (s.channels==2) pcm[n+1]=kind==anti ? -v:v;
      }
    }
  }
};
} // namespace key_fixture
