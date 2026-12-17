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
  uint32_t points[PROJECT_SAMPLE_MAX_SLICES];
  void take(const InstrumentSample& s) {
    start=s.start; end=s.end; loopStart=s.loopStart; slice=s.slice;
    stretch=s.stretchMode; sensitivity=s.autoSensitivity;
    memcpy(points,s.sliceBounds,sizeof(points));
  }
  void restore(InstrumentSample& s) const {
    s.start=start; s.end=end; s.loopStart=loopStart; s.slice=slice;
    s.stretchMode=stretch; s.autoSensitivity=sensitivity;
    memcpy(s.sliceBounds,points,sizeof(points));
  }
};

inline bool thresholdChop(InstrumentSample& s,int threshold) {
  uint32_t start=sampleMarkerToStartFrame(s.frameCount,s.start);
  uint32_t end=sampleMarkerToEndFrame(s.frameCount,s.end);
  if (end<=start || end-start>uint64_t(s.sampleRate)*60) return false;
  uint32_t bounds[PROJECT_SAMPLE_MAX_SLICES]={start};
  uint8_t hits=0;
  int sensitivity=100-std::clamp(threshold,1,99);
  if (sampleDetectTransients(&s,start,end,PROJECT_SAMPLE_MAX_SLICES-1,sensitivity,bounds+1,&hits) || !hits)
    return false;
  s.autoSensitivity=sensitivity;
  s.stretchMode=0;
  s.slice=sampleEncodeSlice(sliceModeAuto,hits+1);
  memcpy(s.sliceBounds,bounds,sizeof(bounds));
  return true;
}

inline int cutAt(InstrumentSample& s,uint32_t frame,uint32_t gap) {
  auto start=sampleMarkerToStartFrame(s.frameCount,s.start);
  auto end=sampleMarkerToEndFrame(s.frameCount,s.end);
  if (frame<=start || frame>=end || end-frame<gap || frame-start<gap) return -1;
  if (!s.slice) sampleSliceInitEven(&s,sliceModeLazy,1);
  int index=sampleSliceInsertAtFrameGapped(&s,frame,gap);
  if (index>=0) s.stretchMode=0;
  return index;
}
}
