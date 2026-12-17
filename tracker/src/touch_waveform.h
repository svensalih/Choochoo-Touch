#pragma once
#include "corelib_gfx.h"

namespace touch {
// All editor masks are vertical stripes. Read their first scanline and
// the PCM envelope directly, without depending on the legacy screen crop.
struct WaveLayers {
  const Bitmap *wave, *selection, *slice, *cuts, *start, *end, *loop, *play;
  int frame = -1;
  uint32_t begin = 0, endFrame = 0;
  int playhead(int width) const {
    if (frame < 0 || width <= 0 || uint32_t(frame) < begin || uint32_t(frame) >= endFrame)
      return -1;
    return int(uint64_t(frame - begin) * width / (endFrame - begin));
  }
  struct Column {
    int first, last;
    bool active;
  };
  int mask(const Bitmap* layer,int x) const {
    return layer && layer->data && x>=0 && x<layer->widthPixels ? layer->data[x]:0;
  }
  Column column(int x) const {
    if (!wave || !wave->data || x<0 || x>=wave->widthPixels) return {0,0,false};
    const int stride=wave->widthPixels;
    int first=0,last=wave->heightPixels;
    while (first<last && !wave->data[first*stride+x]) ++first;
    while (last>first && !wave->data[(last-1)*stride+x]) --last;
    return {first,last,first<last && wave->data[first*stride+x]==255};
  }
};
}
