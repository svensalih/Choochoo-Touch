#pragma once
#include <cmath>
#include <cstdio>

namespace touch::tempo {
// Project tick rate is stored as a float, 24 ticks per quarter note.
// Quantize once at the UI boundary. Preserve the integer keypad and tap tempo.
inline int tenths(double bpm) {
  return bpm>=3. && bpm<=500. ? int(std::lround(10*bpm)):0;
}
inline int projectValue(float rate) {
  return std::isfinite(rate) && rate>=1 && rate<=200 ? int(std::lround(rate*25.)):0;
}
inline const char* text(int value) {
  static char buf[24];
  if (value%10) std::snprintf(buf,sizeof(buf),"%d.%d BPM",value/10,value%10);
  else std::snprintf(buf,sizeof(buf),"%d BPM",value/10);
  return buf;
}
inline bool update(float& tickRate,int value) {
  if (value<30 || value>5000) return false;
  const float next=value%10 ? value/25.f:(value/10)*.4f;
  if (tickRate==next) return false;
  tickRate=next;
  return true;
}

struct Draft {
  double detected=0,seconds=0;
  int ratio=1,bars=0;
  bool confirm=false;
  int byBars(int count) const {
    return seconds>0 ? tenths(240.*count/seconds):0;
  }
  int byRatio(int choice) const {
    return tenths(detected*(choice==0 ? .5:choice==2 ? 2.:1.));
  }
  int value() const { return bars ? byBars(bars):byRatio(ratio); }
  void choose(int row,int column) {
    if (row==6 && column>=0 && column<3 && byRatio(column)) {
      ratio=column;
      bars=0;
    } else if (row==8 && column>=0 && column<5 && byBars(1<<column)) {
      bars=1<<column;
    } else return;
    confirm=false;
  }
};
} // namespace touch::tempo
