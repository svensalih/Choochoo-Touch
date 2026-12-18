#pragma once
#include "touch_chop.h"
#include <cmath>

namespace touch {
// Half-open source frames. Always compute the transform from the gesture's
// original window, so rounding does not accumulate during long pinches.
struct WaveWindow {
  uint32_t first=0, last=0;
  uint32_t span() const { return last>first ? last-first:0; }
  uint32_t frame(int x,int w) const {
    if (!span() || w<1) return first;
    return first+uint64_t(std::clamp(x,0,w-1))*span()/w;
  }
  int pixel(uint32_t f,int w) const {
    if (!span() || f<first || f>last) return -1;
    return std::min(w-1,int(uint64_t(f-first)*w/span()));
  }
  WaveWindow within(WaveWindow range) const {
    if (!span() || span()>=range.span()) return range;
    auto begin=std::clamp(first,range.first,range.last-span());
    return {begin,begin+span()};
  }
  WaveWindow transform(uint32_t total,int width,double from,double to,double magnification) const {
    if (!span() || !total || width<1 || magnification<=0) return {0,total};
    const auto size=uint32_t(std::clamp(std::round(span()/magnification),
                            double(std::min(32u,total)),double(total)));
    double origin=first+(from*span()-to*size)/width;
    auto begin=uint32_t(std::clamp(std::round(origin),0.,double(total-size)));
    return {begin,begin+size};
  }
};

constexpr int waveBody=-1, waveStart=-2, waveEnd=-3, waveLoop=-4;
inline uint32_t boundary(const InstrumentSample& s,int mark) {
  if (mark==waveLoop) {
    const auto start=sampleMarkerToStartFrame(s.frameCount,s.start);
    const auto end=sampleMarkerToEndFrame(s.frameCount,s.end);
    return end>start ? std::clamp(sampleMarkerToStartFrame(s.frameCount,s.loopStart),start,end-1):start;
  }
  if (mark==waveStart) return sampleMarkerToStartFrame(s.frameCount,s.start);
  if (mark==waveEnd) return sampleMarkerToEndFrame(s.frameCount,s.end);
  return sampleSliceStartFrame(&s,mark,s.start,s.end);
}
inline WaveWindow regionOf(const InstrumentSample& s) {
  auto first=boundary(s,waveStart),last=boundary(s,waveEnd);
  return first<last ? WaveWindow{first,last}:WaveWindow{0,s.frameCount};
}
inline int hitMarker(const InstrumentSample& s,WaveWindow window,int x,int w,int grip=0,
                     bool bottom=false,bool top=false) {
  if (bottom) {
    int a=window.pixel(boundary(s,waveStart),w),b=window.pixel(boundary(s,waveEnd),w);
    bool start=a>=0 && abs(x-a)<=grip, end=b>=0 && abs(x-b)<=grip;
    if (start && (!end || abs(x-a)<=abs(x-b))) return waveStart;
    return end ? waveEnd:waveBody;
  }
  if (top && s.loopMode) {
    int loop=window.pixel(boundary(s,waveLoop),w);
    if (loop>=0 && abs(x-loop)<=grip) return waveLoop;
  }
  int best=waveBody,distance=std::max({8,w/32,grip/2})+1;
  auto test=[&](int mark) {
    int pos=window.pixel(boundary(s,mark),w);
    if (pos>=0 && abs(pos-x)<distance) { best=mark; distance=abs(pos-x); }
  };
  test(waveStart);
  test(waveEnd);
  const int count=sampleSliceBoundCount(&s);
  for (int i=1;i<count;++i) test(i);
  // Leave the middle of every slice available for panning and audition.
  // If two cuts are only a few pixels apart, zoom before editing them.
  if (best>0) {
    auto f=boundary(s,best);
    auto prev=boundary(s,best-1);
    auto next=boundary(s,best+1<count ? best+1:waveEnd);
    if (!window.span() || f<=prev || next<=f) return waveBody;
    auto spacing=uint64_t(std::min(f-prev,next-f))*w/window.span();
    if (spacing<uint64_t(std::max(8,w/32)) || distance*3>int64_t(spacing)) return waveBody;
  }
  return best;
}

// Old instrument files can encode an even division without storing any points.
inline void materialize(InstrumentSample& s) {
  int n=sampleSliceBoundCount(&s);
  if (n && !s.sliceBounds[0] && (n==1 || !s.sliceBounds[1]))
    sampleSliceInitEven(&s,sampleDecodeSliceMode(s.slice),n);
}
inline uint32_t snapCut(const InstrumentSample& s,uint32_t f,uint32_t lo,uint32_t hi) {
  if (!s.data || !s.channels || !f || f>=s.frameCount) return f;
  auto crosses=[&](uint32_t i) {
    const auto* p=s.data+size_t(i)*s.channels;
    for (int c=0;c<s.channels;++c) {
      int a=p[c-int(s.channels)],b=p[c];
      if ((a<0 && b>=0) || (a>0 && b<=0)) return true;
    }
    return false;
  };
  for (uint32_t d=0;d<=std::min(s.sampleRate/200,2048u);++d) {
    if (d<f && f-d>=lo && crosses(f-d)) return f-d;
    if (f+d<=hi && f+d<s.frameCount && crosses(f+d)) return f+d;
  }
  return f;
}
inline bool moveMarker(InstrumentSample& s,int mark,uint32_t target,bool snap) {
  if (s.frameCount<2 || s.start>=s.end || mark==waveBody) return false;
  if (mark==waveLoop) {
    if (!s.loopMode) return false;
    auto lo=boundary(s,waveStart),hi=boundary(s,waveEnd);
    if (hi<=lo) return false;
    if (snap) target=snapCut(s,target,lo,hi-1);
    int best=s.start;
    int64_t error=INT64_MAX;
    for (int i=s.start;i<s.end;++i) {
      auto diff=std::abs(int64_t(sampleMarkerToStartFrame(s.frameCount,i))-target);
      if (diff<error) { error=diff; best=i; }
    }
    if (best==s.loopStart) return false;
    s.loopStart=best;
    return true;
  }
  int n=sampleSliceBoundCount(&s);
  if (mark>0) {
    if (mark>=n) return false;
    auto lo=std::max(boundary(s,waveStart),boundary(s,mark-1))+1;
    auto next=mark+1<n ? boundary(s,mark+1):boundary(s,waveEnd);
    if (next<=lo) return false;
    auto f=std::clamp(target,lo,next-1);
    if (snap) f=snapCut(s,f,lo,next-1);
    if (f==boundary(s,mark)) return false;
    materialize(s);
    s.sliceBounds[mark]=f;
    return true;
  }
  // Start and End use different native 8-bit mappings. Choose the closest
  // legal marker without dropping any interior slices or changing their notes.
  const bool left=mark==waveStart;
  auto limit=left ? (n>1 ? boundary(s,1):boundary(s,waveEnd))
                  : (n>1 ? boundary(s,n-1):boundary(s,waveStart));
  auto& value=left ? s.start:s.end;
  int best=value;
  int64_t error=INT64_MAX;
  for (int i=left?0:s.start+1;i<=(left?s.end-1:255);++i) {
    auto f=left ? sampleMarkerToStartFrame(s.frameCount,i):sampleMarkerToEndFrame(s.frameCount,i);
    if (left ? f>=limit:f<=limit) continue;
    auto diff=std::abs(int64_t(f)-target);
    if (diff<error) { error=diff; best=i; }
  }
  if (best==value) return false;
  materialize(s);
  value=best;
  if (left && n) s.sliceBounds[0]=boundary(s,waveStart);
  if (s.loopStart<s.start || s.loopStart>s.end) s.loopStart=s.start;
  return true;
}

// Shift absolute cut frames into the new file without changing their order.
// Decline ambiguous legacy regions instead of collapsing or deleting cuts.
inline bool rebaseCuts(InstrumentSample& copy,uint32_t first,uint32_t last) {
  const int count=sampleSliceBoundCount(&copy);
  if (!count) return true;
  materialize(copy);
  for (int i=1;i<count;++i)
    if (copy.sliceBounds[i]<=first || copy.sliceBounds[i]>=last ||
        copy.sliceBounds[i]<=copy.sliceBounds[i-1]) return false;
  copy.sliceBounds[0]=0;
  for (int i=1;i<count;++i) copy.sliceBounds[i]-=first;
  return true;
}

struct MarkHistory {
  ChopMarks entries[64];
  int depth=0,limit=0;
  void clear() { depth=limit=0; }
  void push(const ChopMarks& before) {
    if (depth==64) { memmove(entries,entries+1,63*sizeof(ChopMarks)); --depth; }
    entries[depth++]=before;
    limit=depth;
  }
  bool step(InstrumentSample& s,bool redo) {
    if (redo ? depth==limit:!depth) return false;
    auto& entry=entries[redo ? depth++:--depth];
    ChopMarks current;
    current.take(s);
    entry.restore(s);
    entry=current;
    return true;
  }
};
}
