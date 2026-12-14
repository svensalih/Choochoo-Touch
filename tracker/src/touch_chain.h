#pragma once
#include "project.h"

namespace touch {
inline int sampleRoot(const PitchTable& table) {
  const int root=4*table.octaveSize;
  return root<table.length ? root:0;
}

struct ChainCopy {
  bool ready=false;
  ViewMode mode{};
  Chain chain{};
  Pattern pattern{};

  bool capture(const Project& p,int ref) {
    if (ref<0 || ref>=(p.viewMode==ViewMode::simplified ? PROJECT_MAX_PATTERNS:PROJECT_MAX_CHAINS))
      return false;
    mode=p.viewMode;
    if (mode==ViewMode::simplified) pattern=p.patterns[ref];
    else chain=p.chains[ref];
    return ready=true;
  }

  int destination(const Project& p,int row,int track,bool duplicate) const {
    if (!ready || mode!=p.viewMode || track<0 || track>=p.tracksCount || row<0 || row>=PROJECT_MAX_LENGTH)
      return -1;
    if (duplicate) {
      ++row;
      while (row<PROJECT_MAX_LENGTH && p.song[row][track]!=EMPTY_VALUE_16) ++row;
    }
    return row<PROJECT_MAX_LENGTH && p.song[row][track]==EMPTY_VALUE_16 ? row:-1;
  }
};
}
