#pragma once
#include "project.h"
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace touch {
// Same reproducible draws as manual Humanize. A rest or a changed selection
// never renumbers later hits, and the two dimensions use different streams.
inline int stepDraw(uint32_t seed,int row,int stream,int low,int high) {
  uint32_t x=seed+0x9e3779b9u*uint32_t(1+row*8+stream);
  x=(x^(x>>16))*0x7feb352du;
  x=(x^(x>>15))*0x846ca68bu;
  x^=x>>16;
  return low+int((uint64_t(x)*unsigned(high-low+1))>>32);
}

// Editor only. Save ordinary fine offsets and levels, never a running generator.
struct PatternHuman {
  int amount=0;
  bool opened=false,softOnly=false,bypass=false;
  uint32_t take=0;
  void open(bool hasSoft) {
    if (opened) return;
    opened=true;
    amount=50;
    softOnly=hasSoft;
  }
  // The mean of two independent draws favors small changes near the pulse.
  int variation(int row,int stream,int span) const {
    const auto seed=50u+take;
    const int sum=stepDraw(seed,row,stream,-1000,1000)+stepDraw(seed,row,stream+1,-1000,1000);
    return int(std::lround(sum*span/2000.));
  }
  int micros(int row) const { return variation(row,0,amount*120); }
  int level(int row,int value,int base,int low) const {
    const int span=value*16*amount/10000;
    int minLevel=1,maxLevel=PHRASE_VOLUME_MAX;
    // Preserve the existing Accent distinction even at small contrasts.
    if (low<base) {
      const int mid=(base+low)/2;
      if (value==low) maxLevel=mid;
      else minLevel=mid+1;
    }
    return std::clamp(value+variation(row,3,span),minLevel,maxLevel);
  }
};
} // namespace touch
