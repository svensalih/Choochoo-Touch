#pragma once
#include "project_instruments.h"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

// Impulses, decaying test tones and broadband noise. No sound files.
namespace tempo_fixture {
struct Signal {
  InstrumentSample s{};
  std::vector<int16_t> pcm;
  explicit Signal(int rate=44100,double seconds=12,int channels=1):
      pcm(size_t(std::lround(rate*seconds))*channels) {
    s.channels=channels; s.sampleRate=rate; s.frameCount=pcm.size()/channels;
    s.end=255; s.data=pcm.data(); s.speedPercent=100;
  }
  void add(int i,double value) {
    const auto v=int16_t(std::clamp(pcm[i*s.channels]+value,-32767.,32767.));
    pcm[i*s.channels]=v;
    if (s.channels==2) pcm[i*2+1]=-v;
  }
  void noise(double level) {
    uint32_t seed=32;
    for (uint32_t i=0;i<s.frameCount;++i) {
      seed=1664525u*seed+1013904223u;
      add(i,level*(seed/2147483648.-1));
    }
  }
  void pulses(double bpm,double offset=0,double end=1e6,int strength=14000,double jitter=0) {
    const int limit=std::min(double(s.frameCount),end*s.sampleRate);
    for (int n=0;;++n) {
      const auto t=offset+60*n/bpm+jitter*std::sin(n*2.39);
      const int start=int(std::lround(t*s.sampleRate));
      if (start>=limit) break;
      for (int i=std::max(0,start);i<std::min(limit,start+int(s.sampleRate/10));++i) {
        const double seconds=double(i-start)/s.sampleRate;
        add(i,strength*std::exp(-seconds*50)*std::cos(seconds*6.28318530718*105));
      }
    }
  }
};
}
