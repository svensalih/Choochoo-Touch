#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>

namespace sendGain {
// The mixer and old project files use integer percentages. Keep the existing
// transfer functions and the FX byte's truncation exactly as recorded.
inline float mixer(int percent, bool perceptual) {
  if (!perceptual) return percent / 100.0f;
  if (!percent) return 0.0f;
  return powf(10.0f, -36.0f * (100 - percent) / 2000.0f);
}

inline float fromCell(uint8_t value, bool perceptual) {
  return mixer(value * 100 / 255, perceptual);
}

// Only the touch slider is linear in signal amplitude. Direct number entry
// still reaches every byte, including aliases for the same mixer percentage.
inline uint8_t fromSlider(int position, bool perceptual) {
  if (position <= 0) return 0;
  if (position >= 255) return 255;
  const float gain = position / 255.0f;
  const float percent = perceptual ? 100.0f + log10f(gain) * (2000.0f / 36.0f) : gain * 100;
  int p = std::clamp(int(std::lround(percent)), 1, 100);
  return uint8_t((p * 255 + 99) / 100);
}
}
