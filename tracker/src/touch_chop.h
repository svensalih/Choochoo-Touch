#pragma once
#include "project.h"
#include "synth/sample_voice.h"
#include "synth/sample_transient.h"
#include <algorithm>
#include <cstring>

namespace touch {
struct ChopMarks {
  uint8_t start,end,loopStart,stretch,sensitivity;
  uint16_t slice;
  uint32_t first,last;
  uint32_t points[PROJECT_SAMPLE_MAX_SLICES];
  void take(const InstrumentSample& s) {
    first=s.trimFirst; last=s.trimLast;
    start=s.start; end=s.end; loopStart=s.loopStart; slice=s.slice;
    stretch=s.stretchMode; sensitivity=s.autoSensitivity;
    memcpy(points,s.sliceBounds,sizeof(points));
  }
  void restore(InstrumentSample& s) const {
    s.trimFirst=first; s.trimLast=last;
    s.start=start; s.end=end; s.loopStart=loopStart; s.slice=slice;
    s.stretchMode=stretch; s.autoSensitivity=sensitivity;
    memcpy(s.sliceBounds,points,sizeof(points));
  }
};

// Analyse once on entry, then only filter a small table while sliding.
struct OnsetList {
  uint32_t frames[127]{};
  float strength[127]{};
  uint8_t count=0;
  bool scan(const InstrumentSample& s) {
    count=0;
    uint32_t start=sampleFirst(s),end=sampleLast(s);
    if (end<=start || end-start>uint64_t(s.sampleRate)*60) return false;
    if (sampleDetectTransients(&s,start,end,127,99,frames,&count,strength) || !count) return false;
    float peak=*std::max_element(strength,strength+count);
    if (!(peak>0)) return false;
    for (int i=0;i<count;++i) strength[i]=100*strength[i]/peak;
    return true;
  }
  int filter(InstrumentSample& s,int threshold) const {
    int n=1;
    memset(s.sliceBounds,0,sizeof(s.sliceBounds));
    s.sliceBounds[0]=sampleFirst(s);
    for (int i=0;i<count;++i)
      if (strength[i]>threshold && frames[i]>s.sliceBounds[n-1] && frames[i]<sampleLast(s))
        s.sliceBounds[n++]=frames[i];
    s.autoSensitivity=std::clamp(100-threshold,1,99);
    s.stretchMode=0;
    s.slice=sampleEncodeSlice(sliceModeAuto,n);
    return n;
  }
};
inline bool thresholdChop(InstrumentSample& s,int threshold) {
  OnsetList list;
  return list.scan(s) && list.filter(s,threshold)>1;
}

inline int cutAt(InstrumentSample& s,uint32_t frame,uint32_t gap) {
  auto start=sampleFirst(s);
  auto end=sampleLast(s);
  if (frame<=start || frame>=end || end-frame<gap || frame-start<gap) return -1;
  if (!s.slice) sampleSliceInitEven(&s,sliceModeLazy,1);
  int index=sampleSliceInsertAtFrameGapped(&s,frame,gap);
  if (index>=0) s.stretchMode=0;
  return index;
}
}
