// Cost of the real AMBR spectral primitive on a dense timeline, not a
// benchmark of the JS sketch, Android device or complete production path.
#include "touch_beat_chop.h"
#include <cassert>
#include <chrono>
#include <cstdio>
#include <cstdint>

int main() {
  using namespace touch;
  using namespace music::detail;
  std::atomic<bool> stop{false};
  volatile double keep=0;
  puts("Linux desktop, 16 s stereo PCM, 200 ms analysis, 40 ms hop, 3 runs");
  puts("Hz   count   scratchPCM(B)   knownFFTarrays(B)  median(ms)  max(ms)");
  for(int rate:{8000,44100,48000,96000,192000}) {
    music::Input in;
    in.rate=rate; in.frames=(rate+2)/5; in.count=1; in.channels=2;
    in.pcm.resize(in.stride());
    Spectrum fft(in.frames);
    std::vector<int16_t> pcm(rate*16*2);
    for(int i=0;i<16*rate;i++) {
      double z=0;
      for(double f:{165.,220.,277.18,329.63}) z+=std::sin(f*tau*i/rate);
      pcm[i*2]=int16_t(z*5200);
      pcm[i*2+1]=-pcm[i*2];
    }
    const size_t arrays=(fft.x.size()+fft.zero.size()+fft.im.size()+fft.re.size()+
                         fft.power.size()+fft.window.size())*sizeof(float);
    int count=0;
    double ms[3];
    for(double& elapsed:ms) {
      count=0;
      const auto t=std::chrono::steady_clock::now();
      for(int start=0;start+in.frames<=rate*16;start+=(rate+12)/25){
        std::copy_n(pcm.data()+2*start,in.stride(),in.pcm.data());
        auto f=fft.read(in,0,stop);
        auto p=profile(f,0.);
        keep+=p[count%12];
        ++count;
      }
      elapsed=std::chrono::duration<double,std::milli>(std::chrono::steady_clock::now()-t).count();
    }
    std::sort(ms,ms+3);
    printf("%d %d %zu %zu %.2f %.2f\n",rate,count,in.stride()*2,arrays,ms[1],ms[2]);
    assert(count==396 && keep>0);
  }
  // Existing algorithms, with and without a sharp attack, on and off the beat.
  InstrumentSample s{};
  s.end=255;s.sampleRate=12000;s.frameCount=24000;s.channels=1;
  std::vector<int16_t> pcm(s.frameCount);
  s.data=pcm.data();
  BeatChop bc;
  bc.music={1,0,120000,0};
  uint32_t points[128]{};
  assert(bc.cuts(s,3,points)==4 && points[2]==12000);
  puts("31e Beat vs Smart Beat at 120 BPM. Offset / transient / centre cut from Beat / from Smart (ms)");
  for(int offset:{-40,0,40,180}) for(bool impulse:{false,true}) {
    const unsigned at=12000+12*offset;
    for(unsigned i=0;i<s.frameCount;++i) {
      double x=0;
      for(double f:{220.,277.18,329.63}) x+=std::sin(f*tau*i/12000.*(i<at?1:std::exp2(5./12)));
      pcm[i]=int16_t(x*3900);
    }
    if(impulse) pcm[at]=30000;
    auto adjusted=BeatChop::attack(s,points[2],6000);
    printf("%d %d 1000 %.2f\n",offset,impulse,adjusted/12.);
    assert(adjusted>=11520 && adjusted<=12480);
  }
}
