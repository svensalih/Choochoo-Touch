#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace touch {
// Interleaved 16-bit PCM. One gain for both channels preserves the stereo image.
// Skip peaks below -50 dBFS and cap boost at +18 dB for quiet room noise.
inline bool normalizeTake(int16_t* pcm,size_t count) {
  if (!pcm || !count) return false;
  int peak=0;
  for (size_t i=0;i<count;++i) peak=std::max(peak,std::abs(int(pcm[i])));
  constexpr int target=29204; // round(32768 * 10^(-1/20))
  if (peak<104 || peak==target) return false;
  double gain=std::min(7.943282347,double(target)/peak);
  for (size_t i=0;i<count;++i) pcm[i]=int16_t(std::lround(pcm[i]*gain));
  return true;
}
}
