// Isolate Preview 30's actual single-note decision. No audio files or app state.
#include "touch_root_detect.h"
#include <cassert>
#include <cstdio>

int main() {
  using namespace touch::root;
  constexpr int hz=48000;
  constexpr double tau=6.283185307179586;
  std::atomic<bool> stop(false);
  std::vector<int16_t> pcm(4*hz);
  InstrumentSample s{};
  s.data=pcm.data(); s.frameCount=pcm.size(); s.sampleRate=hz;
  s.channels=1; s.end=255;
  auto probe=[&](const char* label, int expected=-1) {
    const auto input=Input::copy(s);
    auto result=detect(input,stop);
    std::printf("%-26s windows=%zu ms=%d rootMidi=%d\n",label,
      input.frames ? input.pcm.size()/input.frames:0,input.frames*1000/hz,result.midi);
    if (expected>=0) assert(result.midi==expected);
    assert(!s.rootMidi);
  };
  probe("silence",0);
  for (size_t i=0;i<pcm.size();++i) pcm[i]=int16_t(12000*std::sin(tau*440*i/hz));
  probe("single sine 440 Hz",69);
  for (size_t i=0;i<pcm.size();++i) {
    const auto t=double(i)/hz;
    pcm[i]=int16_t(5000*(std::sin(tau*261.626*t)+std::sin(tau*329.628*t)+std::sin(tau*391.995*t)));
  }
  probe("stationary triad");
  for (size_t i=0;i<pcm.size();++i) {
    const auto f=i<pcm.size()/2 ? 440.:523.251;
    pcm[i]=int16_t(12000*std::sin(tau*f*i/hz));
  }
  probe("two stationary sections",0);
  s.trimFirst=0; s.trimLast=hz;
  probe("trim inside first",69);
  s.trimFirst=3*hz; s.trimLast=4*hz;
  probe("trim inside second",72);
  s.trimFirst=s.trimLast=0;
  // A strong independent tone can hide a chord from this detector.
  for (size_t i=0;i<pcm.size();++i) {
    const auto t=double(i)/hz;
    pcm[i]=int16_t(14000*std::sin(tau*110*t)+1800*(std::sin(tau*261.626*t)+
      std::sin(tau*329.628*t)+std::sin(tau*391.995*t)));
  }
  probe("loud bass plus triad");
}
