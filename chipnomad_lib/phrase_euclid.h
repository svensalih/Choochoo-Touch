#pragma once
#include "project.h"
#include <algorithm>
#include <cstdlib>

namespace evolveFill {
// Fixed written hits and legal gaps are disjoint. Only reorder the gaps.
// The grid spans the sounding cycle, even for a sparse selection.
struct Euclid {
  enum Match : uint8_t { Off, Exact, Adapted, KeptCurrent };
  Match match=Off;
  uint8_t turn=0;

  static bool pulse(int n,int k,int r,int i) {
    return (((n+i-r)%n)*k)%n<k;
  }

  // With the same number of hits, smaller squared circular gaps mean
  // smaller variance. Include the gap through the end of the phrase.
  static int cost(int n,StepMask own,const uint8_t* ranks,int add) {
    int first=-1,last=-1,total=0;
    for (int i=0;i<n;++i) if (own.has(i) || (ranks[i] && ranks[i]<=add)) {
      if (first<0) first=i;
      else total+=(i-last)*(i-last);
      last=i;
    }
    const int wrap=n+first-last;
    return total+wrap*wrap;
  }

  // Producer only. Decide once at peak density. Recovery removes the same
  // additions in reverse. No reranking, search or allocation in playback.
  void arrange(int n,StepMask own,int sources,uint8_t* ranks,int count,int extra,uint8_t rhythm) {
    *this={};
    const int add=std::min(count,extra);
    if (!rhythm || !add || !sources || n<1) return;
    const int k=sources+add;
    const bool automatic=rhythm==FillSettings::Auto;
    const int start=automatic ? 0:(rhythm-FillSettings::Manual)%n;
    int best=-1;
    for (int r=start;r<(automatic ? n:start+1);++r) {
      int fixed=0,free=0;
      for (int i=0;i<n;++i) if (pulse(n,k,r,i)) {
        fixed+=own.has(i);
        free+=ranks[i]!=0;
      }
      const int overlap=fixed+std::min(add,free);
      if (overlap>best) { best=overlap; turn=uint8_t(r); }
      if (best==k) break;
    }
    bool target[PHRASE_STEPS]{};
    int distance[PHRASE_STEPS];
    std::fill_n(distance,n,n);
    auto place=[&](int i) {
      for (int j=0;j<n;++j) if (ranks[j]) {
        const int d=std::abs(i-j);
        distance[j]=std::min(distance[j],std::min(d,n-d));
      }
    };
    for (int i=0;i<n;++i) {
      target[i]=pulse(n,k,turn,i);
      if (own.has(i)) place(i);
    }
    // Complete the order for Scale, which can skip a source at run time.
    uint8_t next[PHRASE_STEPS]{};
    for (int order=1;order<=count;++order) {
      int pick=-1,score=-1;
      for (int i=0;i<n;++i) if (ranks[i] && !next[i]) {
        const int priority=(target[i] ? n+1:0)+distance[i];
        if (priority>score) { score=priority; pick=i; }
      }
      if (pick<0) return;
      next[pick]=uint8_t(order);
      place(pick);
    }
    if (automatic && cost(n,own,ranks,add)<cost(n,own,next,add)) {
      match=KeptCurrent;
      return;
    }
    match=best==k ? Exact:Adapted;
    std::copy_n(next,n,ranks);
  }
};
} // namespace evolveFill
