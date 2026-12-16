#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <complex>
#include <cstdint>
#include <vector>

namespace touch {
// Offline soft masks. Hann windows with half overlap sum to one, including
// the two padded end frames. Send the residual to Other for reconstruction.
class StemSplit {
  using C=std::complex<float>;
  static constexpr int N=1024, H=N/2;
  C roots[H];
  float window[N], history[H+1]{};
  void fft(C* a,bool inverse=false) const {
    for (int i=1,j=0;i<N;i++) {
      int bit=H;
      while (j&bit) { j^=bit; bit>>=1; }
      j^=bit;
      if (i<j) std::swap(a[i],a[j]);
    }
    for (int h=1;h<N;h*=2)
      for (int i=0;i<N;i+=2*h)
        for (int j=0;j<h;j++) {
          C w=roots[j*H/h];
          C t=a[i+j+h]*(inverse?std::conj(w):w);
          a[i+j+h]=a[i+j]-t;
          a[i+j]+=t;
        }
  }
public:
  std::array<std::vector<int16_t>,4> pcm;
  StemSplit(const int16_t* src,int frames,int channels,int rate) {
    for (auto& out:pcm) out.resize(frames*channels);
    for (int i=0;i<N;i++) {
      float phase=6.28318530718f*i/N;
      window[i]=.5f-.5f*std::cos(phase);
      if (i<H) roots[i]=std::polar(1.f,-phase);
    }
    C x[2][N],work[N];
    float mask[3][H+1],tail[3][2][H]{};
    for (int pos=-H;pos<frames;pos+=H) {
      for (int ch=0;ch<channels;ch++) {
        for (int j=0;j<N;j++) {
          int i=pos+j;
          x[ch][j]=i>=0 && i<frames ? window[j]*src[i*channels+ch]:0.f;
        }
        fft(x[ch]);
      }
      for (int k=0;k<=H;k++) {
        C l=x[0][k],r=x[channels-1][k];
        float f=float(rate)*k/N;
        float mag=std::sqrt(std::norm(l)+std::norm(r));
        float attack=std::max(0.f,(mag-history[k]*1.3f)/(mag+1.f));
        history[k]=std::max(mag,history[k]*.86f);
        float center=std::norm(l+r)/(2*mag*mag+1);
        mask[0][k]=attack*(f<160?.48f:.94f);
        float left=1-mask[0][k];
        mask[1][k]=left/(1+std::pow(f/170.f,4.f));
        mask[2][k]=(left-mask[1][k])*center*center/(1+std::pow(f/4300.f,6.f));
      }
      for (int ch=0;ch<channels;ch++)
        for (int b=0;b<3;b++) {
          for (int k=0;k<N;k++) work[k]=x[ch][k]*mask[b][std::min(k,N-k)];
          fft(work,true);
          for (int j=0;j<H;j++) {
            int i=pos+j;
            if (i>=0 && i<frames) {
              int idx=i*channels+ch;
              pcm[b][idx]=std::clamp(std::lround((work[j].real()+tail[b][ch][j])/N),-32768L,32767L);
              if (b==2) pcm[3][idx]=std::clamp(src[idx]-pcm[0][idx]-pcm[1][idx]-pcm[2][idx],-32768,32767);
            }
            tail[b][ch][j]=work[j+H].real();
          }
        }
    }
  }
};
}
