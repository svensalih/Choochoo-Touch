#pragma once
#include "touch_panel.h"
#include "synth/instrument_eq.h"
#include <cmath>

namespace touch {
// Coordinates are shared by the SDL plot and the touch handler. The plot is
// inset, so the extreme frequencies remain reachable with Android gestures.
struct EQGraph {
  int left,right,top,bottom;
  explicit EQGraph(const Surface& p) : left(p.width*14/100),right(p.width-p.width/12),
    top(p.y(2)+p.width/24),bottom(p.y(9)-p.width/24) {}
  static float normalized(float hz) {
    return std::log10(std::clamp(hz,20.f,20000.f)/20.f)/3.f;
  }
  static float hz(float ratio) {
    return 20.f*std::pow(1000.f,std::clamp(ratio,0.f,1.f));
  }
  int x(float frequency) const { return left+int(std::lround((right-left)*normalized(frequency))); }
  int y(float db) const {
    return top+int(std::lround((bottom-top)*(15.f-std::clamp(db,-15.f,15.f))/30.f));
  }
  int frequency(int px) const { return int(std::lround(hz(float(px-left)/std::max(1,right-left)))); }
  int gain(int py) const { return 30-scale(py-top,bottom-top+1,60); }
  int nearest(const InstrumentEQ& eq,int selected,int px,int py) const {
    int best=selected;
    auto distance=[&](int i) {
      auto& b=eq.bands[i];
      int dx=px-x(b.frequency),dy=py-y(instrumentEQGainDb(b.gain));
      return dx*dx+dy*dy;
    };
    for (int i=0;i<3;i++) if (distance(i)<distance(best)) best=i;
    return best;
  }
};
inline unsigned eqVisit=0;
struct EQDisplay {
  InstrumentEQ eq;
  int band,rate;
  bool bypass;
  const float* stereo;
};
EQDisplay displayEQ();
}
