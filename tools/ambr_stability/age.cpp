// Isolated host measurement. Include the implementation to exercise the
// inlined per-frame DSP without exporting new symbols from the engine.
#if defined(__clang__) && defined(__linux__)
#include <math.h>
#if defined(__GLIBC__)
// Clang rejects the conflicting exception specs of glibc and open303's
// unused exp10. Isolate that declaration in this host benchmark only.
#define exp10 ambr_open303_exp10
#include "GlobalFunctions.h"
#undef exp10
#endif
#endif
#include "sample_voice.cpp"
#include <algorithm>
#include <ctime>
#include <cmath>
#include <cstring>
#include <cstdio>

int main() {
  constexpr int length=8192;
  float input[length][2],output[length][2];
  for (int i=0;i<length;++i) {
    input[i][0]=float((i*73+17)%21000-10500)/16384;
    input[i][1]=float((i*13+3)%16384-8192)/16384;
  }
  for (int mask:{1,2,4,8,15}) {
    InstrumentSample sample{};
    sample.age.amount=85;
    for (int i=0;i<4;++i) sample.ageMix.level[i]=mask&(1<<i) ? 80:0;
    SampleAgeDSP fx;
    double times[7]{};
    uint64_t hash=1469598103934665603ull;
    for (double& time:times) {
      const auto begin=std::clock();
      for (unsigned pass=0;pass<150;++pass) {
        const auto wear=float(pass%101)*.01f;
        fx.start(sample,wear,48000,pass*2654435761u);
        for (int i=0;i<length;++i) {
          if (i==2048) fx.move(sample,1.f-wear);
          if (i==4096 || i==6144) {
            sample.age.bypass=i==4096;
            fx.update(sample);
          }
          output[i][0]=input[i][0];
          output[i][1]=input[i][1];
          fx.process(output[i]);
        }
        // Check the entire first pass through all wear values. Include
        // a result from every later pass to keep the workload observable.
        for (int i=0;i<(&time==times ? length:1);++i) for (float value:output[i]) {
          if (!std::isfinite(value)) return 1;
          uint32_t bits;
          std::memcpy(&bits,&value,4);
          hash=(hash^bits)*1099511628211ull;
        }
      }
      time=1e9*(std::clock()-begin)/(CLOCKS_PER_SEC*double(length)*150);
    }
    std::sort(times,times+7);
    std::printf("mask=%d checksum=%llu median_ns=%.2f\n",mask,(unsigned long long)hash,times[3]);
  }
}
