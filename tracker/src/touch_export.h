#pragma once
#include "project.h"

namespace touch {
// Borrow PCM for the synchronous file write only. End is exclusive.
inline bool wavRegion(InstrumentSample& view) {
  const auto first=sampleMarkerToStartFrame(view.frameCount,view.start);
  const auto last=sampleMarkerToEndFrame(view.frameCount,view.end);
  if (!view.data || last<=first || view.start>=view.end) return false;
  view.data+=first*(view.channels>=2 ? 2:1);
  view.frameCount=last-first;
  return true;
}
}
