// Isolate the FFT work at the proposed ceiling. No IO, chroma or rendering.
#include <signalsmith-linear/fft.h>
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <vector>

int main() {
  using Clock=std::chrono::steady_clock;
  double checksum=0.;
  for(int rate:{44100,48000,96000,192000}) {
    const int frames=rate/5;
    int n=1;
    while(n<frames) n*=2;
    signalsmith::linear::SimpleFFT<float> fft(n);
    std::vector<float> x(n),zero(n),re(n),im(n);
    for(int i=0;i<frames;++i) x[i]=std::sin(6.28318530718*220*i/rate);
    std::vector<double> elapsed;
    for(int rep=0;rep<12;++rep) {
      auto start=Clock::now();
      for(int j=0;j<80;++j) {
        x[0]=float(j)*.0001f;
        fft.fft(x.data(),zero.data(),re.data(),im.data());
        checksum+=re[j%64];
      }
      auto delta=std::chrono::duration<double,std::milli>(Clock::now()-start).count();
      if(rep) elapsed.push_back(delta);
    }
    std::sort(elapsed.begin(),elapsed.end());
    std::printf("rate=%6d n=%5d PCM_bytes=%d 80_FFT_median_ms=%.2f\n",rate,n,
                40*2*frames*2,elapsed[5]);
  }
  return std::isfinite(checksum) ? 0:1;
}
