#pragma once
#include "project.h"
#include "insert_fx.h"

namespace touch::fxValues {
inline bool groove(FXId cmd) { return cmd==fxGRV || cmd==fxGGR; }

inline int grooveIndex(int value) {
  // Same mask as the original GRV/GGR handlers, including legacy values.
  return value & (PROJECT_MAX_GROOVES-1);
}

inline bool plays(const Project& p,int index) {
  // Zero ticks skip a row. A terminator before the first positive speed
  // (or a whole cycle of zeroes) stops playback.
  for (auto tick:p.grooves[grooveIndex(index)].speed) {
    if (tick==EMPTY_VALUE_8) break;
    if (tick) return true;
  }
  return false;
}

inline bool stops(const Project& p,FXCell cell) {
  return groove(cell.command) && !plays(p,cell.value);
}

inline int nextUsed(const Project& p,int current) {
  for (int i=1;i<PROJECT_MAX_GROOVES;++i)
    if (plays(p,current+i)) return grooveIndex(current+i);
  return -1;
}

inline bool makeup(const Project& p,int track,FXId cmd) {
  if (track<0 || track>=PROJECT_MAX_TRACKS || (cmd!=fxF14 && cmd!=fxF24)) return false;
  return p.trackInserts[track][cmd==fxF24].module==insertCompressor;
}

inline bool bipolar(FXId cmd) {
  return cmd==fxLST || cmd==fxREP || cmd==fxPIT || cmd==fxPBN || cmd==fxSPT ||
         cmd==fxVOL || cmd==fxFIN || cmd==fxPRD || cmd==fxVSL;
}
inline int display(FXCell cell) {
  if (groove(cell.command)) return grooveIndex(cell.value);
  return bipolar(cell.command) ? int(int8_t(cell.value)):int(cell.value);
}
} // namespace touch::fxValues
