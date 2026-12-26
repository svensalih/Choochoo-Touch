#pragma once
#include "touch_sample_music.h"
#include "phrase_evolve.h"
#include <cstring>

namespace touch {
// A disposable preview. Only regular, editable slice markers reach the project.
// The beat clock and source frames are the same ones used by Evolve.
struct BeatChop {
  static constexpr const char* labels[]={"2 Bars","1 Bar","2 Beats","1 Beat","1/2 Beat","1/4 Beat"};
  static constexpr int limit=PROJECT_SAMPLE_MAX_SLICES;
  SampleMusic music{};
  int division=0,suggestion=0,count=0,aligned=0;
  bool smart=false,pickup=false,edited=false,estimate=false;
  bool valid() const { return count>=2 && count<=limit; }

  // Inspect up to 40 ms on each side, never more than a fifth of
  // the adjacent intervals. Compare absolute peaks so opposite stereo
  // polarities cannot hide an attack. No allocations or full-file scan.
  static uint32_t attack(const InstrumentSample& s,uint32_t cut,uint32_t gap) {
    const uint32_t radius=std::min(s.sampleRate/25,gap/5);
    const uint32_t block=(s.sampleRate+500)/1000;
    if (radius<block*2) return cut;
    auto amplitude=[&](uint32_t frame) {
      auto p=s.data+size_t(frame)*s.channels;
      int v=std::abs(int(p[0]));
      return s.channels==2 ? std::max(v,std::abs(int(p[1]))):v;
    };
    struct Hit { uint32_t pos; int rise; };
    Hit hits[84];
    int previous[6]{},n=0,strongest=0;
    const auto left=cut-radius,right=cut+radius;
    uint32_t begin=left-std::min(6*block,left-sampleFirst(s));
    for (uint32_t a=begin;a<right;) {
      const auto b=a+std::min(block,right-a);
      int peak=0;
      for (auto k=a;k<b;++k) peak=std::max(peak,amplitude(k));
      int floor=*std::max_element(previous,previous+6);
      if (b>left && peak>floor*2+128) {
        uint32_t pos=a;
        while (pos<b && amplitude(pos)<floor+(peak-floor)/8) ++pos;
        if (pos>=left && n<int(std::size(hits))) {
          hits[n++]={pos,peak-floor};
          strongest=std::max(strongest,peak-floor);
        }
      }
      std::move(previous+1,previous+6,previous);
      previous[5]=peak;
      a=b;
    }
    uint32_t nearest=cut,distance=radius+1;
    for (int i=0;i<n;++i) {
      const auto h=hits[i];
      auto d=h.pos>cut ? h.pos-cut:cut-h.pos;
      if (h.rise*4>=strongest && d<distance) { nearest=h.pos; distance=d; }
    }
    return nearest;
  }

  // Keep pickups and partial tails. Absorb up to 5 ms at either edge
  // so a small tempo estimate error doesn't create a nearly empty chop.
  int cuts(const InstrumentSample& s,int choice,uint32_t* points=nullptr) const {
    if (!music.milliBpm || !music.valid() || s.sampleRate<8000 || s.sampleRate>192000 ||
        music.first<sampleFirst(s) || music.first>=sampleLast(s) || choice<0 || choice>5) return 0;
    sampleMotion::BeatGrid grid{music.first,s.sampleRate,music.milliBpm,32u>>choice};
    const uint32_t first=sampleFirst(s),last=sampleLast(s),slop=s.sampleRate/200;
    int n=1;
    if (points) points[0]=first;
    for (unsigned i=0;;++i) {
      auto f=grid.frame(i);
      if (f+slop>=last) return n;
      if (f<=uint64_t(first)+slop) continue;
      if (n==limit) return limit+1;
      if (points) points[n]=uint32_t(f);
      ++n;
    }
  }
  void init(const InstrumentSample& s,const source::Result& info) {
    music=info.data;
    estimate=info.pulse==beat::Estimate;
    const auto slop=s.sampleRate/200;
    pickup=music.first-sampleFirst(s)>slop && sampleLast(s)-music.first>slop;
    int best=limit+1;
    suggestion=0;
    for (int i=0;i<6;++i) {
      int n=cuts(s,i),score=std::abs(n-int(pickup)-8);
      if (n<=limit && n>=2 && score<best) { best=score; suggestion=i; }
    }
    if (best>limit && cuts(s,5)<2) suggestion=5;
  }
  void build(const InstrumentSample& s,InstrumentSample& draft,int choice,bool useSmart) {
    smart=useSmart;
    division=choice;
    aligned=0;
    edited=false;
    draft=s;
    draft.slice=0;
    std::memset(draft.sliceBounds,0,sizeof(draft.sliceBounds));
    count=cuts(s,choice,draft.sliceBounds);
    if (!valid()) return;
    draft.stretchMode=0;
    draft.slice=sampleEncodeSlice(sliceModeEqual,count);
    if (!smart) return;
    // Never move the user's first beat. Measure both gaps on the original
    // grid so an early/late hit has no effect on the next search.
    auto points=draft.sliceBounds;
    uint32_t previous=points[0];
    for (int i=1;i<count;++i) {
      uint32_t cut=points[i],next=i+1<count ? points[i+1]:sampleLast(s);
      if (cut!=music.first) {
        points[i]=attack(s,cut,std::min(cut-previous,next-cut));
        aligned+=points[i]!=cut;
      }
      previous=cut;
    }
  }
};
}
