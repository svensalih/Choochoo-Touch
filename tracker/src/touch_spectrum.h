#pragma once
#include "chipnomad_lib.h"
#include "touch_eq.h"
#include <signalsmith-linear/fft.h>
#include <cmath>

namespace touch {
// UI only. Pack left/right into the real/imaginary inputs of one FFT.
// Summing the powers at +k and -k avoids cancellation for anti-phase audio.
class MixSpectrum {
  static constexpr int n=kSpectrumFrames;
  signalsmith::linear::SimpleFFT<float> fft{n};
  float window[n],left[n],right[n],re[n],im[n];
public:
  static constexpr int bins=96;
  float levels[bins]{};
  MixSpectrum() {
    for (int i=0;i<n;++i) window[i]=.5f-.5f*std::cos(6.28318530718f*i/n);
  }
  void update(const float* stereo,int rate) {
    for (int i=0;i<n;i++) {
      left[i]=stereo[2*i]*window[i];
      right[i]=stereo[2*i+1]*window[i];
    }
    fft.fft(left,right,re,im);
    float power[bins]{};
    for (int k=1;k<n/2;k++) {
      float hz=float(rate)*k/n;
      if (hz<20 || hz>20000) continue;
      int b=std::min(bins-1,int(EQGraph::normalized(hz)*bins));
      float e=re[k]*re[k]+im[k]*im[k]+re[n-k]*re[n-k]+im[n-k]*im[n-k];
      power[b]=std::max(power[b],e*(4.f/(n*n)));
    }
    for (int b=0;b<bins;++b) {
      float db=10*std::log10(std::max(1.e-9f,power[b]));
      levels[b]=std::max(levels[b]*.78f,std::clamp((db+72.f)/72.f,0.f,1.f));
    }
  }
};
}
