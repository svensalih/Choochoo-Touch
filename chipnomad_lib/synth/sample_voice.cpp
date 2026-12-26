#include "sample_voice.h"

#include "../project_instruments.h"
#include "../project_io_common.h"

#include <math.h>
#include <cmath>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <array>
#include <algorithm>

namespace {
constexpr size_t kGrainWindowSegments = 2048;
// Shared by all voices and output rates; initialized before audio rendering.
const std::array<float, kGrainWindowSegments + 1> grainWindow = [] {
  std::array<float, kGrainWindowSegments + 1> table{};
  for (size_t i = 0; i <= kGrainWindowSegments; ++i) {
    const float window = sinf(3.14159265f * ((float)i / kGrainWindowSegments));
    table[i] = window * window;
  }
  return table;
}();

float grainWindowAt(uint32_t age, float scale) {
  const float position = age * scale;
  const size_t index = (size_t)position;
  if (index >= kGrainWindowSegments) return grainWindow.back();
  return grainWindow[index] + (grainWindow[index + 1] - grainWindow[index]) * (position - index);
}
} // namespace

#ifdef CCT_DISABLE_CONFIG_CACHE
static constexpr bool kCacheConfigurations = false;
#else
static constexpr bool kCacheConfigurations = true;
#endif

static void sampleStorePath(const char* path, InstrumentSample* sample) {
  char workingDirectory[1024];
  const char* storedPath = path;
  if (getcwd(workingDirectory, sizeof(workingDirectory))) {
    size_t length = strlen(workingDirectory);
#ifdef _WIN32
    if (strlen(path) > length && _strnicmp(path, workingDirectory, length) == 0 &&
#else
    if (strlen(path) > length && strncmp(path, workingDirectory, length) == 0 &&
#endif
        (path[length] == '/' || path[length] == '\\')) {
      storedPath = path + length + 1;
    }
  }
  strncpy(sample->path, storedPath, sizeof(sample->path) - 1);
  sample->path[sizeof(sample->path) - 1] = 0;
}

static float envelopeTime(uint8_t value) {
  float normalized = value / 255.0f;
  return normalized * normalized * 5.0f;
}

void SampleVoice::init(float outputSampleRate) {
  sample_ = nullptr;
  outputSampleRate_ = outputSampleRate;
  pendingAge_ = ageWear_ = 0.f;
  pendingRegion_=ageRegion_=-1;
  runningAge_=false;
  position_ = 0.0;
  step_ = baseStep_ = evolveRatio_ = 1.0;
  stepConfigured_ = false;
  direction_ = 1;
  reverse_ = false;
  loopMode_ = 0;
  timeStretch_ = 1.0f;
  granular_ = false;
  grainExhausted_ = false;
  pinned_=false; configuredFirst_=configuredLast_=0;
  startFrame_ = 0;
  endFrame_ = 0;
  active_ = false;
  editRemaining_ = 0;
  lastOutput_[0] = lastOutput_[1] = 0.0f;
  rampFrom_[0] = rampFrom_[1] = 0.0f;
  rampRemaining_ = 0;
  rampFrames_ = outputSampleRate > 500.0f ? (uint32_t)(outputSampleRate * 0.002f) : 1;
  tailFrom_[0] = tailFrom_[1] = 0.0f;
  transitionFrames_ = 0;
  transitionPending_ = false;
  grainSize_ = (uint32_t)(outputSampleRate_ * 0.040f);
  grainHop_ = grainSize_ / 2;
  grainWindowScale_ = kGrainWindowSegments / (float)(grainSize_ > 1 ? grainSize_ - 1 : 1);
  // 3 ms de-click tail, at least 2 frames so the linear weight never
  // divides by zero.
  transitionLength_ = outputSampleRate > 500.0f ? (uint32_t)(outputSampleRate * 0.003f) : 2;
  if (transitionLength_ < 2) transitionLength_ = 2;
  useStretch_ = false;
#if defined(PORTMASTER_BUILD) || defined(ANDROID_BUILD) || defined(WEB_BUILD)
  stretch_.init(outputSampleRate_, true);
#else
  stretch_.init(outputSampleRate_, false);
#endif
  post_.init(outputSampleRate_);
}

uint8_t sampleNormalizeSlice(uint8_t slice) {
  // Accept any count 1..128: EQUAL/AUTO use power-of-2 counts, but LAZY
  // slices are hand-placed and may use any count.
  if (slice >= 1 && slice <= PROJECT_SAMPLE_MAX_SLICES) return slice;
  return 0;
}

uint16_t sampleEncodeSlice(SliceMode mode, uint8_t count) {
  if (count>128) count=128;
  if (mode == sliceModeEqual && count == 128) return 254;
  if (mode>=sliceModeEqual && mode<=sliceModeLazy && count>64)
    return 256+64*(mode-1)+count-65;
  if (mode == sliceModeOff) return 0;
  if (count < 1) count = 1;

  switch (mode) {
    case sliceModeEqual: return (uint8_t)(0 + count);
    case sliceModeAuto: return (uint8_t)(64 + count);
    case sliceModeLazy: return (uint8_t)(128 + count);
    default: return 0;
  }
}

SliceMode sampleDecodeSliceMode(uint16_t slice) {
  if (slice>=256 && slice<448) return SliceMode(1+(slice-256)/64);
  if (slice == 0) return sliceModeOff;
  if (slice <= 64 || slice == 254) return sliceModeEqual;
  if (slice <= 128) return sliceModeAuto;
  if (slice <= 192) return sliceModeLazy;
  return sliceModeOff; // 193..255 reserved
}

uint8_t sampleDecodeSliceCount(uint16_t slice) {
  if (slice>=256 && slice<448) return 65+(slice-256)%64;
  switch (sampleDecodeSliceMode(slice)) {
    case sliceModeEqual: return slice == 254 ? 128 : slice;
    case sliceModeAuto: return (uint8_t)(slice - 64);
    case sliceModeLazy: return (uint8_t)(slice - 128);
    default: return 0;
  }
}

uint16_t sampleNormalizeSliceEx(uint16_t slice) {
  if (sampleDecodeSliceMode(slice)!=sliceModeOff) return slice;
  return 0;
}

int sampleActsAsSliced(const InstrumentSample* sample) {
  if (!sample) return 0;
  const SliceMode mode = sampleDecodeSliceMode(sample->slice);
  return mode != sliceModeOff;
}

// --- Slice bounds editing (Phase 1, universal editing model) -------------

uint8_t sampleSliceBoundCount(const InstrumentSample* sample) {
  if (!sample) return 0;
  if (sampleDecodeSliceMode(sample->slice) == sliceModeOff) return 0;
  return sampleDecodeSliceCount(sample->slice);
}

// Loop region in frames shared by the bounds helpers: swaps inverted
// markers and falls back to the whole sample for an empty region (same
// rules as SampleVoice::configure).
static void sampleSliceLoopRegion(const InstrumentSample* sample, uint8_t start, uint8_t end,
                                  uint32_t* loopStart, uint32_t* loopEnd) {
  uint32_t s = sampleFirstAt(*sample,start);
  uint32_t e = sampleLastAt(*sample,end);
  if (s > e) {
    uint32_t swap = s;
    s = e;
    e = swap + 1;
  }
  if (e <= s) e = sample->frameCount;
  *loopStart = s;
  *loopEnd = e;
}

uint8_t sampleSliceInitEven(InstrumentSample* sample, SliceMode mode, uint8_t count) {
  if (!sample) return 0;
  if (count < 1) count = 1;
  if (count > PROJECT_SAMPLE_MAX_SLICES) count = PROJECT_SAMPLE_MAX_SLICES;
  uint32_t loopStart = 0;
  uint32_t loopEnd = sample->frameCount;
  if (sample->frameCount > 0) {
    sampleSliceLoopRegion(sample, sample->start, sample->end, &loopStart, &loopEnd);
  }
  const uint32_t loopLength = loopEnd > loopStart ? loopEnd - loopStart : 0;
  memset(sample->sliceBounds, 0, sizeof(sample->sliceBounds));
  for (uint8_t i = 0; i < count; ++i) {
    sample->sliceBounds[i] = loopStart + (uint32_t)((uint64_t)loopLength * i / count);
  }
  sample->slice = sampleEncodeSlice(mode, count);
  return count;
}

uint8_t sampleSliceInitLazy(InstrumentSample* sample) {
  if (!sample) return 0;
  memset(sample->sliceBounds, 0, sizeof(sample->sliceBounds));
  sample->slice = sampleEncodeSlice(sliceModeLazy, 1);
  return 1;
}

int sampleSliceSplit(InstrumentSample* sample, uint8_t index) {
  if (!sample) return -1;
  const uint8_t count = sampleSliceBoundCount(sample);
  if (count == 0 || count > PROJECT_SAMPLE_MAX_SLICES || index >= count) return -1;
  if (count >= PROJECT_SAMPLE_MAX_SLICES) return -1;
  // The last slice ends at the loop end marker; use it as the right edge
  // when splitting the final slice.
  uint32_t loopEnd = sample->frameCount;
  if (sample->frameCount > 0) {
    uint32_t loopStart = 0;
    sampleSliceLoopRegion(sample, sample->start, sample->end, &loopStart, &loopEnd);
  }
  const uint32_t left = sample->sliceBounds[index];
  const uint32_t right = index + 1 < count ? sample->sliceBounds[index + 1] : loopEnd;
  if (right <= left + 1) return -1; // nothing to split
  const uint32_t mid = left + (right - left) / 2;
  for (int i = count; i > (int)index + 1; --i) {
    sample->sliceBounds[i] = sample->sliceBounds[i - 1];
  }
  sample->sliceBounds[index + 1] = mid;
  sample->slice = sampleEncodeSlice(sampleDecodeSliceMode(sample->slice), (uint8_t)(count + 1));
  return index + 1;
}

int sampleSliceDelete(InstrumentSample* sample, uint8_t index) {
  if (!sample) return -1;
  const uint8_t count = sampleSliceBoundCount(sample);
  if (count == 0 || count > PROJECT_SAMPLE_MAX_SLICES || index >= count) return -1;
  if (count == 1) {
    // Deleting the last slice turns slicing off; keep the bounds in memory
    // so toggling back to a mode can restore them (plan §4.2 task 2).
    sample->slice = 0;
    return -1;
  }
  for (uint8_t i = index; i < count - 1; ++i) {
    sample->sliceBounds[i] = sample->sliceBounds[i + 1];
  }
  sample->sliceBounds[count - 1] = 0;
  sample->slice = sampleEncodeSlice(sampleDecodeSliceMode(sample->slice), (uint8_t)(count - 1));
  return index > 0 ? index - 1 : 0;
}

int sampleSliceInsertAtFrame(InstrumentSample* sample, uint32_t frame) {
  if (!sample) return -1;
  const uint8_t count = sampleSliceBoundCount(sample);
  if (count == 0 || count >= PROJECT_SAMPLE_MAX_SLICES) return -1;
  uint32_t loopStart = 0;
  uint32_t loopEnd = sample->frameCount;
  if (sample->frameCount > 0) {
    sampleSliceLoopRegion(sample, sample->start, sample->end, &loopStart, &loopEnd);
  }
  if (frame < loopStart || frame >= loopEnd) return -1;
  // Find the insertion point (bounds are kept sorted ascending) and reject
  // frames that duplicate an existing bound.
  uint8_t insertAt = count;
  for (uint8_t i = 0; i < count; ++i) {
    if (sample->sliceBounds[i] == frame) return -1;
    if (sample->sliceBounds[i] > frame) {
      insertAt = i;
      break;
    }
  }
  for (int i = count; i > (int)insertAt; --i) {
    sample->sliceBounds[i] = sample->sliceBounds[i - 1];
  }
  sample->sliceBounds[insertAt] = frame;
  sample->slice = sampleEncodeSlice(sampleDecodeSliceMode(sample->slice), (uint8_t)(count + 1));
  return insertAt;
}

int sampleSliceInsertAtFrameGapped(InstrumentSample* sample, uint32_t frame,
                                   uint32_t minGapFrames) {
  if (!sample) return -1;
  const uint8_t count = sampleSliceBoundCount(sample);
  if (count == 0 || count >= PROJECT_SAMPLE_MAX_SLICES) return -1;
  uint32_t loopStart = 0;
  uint32_t loopEnd = sample->frameCount;
  if (sample->frameCount > 0) {
    sampleSliceLoopRegion(sample, sample->start, sample->end, &loopStart, &loopEnd);
  }
  if (frame < loopStart || frame >= loopEnd) return -1;
  // Reject frames too close to an existing bound (or to the loop start, so
  // the first slice never collapses to nothing).
  if (frame - loopStart < minGapFrames) return -1;
  for (uint8_t i = 0; i < count; ++i) {
    const uint32_t bound = sample->sliceBounds[i];
    if (frame > bound ? frame - bound < minGapFrames : bound - frame < minGapFrames) {
      return -1;
    }
  }
  return sampleSliceInsertAtFrame(sample, frame);
}

int32_t sampleSliceNudge(InstrumentSample* sample, uint8_t index, int32_t delta) {
  if (!sample) return -1;
  const uint8_t count = sampleSliceBoundCount(sample);
  if (count == 0 || count > PROJECT_SAMPLE_MAX_SLICES || index >= count) return -1;
  uint32_t loopEnd = sample->frameCount;
  if (sample->frameCount > 0) {
    uint32_t loopStart = 0;
    sampleSliceLoopRegion(sample, sample->start, sample->end, &loopStart, &loopEnd);
  }
  const uint32_t left = index > 0 ? sample->sliceBounds[index - 1] : 0;
  const uint32_t right = index + 1 < count ? sample->sliceBounds[index + 1] : loopEnd;
  int64_t next = (int64_t)sample->sliceBounds[index] + delta;
  if (next < (int64_t)left) next = left;
  if (next > (int64_t)right) next = right;
  if (next == (int64_t)sample->sliceBounds[index]) return -1;
  sample->sliceBounds[index] = (uint32_t)next;
  return (int32_t)next;
}

int32_t sampleSliceStartFrame(const InstrumentSample* sample, uint8_t index,
                              uint8_t start, uint8_t end) {
  if (!sample) return -1;
  const uint8_t count = sampleSliceBoundCount(sample);
  if (count == 0 || index >= count) return -1;
  // Populated bounds win; legacy samples (all bounds zero) fall back to the
  // even division of the loop region.
  if (count <= PROJECT_SAMPLE_MAX_SLICES && (sample->sliceBounds[0] != 0 || (count > 1 && sample->sliceBounds[1] != 0))) {
    return (int32_t)sample->sliceBounds[index];
  }
  uint32_t loopStart = 0;
  uint32_t loopEnd = sample->frameCount;
  if (sample->frameCount > 0) {
    sampleSliceLoopRegion(sample, start, end, &loopStart, &loopEnd);
  }
  const uint32_t loopLength = loopEnd > loopStart ? loopEnd - loopStart : 0;
  return (int32_t)(loopStart + (uint32_t)((uint64_t)loopLength * index / count));
}

void sampleSliceFrames(uint32_t frameCount, uint8_t sliceCount, uint8_t sliceIndex,
                       uint32_t* startFrame, uint32_t* endFrame) {
  if (!startFrame || !endFrame) return;
  if (frameCount == 0 || sliceCount == 0) {
    *startFrame = 0;
    *endFrame = frameCount;
    return;
  }
  if (sliceIndex >= sliceCount) sliceIndex = sliceCount - 1;
  *startFrame = (uint32_t)((uint64_t)sliceIndex * frameCount / sliceCount);
  *endFrame = (uint32_t)((uint64_t)(sliceIndex + 1) * frameCount / sliceCount);
  if (*endFrame <= *startFrame) *endFrame = *startFrame + 1;
  if (*endFrame > frameCount) *endFrame = frameCount;
}

SampleWindow samplePlaybackWindow(const InstrumentSample& sample,uint8_t start,uint8_t end,
                                  uint8_t sliceCount,uint8_t sliceIndex,bool forceReverse) {
  SampleWindow window{};
  // Phase 1: sliceCount arrives already decoded from the sentinel by the
  // caller. Samples with populated sliceBounds play their stored boundaries
  // (manual edits, AUTO detection); legacy samples with empty bounds keep
  // the even-division fallback.
  sliceCount = sampleNormalizeSlice(sliceCount);
  if (sliceCount) {
    // When slicing is enabled, divide the LOOP REGION (start to end) into slices
    // This ensures slices follow the start/end markers
    uint32_t loopStartFrame = sampleFirstAt(sample,start);
    uint32_t loopEndFrame = sampleLastAt(sample,end);
    if (loopStartFrame > loopEndFrame) {
      uint32_t swap = loopStartFrame;
      loopStartFrame = loopEndFrame;
      loopEndFrame = swap + 1;
    }
    uint32_t loopLength = loopEndFrame > loopStartFrame ? loopEndFrame - loopStartFrame : sample.frameCount;

    const int boundsPopulated = sample.sliceBounds[0] != 0 ||
      (sliceCount > 1 && sample.sliceBounds[1] != 0);
    if (sliceCount <= PROJECT_SAMPLE_MAX_SLICES && boundsPopulated && sliceIndex < sliceCount) {
      // Stored boundaries: this slice starts at its bound and ends at the
      // next bound (the loop end for the last slice).
      window.first = sample.sliceBounds[sliceIndex];
      window.last = sliceIndex + 1 < sliceCount ? sample.sliceBounds[sliceIndex + 1]
                                              : loopEndFrame;
      window.reverse = forceReverse != 0;
    } else {
      uint32_t sliceStart, sliceEnd;
      sampleSliceFrames(loopLength, sliceCount, sliceIndex, &sliceStart, &sliceEnd);

      // Map slice to absolute frame positions within the loop region
      window.first = loopStartFrame + sliceStart;
      window.last = loopStartFrame + sliceEnd;
      window.reverse = forceReverse != 0;
    }
  } else {
    auto startFrame = sampleFirstAt(sample,start);
    auto endFrame = sampleLastAt(sample,end);
    // SPL 01 forces reverse regardless of the marker order; the legacy
    // Start > End marker convention still applies when not forced. The
    // window is stored ascending either way - reverse playback walks it
    // from the high end down (see noteOn).
    window.reverse = forceReverse != 0 || start > end;
    if (startFrame > endFrame) {
      uint32_t swap = startFrame;
      startFrame = endFrame;
      endFrame = swap;
    }
    window.first = startFrame;
    window.last = endFrame;
  }
  if (window.last <= window.first) window.last = window.first + 1;
  if (window.last > sample.frameCount) window.last = sample.frameCount;
  return window;
}

void SampleVoice::configure(const InstrumentSample* sample, float pitchCents,
                            float gain, float speedPercent, uint8_t start, uint8_t end, uint8_t loopMode,
                            uint16_t cutoffHz, uint8_t resonance, int attack, int decay,
                            int sustain, int release, int envelopeShape, uint8_t sliceCount,
                            uint8_t sliceIndex, uint8_t stretchMode, float tickRateHz,
                            uint8_t speedAlgorithm, uint8_t forceReverse, uint8_t loopStart,
                            uint8_t xfade, bool filterFX) {
  if (sample_!=sample || !sample || configuredPCM_!=sample->data) pinned_=false;
  sample_ = sample;
  configuredPCM_=sample ? sample->data:nullptr;
  post_.setGain(gain);
  if (!sample_ || !sample_->data || sample_->frameCount == 0) return;

  // Stretch mode bypasses the granular speedPercent path entirely: the
  // stretcher applies pitch via transpose and drives its own source cursor.
  useStretch_ = sliceCount == 0 &&
    (stretchMode != 0 || (speedAlgorithm == 1 && speedPercent != 0));
  if (useStretch_) {
    // The stretcher derives reverse playback from the marker order; swap
    // the markers when SPL 01 forces reverse on an ascending window.
    uint8_t stretchStart = start;
    uint8_t stretchEnd = end;
    if (forceReverse && start <= end) {
      stretchStart = end;
      stretchEnd = start;
    }
    stretch_.configure(sample, stretchMode, speedPercent, tickRateHz, pitchCents / 100.0f, stretchStart, stretchEnd, loopMode, loopStart);
  }

  const auto window=samplePlaybackWindow(*sample_,start,end,sliceCount,sliceIndex,forceReverse);
  configuredFirst_=window.first;
  configuredLast_=window.last;
  // configure also runs between attacks. Keep the playing window pinned
  // until the next trigger, while still accepting live gain/filter edits.
  if (!active_ || endFrame_>sample->frameCount || window.reverse || loopMode ||
      speedPercent!=100 || useStretch_) pinned_=false;
  if (!pinned_) {
    startFrame_=window.first;
    endFrame_=window.last;
  }
  reverse_=window.reverse;
  if (!kCacheConfigurations || !stepConfigured_ || stepSampleRate_ != sample_->sampleRate ||
      stepPitchCents_ != pitchCents) {
    baseStep_ = (sample_->sampleRate / outputSampleRate_) * pow(2.0, pitchCents / 1200.0);
    step_ = baseStep_ * evolveRatio_;
    stepSampleRate_ = sample_->sampleRate;
    stepPitchCents_ = pitchCents;
    stepConfigured_ = true;
  }
  timeStretch_ = speedPercent / 100.0f;
  granular_ = fabsf(timeStretch_ - 1.0f) > 0.001f;
  if (!kCacheConfigurations) {
    grainSize_ = (uint32_t)(outputSampleRate_ * 0.040f);
    grainHop_ = grainSize_ / 2;
  }
  // Instrument loop modes: 0 off, 1 loop, 2 loop with X-fade, 3 ping-pong,
  // 4 ping-pong with X-fade. The X-fade flag comes from the mode itself;
  // the explicit xfade parameter stays for the SPL lane FX path, which can
  // turn the crossfade on for modes 1/3.
  loopMode_ = loopMode > 4 ? 0 : loopMode;
  bool xfadeOn = xfade != 0 || loopMode_ == 2 || loopMode_ == 4;
  // Loop wrap point: the LOOP START marker when a loop mode is active, clamped
  // inside the playback region (Region START <= LOOP START < Region END). With
  // no loop the marker is inert and startFrame_ keeps the old behavior
  // bit-identical. Region edits that move the markers re-clamp loopStart in
  // the sample editor. Placed after the loopMode_ assignment so the wrap
  // point follows the loop mode being configured, not the previous one.
  if (loopMode_ != 0) {
    loopStartFrame_ = sampleMarkerToStartFrame(sample_->frameCount, loopStart);
    if (loopStartFrame_ < startFrame_) loopStartFrame_ = startFrame_;
    if (loopStartFrame_ >= endFrame_) loopStartFrame_ = endFrame_ - 1;
  } else {
    loopStartFrame_ = startFrame_;
  }
  // X-fade window: 25% of the loop window (the wrap span), in source
  // frames. SPL 04/05 turn the crossfade on; without them the engine stays
  // disabled and the plain path is bit-identical to the pre-X-fade build.
  // A window shorter than one frame cannot fade - the hard wrap stays.
  // configure() runs every tick, so only reconfigure when the window
  // actually changes: an unconditional configure() would reset an in-flight
  // fade at the tick boundary.
  uint32_t fadeLen = 0;
  if (xfadeOn && loopMode_ != 0) {
    const uint32_t loopLength = endFrame_ - loopStartFrame_;
    fadeLen = loopLength / 4;
    if (fadeLen < 1) fadeLen = 0;
  }
  if (fadeLen != xfade_.length()) xfade_.configure(fadeLen);
  post_.setFilter(filterFX || sample_->filterEnabled != 0, sample_->filterCharacter, sample_->filterMode,
                  sample_->filterSlope24dB != 0, cutoffHz, resonance / 255.0f, sample_->filterColor,
                  sample_->ambrResonance != 0);
  post_.setEnvelope(true, envelopeTime(attack < 0 ? sample_->attack : attack),
                    envelopeTime(decay < 0 ? sample_->decay : decay),
                    (sustain < 0 ? sample_->sustain : sustain) / 255.0f,
                    envelopeTime(release < 0 ? sample_->release : release),
                    envelopeShape < 0 ? sample_->envelopeShape : envelopeShape);
}

void SampleVoice::prepareDelay(const InstrumentSample* incoming) {
  if (sample_!=incoming || configuredPCM_!=incoming->data || endFrame_>incoming->frameCount) {
    kill();
    sample_=incoming;
  }
}

void SampleAgeDSP::targets(const InstrumentSample& sample,unsigned ramp) {
  const float master=sample.age.bypass ? 0.f:wear_*fminf(sample.age.amount*.01f,1.f);
  for (int i=0;i<Mix::Count;++i) {
    const int level=sample.ageMix.level[i];
    levels_[i].set(level<=0 ? 0.f:level>=100 ? master:master*(level*.01f),ramp);
  }
}

// Update the spectral controls at transport rate. An existing attack and
// the modulation phases continue when a held sample crosses a tick.
void SampleAgeDSP::move(const InstrumentSample& sample,float wear) {
  const bool first=wear_<0;
  if (wear_==wear) return;
  wear_=wear;
  const unsigned ramp=first ? 0u:unsigned(fmaxf(1.f,rate_*.005f));
  targets(sample,ramp);
  const float cutoff=14000.f*powf(.013f,wear);
  pole_.set(expf(-6.28318530718f*cutoff/rate_),ramp);
  const unsigned bits=14u-unsigned(10.f*wear+.5f);
  quantizer_=float(1u<<(bits-1));
  // Power-of-two normalization is exact. These two values depend only
  // on wear, so compute them at the transport tick, not in the frame loop.
  quantum_=1.f/quantizer_;
  dipDepth_=std::max(0.f,(wear_-.60f)*2.5f);
  period_=1u+unsigned(16.f*wear*wear*(rate_/48000.f)+.5f);
}

void SampleAgeDSP::start(const InstrumentSample& sample,float wear,float rate,uint32_t key) {
  rate_=rate;
  wear_=-1.f;
  move(sample,wear);
  attack_=.84f*wear;
  decay_=expf(-1.f/(.057f*rate));
  low_[0]=low_[1]=high_[0]=high_[1]=0.f;
  peak_=0;
  release_=expf(-1.f/(.060f*rate));
  hold_=0;
  // Restart the fractional delay without clearing the whole buffer. Reads
  // are bounded by valid_ so a previous chop can never bleed into this one.
  index_=valid_=0;
  delay_=0;
  wobble_=(key>>16)*(1.f/65536.f);
  flutter_=(key&65535u)*(1.f/65536.f);
  dip_=((key*2246822519u)>>16)*(1.f/65536.f);
  slowStep_=(.69f+.45f*flutter_)/rate;
  fastStep_=(6.1f+2.7f*wobble_)/rate;
  dipStep_=(1.03f+.42f*flutter_)/rate;
}

void SampleAgeDSP::update(const InstrumentSample& sample) {
  targets(sample,unsigned(fmaxf(1.f,rate_*.005f)));
}

namespace {
// Smooth periodic motion in [0,1] without trigonometry on the audio thread.
inline float ageWave(float& phase,float step) {
  phase+=step;
  if (phase>=1.f) phase-=1.f;
  const float u=fabsf(2.f*phase-1.f);
  return u*u*(3.f-2.f*u);
}
}

inline void SampleAgeDSP::unstable(float* stereo,float wet) {
  const float wow=ageWave(wobble_,slowStep_);
  const float flutter=ageWave(flutter_,fastStep_*(.94f+.12f*wow));
  dip_+=dipStep_;
  if (dip_>=1.f) dip_-=1.f;
  // A short, smooth loss of level at high wear, shared by both channels.
  const float window=std::max(0.f,1.f-fabsf(dip_-.5f)*52.f);
  const float loss=window*window*(3.f-2.f*window)*dipDepth_;
  const float gain=(1.f-.06f*flutter)*(1.f-.35f*loss);
  const float desired=std::min(float(size-2),(.00465f*wow+.00120f*flutter)*rate_);
  // Slew into the modulation instead of delaying the onset of a new note.
  delay_+=std::clamp(desired-delay_,-.064f,.064f);
  const float d=std::min(float(valid_),delay_);
  const unsigned whole=unsigned(d);
  const float fraction=d-whole;
  const unsigned a=(index_-whole)&(size-1);
  const unsigned b=(a-1)&(size-1);
  for (int c=0;c<2;++c) {
    const float x=stereo[c];
    line_[index_][c]=x;
    float delayed=line_[a][c];
    if (fraction) delayed+=fraction*(line_[b][c]-delayed);
    stereo[c]=x+wet*(gain*delayed-x);
  }
  if (valid_<size-1) ++valid_;
  index_=(index_+1)&(size-1);
}

inline void SampleAgeDSP::warm(float* stereo,float wet) {
  // Stereo-linked peak follower scales drive to the source. Normalization
  // keeps loud peaks below the input peak while adding body to quieter parts.
  peak_=std::max(std::max(fabsf(stereo[0]),fabsf(stereo[1])),peak_*release_);
  const float drive=8.f*wear_/(peak_+.12f);
  const float normalized=1.f+.72f*peak_*drive;
  for (int c=0;c<2;++c) {
    const float x=stereo[c];
    const float shaped=x*normalized/(1.f+drive*fabsf(x));
    stereo[c]=x+wet*(shaped-x);
  }
}

inline void SampleAgeDSP::digital(float* stereo,float wet) {
  if (!hold_) {
    hold_=period_;
    for (int c=0;c<2;++c)
      held_[c]=roundf(stereo[c]*quantizer_)*quantum_;
  }
  --hold_;
  for (int c=0;c<2;++c) stereo[c]+=wet*(held_[c]-stereo[c]);
}

inline void SampleAgeDSP::process(float* stereo) {
  const float motion=levels_[Mix::Unstable].advance();
  if (motion>0) unstable(stereo,motion);
  else { valid_=0; delay_=0; }
  const float warmth=levels_[Mix::Warm].advance();
  if (warmth>0) warm(stereo,warmth);
  const float crush=levels_[Mix::Digital].advance();
  if (crush>0) digital(stereo,crush*crush);
  else hold_=0;
  // Keep the low-pass history warm for live activation.
  const float level=levels_[Mix::Soft].advance();
  const float soft=level*(1.f+.8f*(1.f-level));
  const float pole=pole_.advance();
  for (int c=0;c<2;++c) {
    const float x=stereo[c];
    low_[c]=low_[c]*pole+x*(1.f-pole);
    high_[c]=high_[c]*pole+low_[c]*(1.f-pole);
    if (soft>0) stereo[c]=x+soft*(high_[c]*(1.f-attack_)-x);
  }
  attack_=attack_>1e-10f ? attack_*decay_:0.f;
}

bool samplePrintAge(InstrumentSample& owned,float wear,uint32_t phaseKey) {
  if (!owned.data || !owned.frameCount || !owned.sampleRate ||
      (owned.channels!=1 && owned.channels!=2) || !(wear>0.f && wear<=1.f) ||
      !owned.age.amount || owned.age.bypass) return false;
  bool any=false;
  for (auto v:owned.ageMix.level) any|=v>0;
  if (!any) return false;
  SampleAgeDSP fx;
  fx.start(owned,wear,float(owned.sampleRate),phaseKey);
  for (uint32_t i=0;i<owned.frameCount;++i) {
    auto* p=owned.data+size_t(i)*owned.channels;
    float frame[]={p[0]/32768.f,p[owned.channels-1]/32768.f};
    fx.process(frame);
    for (int c=0;c<owned.channels;++c)
      p[c]=int16_t(fmaxf(-32768.f,fminf(32767.f,roundf(frame[c]*32768.f))));
  }
  return true;
}

void SampleVoice::moveAge(float wear) {
  if (!runningAge_) {
    ageDSP_.start(*sample_,0.f,outputSampleRate_,pendingKey_);
    runningAge_=true;
  }
  ageDSP_.move(*sample_,wear);
}

uint32_t SampleVoice::noteOn(SampleStart start,int pitchCents,SampleCut cut) {
  pinned_=cut.valid() && sample_ && cut.last<=sample_->frameCount &&
    !reverse_ && !loopMode_ && !granular_ && !useStretch_ && timeStretch_==1.f;
  startFrame_=pinned_ ? cut.first:configuredFirst_;
  endFrame_=pinned_ ? cut.last:configuredLast_;
  if (!sample_ || !sample_->data || endFrame_ <= startFrame_) { pendingAge_=0; return 0; }
  // Hold the offset across tick reconfiguration, including changes to the
  // underlying instrument tuning. A plain retrigger restores the base step.
  evolveRatio_=pitchCents && !useStretch_ && !reverse_ && !loopMode_ && timeStretch_==1.f ?
    std::exp2(pitchCents/1200.0):1.0;
  step_=baseStep_*evolveRatio_;
  evolveGain_=pendingEvolve_;
  pendingEvolve_=1.f;
  ageWear_=pendingAge_;
  pendingAge_=0.f;
  ageRegion_=pendingRegion_;
  pendingRegion_=-1;
  runningAge_=ageWear_>0 || (ageRegion_>=0 && sample_->age.timed && sample_->age.amount);
  if (runningAge_) ageDSP_.start(*sample_,ageWear_,outputSampleRate_,pendingKey_);
  for (int channel = 0; channel < 2; ++channel)
    rampFrom_[channel] =
        (active_ || transitionFrames_ || transitionPending_) ? lastOutput_[channel] : 0.0f;
  editRemaining_ = 0;
  rampRemaining_ = rampFrames_;
  // A new note must not resume a fade armed for the previous one: the
  // output ramp above already bridges from the last rendered output.
  transitionPending_ = false;
  transitionFrames_ = 0;
  post_.kill(); // Restart sample attack; the output ramp bridges the previous waveform.
  if (useStretch_) {
    // A new note always restarts the stretched playback from the top of the
    // source window: tracks are monophonic, so a retrigger must kill the
    // previous playhead and every note keeps its full stretch length.
    // (Stretch enabled mid-note WITHOUT a retrigger lazy-primes in render().)
    stretch_.noteOn();
    active_ = true;
    post_.noteOn(true);
    return 0;
  }
  // A new note must not resume a fade armed for the previous one.
  xfade_.reset();
  position_ = reverse_ ? (double)endFrame_ - 1.0 : startFrame_;
  uint32_t skipped=0;
  if ((start.amountMs || start.baseMicros) && !reverse_ && !loopMode_ && !granular_ && timeStretch_==1.f) {
    skipped=start.offset(endFrame_-startFrame_,sample_->sampleRate);
    position_+=skipped;
  }
  direction_ = reverse_ ? -1 : 1;
  grainExhausted_ = false;
  grainPosition_[0] = reverse_ ? endFrame_ - 1 : startFrame_;
  grainPosition_[1] = grainPosition_[0] + direction_ * step_ * grainHop_ * timeStretch_;
  grainAge_[0] = grainHop_;
  grainAge_[1] = 0;
  nextGrainPosition_ = grainPosition_[1] + direction_ * step_ * grainHop_ * timeStretch_;
  active_ = true;
  post_.noteOn(true);
  return skipped;
}

float SampleVoice::sampleAt(double position, int channel) const {
  uint32_t frame = (uint32_t)position;
  // Direction-independent interpolation: the fractional part always
  // interpolates toward frame + 1. Mirroring the fraction toward frame - 1
  // for descending reads zigzags around every integer frame and buzzes on
  // low-rate samples (step < 1); the stretch processor reads this way for
  // the same reason.
  uint32_t next = frame + 1 < endFrame_ ? frame + 1 : frame;
  int sourceChannel = sample_->channels == 1 ? 0 : channel;
  float a = sample_->data[frame * sample_->channels + sourceChannel] / 32768.0f;
  float b = sample_->data[next * sample_->channels + sourceChannel] / 32768.0f;
  return a + (b - a) * (float)(position - frame);
}

float SampleVoice::grainSampleAt(double position, int channel) const {
  // With a loop mode active the granular fold uses the LOOP START marker as
  // the lower bound; without a loop it keeps the region start.
  const double first = loopMode_ != 0 ? loopStartFrame_ : startFrame_;
  const double length = loopMode_ != 0 ? endFrame_ - loopStartFrame_
                                       : endFrame_ - startFrame_;
  if (loopMode_ == 1 || loopMode_ == 2) {
    if (position >= startFrame_ && position < endFrame_) {
      // Inside the region: no fold, the first pass plays through.
    } else {
      position = fmod(position - first, length);
      if (position < 0.0) position += length;
      position += first;
    }
  } else if (loopMode_ == 3 || loopMode_ == 4) {
    if (position >= startFrame_ && position < endFrame_) {
      // Inside the region: no fold, the first pass plays through.
    } else {
      double span = length > 1.0 ? length - 1.0 : 1.0;
      double period = span * 2.0;
      position = fmod(position - first, period);
      if (position < 0.0) position += period;
      position = first + (position <= span ? position : period - position);
    }
  } else if (position < first || position >= endFrame_) {
    return 0.0f;
  }
  // Same direction-independent interpolation as sampleAt: mirroring the
  // fraction for descending grains buzzes on low-rate material.
  uint32_t frame = (uint32_t)position;
  uint32_t next = frame + 1 < endFrame_ ? frame + 1 : frame;
  int sourceChannel = sample_->channels == 1 ? 0 : channel;
  float a = sample_->data[frame * sample_->channels + sourceChannel] / 32768.0f;
  float b = sample_->data[next * sample_->channels + sourceChannel] / 32768.0f;
  return a + (b - a) * (float)(position - frame);
}

double SampleVoice::seamDistance() const {
  // Source-frame distance from the playhead to the next seam, in the
  // direction of travel. The seam is where advancePosition would fold:
  // forward passes wrap at the region end, descending passes at the region
  // start, and a descending ping-pong pass bounces at the loop start
  // marker. The distance is in SOURCE frames (not step-scaled) so the fade
  // window covers the same stretch of material regardless of playback
  // speed.
  if ((loopMode_ == 3 || loopMode_ == 4) && direction_ < 0) {
    return position_ - loopStartFrame_;
  }
  if (direction_ < 0) return position_ - startFrame_;
  return endFrame_ - position_;
}

void SampleVoice::wrap() {
  // The loop wraps between the LOOP START marker and the region end.
  double first = loopStartFrame_;
  double last = endFrame_ - 1.0;
  if (loopMode_ == 1 || loopMode_ == 2) {
    double length = endFrame_ - loopStartFrame_;
    while (position_ >= endFrame_) position_ -= length;
    while (position_ < loopStartFrame_) position_ += length;
  } else if (position_ > last) {
    position_ = last - (position_ - last);
    direction_ = -1;
  } else {
    position_ = first + (first - position_);
    direction_ = 1;
  }
}

bool SampleVoice::advancePosition() {
  position_ += step_ * direction_;
  // A descending ping-pong pass bounces at the loop start marker; every
  // other path keeps the region bounds here and folds below. The first pass
  // still starts at the region start (see noteOn), so ascending playback may
  // travel the region below the marker before entering the loop window.
  if ((loopMode_ == 3 || loopMode_ == 4) && direction_ < 0) {
    if (position_ >= loopStartFrame_ && position_ < endFrame_) return true;
  } else if (position_ >= startFrame_ && position_ < endFrame_) {
    return true;
  }
  if (loopMode_ == 0) return false;
  wrap();
  return true;
}

void SampleVoice::noteOff() {
  if (active_) post_.noteOff();
  if (editRemaining_) previousPost_.noteOff();
}

void SampleVoice::kill() {
  // Hard cuts click: arm the same short fade the retrigger uses, so the
  // voice keeps rendering a decaying tail from its last output. The
  // transition state is intentionally NOT cleared here - stopImmediately()
  // does that when the transport needs an immediate stop.
  if (active_ && (lastOutput_[0] != 0.0f || lastOutput_[1] != 0.0f)) transitionPending_ = true;
  active_ = false;
  editRemaining_ = 0;
  rampRemaining_ = 0;
  stretch_.reset();
  post_.kill();
}

void SampleVoice::stopImmediately() {
  kill();
  lastOutput_[0] = lastOutput_[1] = 0.0f;
  transitionPending_ = false;
  transitionFrames_ = 0;
}

void SampleVoice::bridgeLiveEdit(float tickRateHz) {
  if (!active_ || editRemaining_) return;
  previousPost_ = post_;
  // Finish within one tick, even at high tempos. Commands received on
  // the same tick share the snapshot taken before the first change.
  const float seconds = 1.0f / fmaxf(tickRateHz, 1.0f / 0.006f);
  editLength_ = editRemaining_ = (uint32_t)fmaxf(1.0f, outputSampleRate_ * seconds);
}

template <bool Filter, bool UnityEnvelope>
inline void SampleVoice::processFrame(float* stereo) {
  if (!editRemaining_) {
    post_.processStereo<Filter, UnityEnvelope>(stereo);
    return;
  }
  // Fade two renderings of the SAME moving waveform, not a held sample.
  // Complementary weights keep identical signals at unity. The new
  // filter runs throughout, so its history is ready at the handoff.
  float old[2] = {stereo[0], stereo[1]};
  previousPost_.processStereo(old);
  post_.processStereo<Filter, UnityEnvelope>(stereo);
  --editRemaining_;
  const float t = float(editLength_ - editRemaining_) / editLength_;
  const float w = t * t * (3.0f - 2.0f * t);
  for (int c = 0; c < 2; ++c) stereo[c] += (old[c] - stereo[c]) * (1.0f - w);
}

void SampleVoice::finishFrame(float* stereo) {
  if (runningAge_) ageDSP_.process(stereo);
  // Keep the modulation local to the hit, after Age and before the de-click fade.
  if (evolveGain_!=1.f) {
    stereo[0]*=evolveGain_;
    stereo[1]*=evolveGain_;
  }
  if (rampRemaining_) {
    float blend = (float)(rampFrames_ - rampRemaining_ + 1) / rampFrames_;
    for (int channel = 0; channel < 2; ++channel)
      stereo[channel] = rampFrom_[channel] + (stereo[channel] - rampFrom_[channel]) * blend;
    --rampRemaining_;
  }
  lastOutput_[0] = stereo[0];
  lastOutput_[1] = stereo[1];
}

void SampleVoice::renderTailFrame(float* frame) {
  // Linear fade from the output captured at the cut: the first tail frame
  // repeats the cut output (weight 1.0, continuous with lastOutput_) and
  // the last one is silence.
  const float weight = float(transitionFrames_ - 1) / float(transitionLength_ - 1);
  frame[0] = tailFrom_[0] * weight;
  frame[1] = tailFrom_[1] * weight;
  lastOutput_[0] = frame[0];
  lastOutput_[1] = frame[1];
  --transitionFrames_;
}

template <bool Filter, bool UnityEnvelope>
size_t SampleVoice::renderPlain(float* output, size_t frames) {
  size_t rendered = 0;
  const bool mono = sample_->channels == 1;
  for (size_t i = 0; i < frames; ++i) {
    rendered = i;
    if constexpr (!UnityEnvelope) {
      if (!post_.envelopeActive()) { kill(); break; }
    }
    output[i * 2] = sampleAt(position_, 0);
    output[i * 2 + 1] = mono ? output[i * 2] : sampleAt(position_, 1);
    processFrame<Filter, UnityEnvelope>(output + i * 2);
    finishFrame(output + i * 2);
    if (!advancePosition()) { kill(); break; }
    if constexpr (!UnityEnvelope) {
      if (!post_.envelopeActive()) { kill(); break; }
    }
  }
  return rendered;
}

void SampleVoice::render(float* output, size_t frames) {
  memset(output, 0, frames * 2 * sizeof(float));
  if (!sample_ || !sample_->data) return;

  if (active_ && runningAge_) ageDSP_.update(*sample_);

  // Tail-only path: the voice was killed (or stopped) but a de-click fade
  // is still pending. Convert the pending arm into a fade from the last
  // rendered output down to silence - no sample reads, no envelope.
  if (!active_) {
    if (!transitionPending_ && !transitionFrames_) return;
    if (transitionPending_) {
      tailFrom_[0] = lastOutput_[0];
      tailFrom_[1] = lastOutput_[1];
      transitionFrames_ = (tailFrom_[0] != 0.0f || tailFrom_[1] != 0.0f)
                              ? transitionLength_
                              : 0;
      transitionPending_ = false;
    }
    for (size_t i = 0; i < frames && transitionFrames_; i++) {
      renderTailFrame(output + i * 2);
    }
    return;
  }

  if (useStretch_) {
    // The stretch processor owns the read pointer and applies its own
    // windowing; the loop X-fade is bypassed for this voice entirely.
    // Stretch enabled mid-note (per-tick configure, no new noteOn): prime now.
    if (!stretch_.primed()) stretch_.noteOn();
    if (!stretch_.process(output, frames)) { kill(); return; }
    // One-shot material: when the stretcher has drained its tail the note is
    // over, matching the plain path's behavior on source exhaustion.
    const bool stretchDone = !stretch_.active();
    size_t rendered = frames;
    for (size_t i = 0; i < frames; i++) {
      if (!post_.envelopeActive()) { kill(); rendered = i; break; }
      processFrame(output + i * 2);
      finishFrame(output + i * 2);
    }
    // The stretcher filled the whole buffer with raw audio before the
    // envelope pass; zero whatever the envelope pass did not reach so a
    // mid-buffer kill cannot leak un-enveloped material. A kill here arms
    // the de-click tail, which continues in the buffer from the kill frame
    // BEFORE the memset - the tail must not be erased by the zeroing.
    if (rendered < frames) {
      size_t tailEnd = rendered;
      if (transitionPending_) {
        tailFrom_[0] = lastOutput_[0];
        tailFrom_[1] = lastOutput_[1];
        transitionFrames_ = (tailFrom_[0] != 0.0f || tailFrom_[1] != 0.0f)
                                ? transitionLength_
                                : 0;
        transitionPending_ = false;
      }
      for (size_t i = rendered; i < frames && transitionFrames_; i++) {
        renderTailFrame(output + i * 2);
        tailEnd = i + 1;
      }
      memset(output + tailEnd * 2, 0, (frames - tailEnd) * 2 * sizeof(float));
    } else if (stretchDone) {
      kill();
    }
    if (!post_.envelopeActive()) kill();
    return;
  }

  size_t loopRendered = 0;
  const bool monoSource = sample_->channels == 1;
  if (!granular_ && !xfade_.enabled() && !xfade_.active()) {
    if (post_.filterActive()) {
      loopRendered = post_.unityEnvelope() ? renderPlain<true, true>(output, frames)
                                          : renderPlain<true, false>(output, frames);
    } else {
      loopRendered = post_.unityEnvelope() ? renderPlain<false, true>(output, frames)
                                          : renderPlain<false, false>(output, frames);
    }
  } else for (size_t i = 0; i < frames; i++) {
    loopRendered = i;
    if (!post_.envelopeActive()) { kill(); break; }
    if (granular_) {
      // The granular path windows its own grains; the loop X-fade is not
      // applied here (its windowing already softens the wrap).
      for (int grain = 0; grain < 2; ++grain) {
        if (grainAge_[grain] >= grainSize_) {
          grainPosition_[grain] = nextGrainPosition_;
          nextGrainPosition_ += direction_ * step_ * grainHop_ * timeStretch_;
          grainAge_[grain] = 0;
          if (loopMode_ == 0 && (reverse_
            ? nextGrainPosition_ <= startFrame_
            : nextGrainPosition_ >= endFrame_)) grainExhausted_ = true;
        }
      }
      float windows[2];
      for (int grain = 0; grain < 2; ++grain) {
        windows[grain] = grainWindowAt(grainAge_[grain], grainWindowScale_);
      }
      const int channels = monoSource ? 1 : 2;
      for (int channel = 0; channel < channels; ++channel) {
        float value = 0.0f;
        for (int grain = 0; grain < 2; ++grain) {
          value += grainSampleAt(grainPosition_[grain] + direction_ * step_ * grainAge_[grain], channel) * windows[grain];
        }
        output[i * 2 + channel] = value;
      }
      if (monoSource) output[i * 2 + 1] = output[i * 2];
      processFrame(output + i * 2);
      finishFrame(output + i * 2);
      grainAge_[0]++;
      grainAge_[1]++;
      double head0 = grainPosition_[0] + direction_ * step_ * grainAge_[0];
      double head1 = grainPosition_[1] + direction_ * step_ * grainAge_[1];
      if (grainExhausted_ && loopMode_ == 0 &&
          (reverse_ ? head0 <= startFrame_ && head1 <= startFrame_
                    : head0 >= endFrame_ && head1 >= endFrame_)) { kill(); break; }
    } else if (xfade_.active()) {
      // Inside the fade window: 2 lookups per channel (outgoing + incoming
      // pass), mixed with the equal-power gains. The outgoing pointer keeps
      // stepping across the seam; the incoming pointer steps from the wrap
      // target. When the fade completes the incoming pointer becomes the
      // main playhead - the handover sample is the pure incoming read, so
      // the plain path resumes without a step.
      if (monoSource) {
        const float sample = xfade_.sample(
          [this](double pos, int ch) { return sampleAt(pos, ch); }, 0);
        output[i * 2] = output[i * 2 + 1] = sample;
      } else {
        for (int channel = 0; channel < 2; channel++) {
          output[i * 2 + channel] =
            xfade_.sample([this](double pos, int ch) { return sampleAt(pos, ch); }, channel);
        }
      }
      processFrame(output + i * 2);
      finishFrame(output + i * 2);
      if (!xfade_.advance(step_)) {
        xfade_.takeIncoming(&position_, &direction_);
      }
    } else if (xfade_.enabled() &&
               (loopMode_ == 3 || loopMode_ == 4 || direction_ > 0) &&
               seamDistance() <= (double)xfade_.length()) {
      // Playhead entered the fade window: arm the crossfade. The outgoing
      // pass keeps its natural trajectory to the seam (it is NOT folded
      // here - sampleAt clamps interpolation at the region bounds, which is
      // the same material the fold would read through). The incoming pass
      // is phase-aligned with the outgoing: at mix index i the outgoing
      // reads seam - fadeLen + i while the incoming reads wrapTarget + i *
      // inDir, so the handover at the seam lands exactly on the position
      // the plain path would have produced - the fade removes the
      // discontinuity without shifting the loop.
      //
      // The arm iteration itself renders the mix at the initial phase,
      // which is (almost) the pure outgoing read: identical to the plain
      // path's sample, so no frame is dropped or duplicated at the window
      // edge. Descending forward loops (legacy Start > End markers) are
      // excluded: their wrap target sits at the region end, and the
      // phase-aligned incoming pass would read past the sample data.
      // Modes 3/4 arm through the same branch: the arm condition keys on
      // the wrap geometry (ping-pong or forward travel), not the mode
      // number, so the X-fade variants reuse the plain modes' math.
      const double fadeLen = (double)xfade_.length();
      const double remaining = seamDistance();
      const double phase = fadeLen - remaining;
      double incomingPos;
      int incomingDir;
      if (loopMode_ == 1 || loopMode_ == 2) {
        // Forward wrap: incoming restarts at the loop start marker.
        incomingPos = loopStartFrame_ + phase;
        incomingDir = 1;
      } else if (direction_ > 0) {
        // Ping-pong turn at the region end: incoming reads backwards from
        // the last frame, mirroring the fold position_ = last - overshoot.
        incomingPos = endFrame_ - 1.0 - phase;
        incomingDir = -1;
      } else {
        // Ping-pong turn at the loop start marker: incoming reads forwards
        // from the marker, mirroring position_ = first + (first - pos).
        incomingPos = loopStartFrame_ + phase;
        incomingDir = 1;
      }
      xfade_.arm(position_, incomingPos, direction_, incomingDir, phase);
      if (monoSource) {
        const float sample = xfade_.sample(
          [this](double pos, int ch) { return sampleAt(pos, ch); }, 0);
        output[i * 2] = output[i * 2 + 1] = sample;
      } else {
        for (int channel = 0; channel < 2; channel++) {
          output[i * 2 + channel] =
            xfade_.sample([this](double pos, int ch) { return sampleAt(pos, ch); }, channel);
        }
      }
      processFrame(output + i * 2);
      finishFrame(output + i * 2);
      if (!xfade_.advance(step_)) {
        xfade_.takeIncoming(&position_, &direction_);
      }
    } else {
      output[i * 2] = sampleAt(position_, 0);
      output[i * 2 + 1] = monoSource ? output[i * 2] : sampleAt(position_, 1);
      processFrame(output + i * 2);
      finishFrame(output + i * 2);
      if (!advancePosition()) { kill(); break; }
    }
    if (!post_.envelopeActive()) { kill(); break; }
  }
  // A kill inside the loop arms the de-click tail; continue it in this
  // buffer so the fade starts at the cut instead of after a zero gap.
  if (!active_ && (transitionPending_ || transitionFrames_)) {
    if (transitionPending_) {
      tailFrom_[0] = lastOutput_[0];
      tailFrom_[1] = lastOutput_[1];
      transitionFrames_ = (tailFrom_[0] != 0.0f || tailFrom_[1] != 0.0f)
                              ? transitionLength_
                              : 0;
      transitionPending_ = false;
    }
    for (size_t i = loopRendered; i < frames && transitionFrames_; i++) {
      renderTailFrame(output + i * 2);
    }
  }
}

static uint16_t readU16(FILE* file, bool* ok) {
  uint8_t bytes[2];
  if (fread(bytes, 1, 2, file) != 2) { *ok = false; return 0; }
  return (uint16_t)(bytes[0] | (bytes[1] << 8));
}

static uint32_t readU32(FILE* file, bool* ok) {
  uint8_t bytes[4];
  if (fread(bytes, 1, 4, file) != 4) { *ok = false; return 0; }
  return (uint32_t)bytes[0] | ((uint32_t)bytes[1] << 8) |
    ((uint32_t)bytes[2] << 16) | ((uint32_t)bytes[3] << 24);
}

int sampleLoadWav16FileCues(FILE* file, const char* path, InstrumentSample* sample,
                            uint32_t* outCueFrames, uint8_t* outCueCount,
                            char* error, size_t errorSize) {
  if (outCueCount) *outCueCount = 0;
  if (!file) { snprintf(error, errorSize, "Cannot open WAV"); return 1; }
  char id[4];
  bool ok = fread(id, 1, 4, file) == 4 && !memcmp(id, "RIFF", 4);
  (void)readU32(file, &ok);
  ok = ok && fread(id, 1, 4, file) == 4 && !memcmp(id, "WAVE", 4);
  uint16_t format = 0, channels = 0, bits = 0;
  uint32_t sampleRate = 0, dataSize = 0;
  long dataOffset = 0;
  // Cue points from the `cue ` chunk (Phase 4): sample offsets of the slice
  // starts written by sampleSaveWav16WithCues. Only the first 128 are kept
  // (the slice cap); the rest are skipped.
  uint32_t cueFrames[PROJECT_SAMPLE_MAX_SLICES];
  uint8_t cueCount = 0;

  while (ok && fread(id, 1, 4, file) == 4) {
    uint32_t size = readU32(file, &ok);
    if (!ok) break;
    long nextChunk = ftell(file) + size + (size & 1);
    if (!memcmp(id, "fmt ", 4) && size >= 16) {
      format = readU16(file, &ok);
      channels = readU16(file, &ok);
      sampleRate = readU32(file, &ok);
      (void)readU32(file, &ok);
      (void)readU16(file, &ok);
      bits = readU16(file, &ok);
    } else if (!memcmp(id, "data", 4)) {
      dataOffset = ftell(file);
      dataSize = size;
    } else if (!memcmp(id, "cue ", 4) && size >= 4) {
      const uint32_t numCues = readU32(file, &ok);
      // Each cue point record is 24 bytes: dwIdentifier, dwPosition,
      // fccChunk (4 bytes), dwChunkStart, dwBlockStart, dwSampleOffset.
      // Only dwSampleOffset (the last field) matters here.
      for (uint32_t i = 0; ok && i < numCues && i < 1024; ++i) {
        (void)readU32(file, &ok);  // cue id
        (void)readU32(file, &ok);  // position
        if (fread(id, 1, 4, file) != 4) ok = false;
        (void)readU32(file, &ok);  // chunk start
        (void)readU32(file, &ok);  // block start
        const uint32_t offset = readU32(file, &ok);
        if (ok && cueCount < PROJECT_SAMPLE_MAX_SLICES) {
          cueFrames[cueCount++] = offset;
        }
      }
    }
    if (fseek(file, nextChunk, SEEK_SET) != 0) ok = false;
  }

  if (!ok || format != 1 || (channels != 1 && channels != 2) ||
      (bits != 8 && bits != 16 && bits != 24) || sampleRate < 1000 ||
      sampleRate > 192000 || !dataOffset) {
    snprintf(error, errorSize, "Need PCM8/16/24 mono/stereo WAV");
    return 1;
  }
  uint32_t bytesPerSample = bits / 8;
  uint32_t frames = dataSize / (channels * bytesPerSample);
  if (frames == 0 || dataSize > 64U * 1024U * 1024U) {
    snprintf(error, errorSize, "WAV empty or over 64 MB");
    return 1;
  }
  uint32_t sampleCount = frames * channels;
  int16_t* data = (int16_t*)malloc(sampleCount * sizeof(int16_t));
  if (!data || fseek(file, dataOffset, SEEK_SET) != 0) {
    free(data);
    snprintf(error, errorSize, "Cannot read WAV data");
    return 1;
  }
  if (bits == 16) {
    ok = fread(data, sizeof(int16_t), sampleCount, file) == sampleCount;
  } else if (bits == 8) {
    for (uint32_t i = 0; i < sampleCount; i++) {
      int value = fgetc(file);
      if (value == EOF) { ok = false; break; }
      data[i] = (int16_t)((value - 128) << 8);
    }
  } else {
    // 24-bit: three little-endian bytes per sample, sign-extended and
    // scaled down to 16-bit (arithmetic shift keeps the full-scale range).
    for (uint32_t i = 0; i < sampleCount; i++) {
      uint8_t bytes[3];
      if (fread(bytes, 1, 3, file) != 3) { ok = false; break; }
      int32_t value = (int32_t)(bytes[0] | (bytes[1] << 8) | (bytes[2] << 16));
      if (value & 0x800000) value |= 0xFF000000;
      data[i] = (int16_t)(value >> 8);
    }
  }
  if (!ok) {
    free(data);
    snprintf(error, errorSize, "Cannot read WAV data");
    return 1;
  }
  free(sample->data);
  sample->data = data;
  sample->frameCount = frames;
  sample->sampleRate = sampleRate;
  sample->channels = (uint8_t)channels;
  sampleStorePath(path, sample);
  if (outCueFrames && outCueCount) {
    memcpy(outCueFrames, cueFrames, cueCount * sizeof(uint32_t));
    *outCueCount = cueCount;
  }
  error[0] = 0;
  return 0;
}

int sampleLoadWav16File(FILE* file, const char* path, InstrumentSample* sample,
                        char* error, size_t errorSize) {
  return sampleLoadWav16FileCues(file, path, sample, NULL, NULL, error, errorSize);
}

int sampleLoadWav16Cues(const char* path, InstrumentSample* sample,
                        uint32_t* outCueFrames, uint8_t* outCueCount,
                        char* error, size_t errorSize) {
  FILE* file = fopen(path, "rb");
  if (!file) { snprintf(error, errorSize, "Cannot open WAV"); return 1; }
  int result = sampleLoadWav16FileCues(file, path, sample, outCueFrames, outCueCount,
                                       error, errorSize);
  fclose(file);
  return result;
}

int sampleLoadWav16(const char* path, InstrumentSample* sample,
                    char* error, size_t errorSize) {
  return sampleLoadWav16Cues(path, sample, NULL, NULL, error, errorSize);
}

static void writeU16(FILE* file, uint16_t value, bool* ok) {
  uint8_t bytes[2] = { (uint8_t)(value & 0xFF), (uint8_t)(value >> 8) };
  if (fwrite(bytes, 1, 2, file) != 2) *ok = false;
}

static void writeU32(FILE* file, uint32_t value, bool* ok) {
  uint8_t bytes[4] = { (uint8_t)(value & 0xFF), (uint8_t)((value >> 8) & 0xFF),
                       (uint8_t)((value >> 16) & 0xFF), (uint8_t)(value >> 24) };
  if (fwrite(bytes, 1, 4, file) != 4) *ok = false;
}

int sampleSaveWav16WithCues(const InstrumentSample* sample, const char* path,
                            const uint32_t* cueFrames, uint8_t cueCount,
                            char* error, size_t errorSize) {
  if (!sample->data || sample->frameCount == 0) {
    snprintf(error, errorSize, "No sample to save");
    return 1;
  }
  if (strlen(path) > PROJECT_SAMPLE_PATH_LENGTH) {
    snprintf(error, errorSize, "Path too long");
    return 1;
  }
  // Written beside the original and renamed into place once it is on the
  // storage device, so a failed or interrupted save keeps the old WAV (see
  // fileCloseSynced).
#ifdef WEB_BUILD
  const char* writePath = path;
#else
  char tempPath[PROJECT_SAMPLE_PATH_LENGTH + 5];
  snprintf(tempPath, sizeof(tempPath), "%s.tmp", path);
  const char* writePath = tempPath;
#endif
  FILE* file = fopen(writePath, "wb");
  if (!file) {
    snprintf(error, errorSize, "Cannot create WAV");
    return 1;
  }

  const uint16_t channels = sample->channels >= 2 ? 2 : 1;
  const uint16_t bits = 16;
  const uint32_t dataBytes = (uint32_t)sample->frameCount * channels * 2;
  // `cue ` chunk: 4-byte count + 24 bytes per cue point (standard cue
  // record: id, position, "data" chunk id, chunk start, block start,
  // sample offset). Written between fmt and data.
  const uint8_t cues = cueFrames && cueCount ? cueCount : 0;
  const uint32_t cueChunkSize = cues ? 4 + 24u * cues : 0;
  bool ok = true;
  fwrite("RIFF", 1, 4, file);
  writeU32(file, 36 + dataBytes + cueChunkSize, &ok);
  fwrite("WAVE", 1, 4, file);
  fwrite("fmt ", 1, 4, file);
  writeU32(file, 16, &ok);            // fmt chunk size
  writeU16(file, 1, &ok);             // PCM
  writeU16(file, channels, &ok);
  writeU32(file, sample->sampleRate, &ok);
  writeU32(file, sample->sampleRate * channels * 2, &ok); // byte rate
  writeU16(file, channels * 2, &ok);  // block align
  writeU16(file, bits, &ok);
  if (cues) {
    fwrite("cue ", 1, 4, file);
    writeU32(file, cueChunkSize, &ok);
    writeU32(file, cues, &ok);
    for (uint8_t i = 0; ok && i < cues; ++i) {
      writeU32(file, i, &ok);         // dwIdentifier (cue id)
      writeU32(file, 0, &ok);         // dwPosition
      fwrite("data", 1, 4, file);     // fccChunk: cue points into the data chunk
      writeU32(file, 0, &ok);         // dwChunkStart
      writeU32(file, 0, &ok);         // dwBlockStart
      writeU32(file, cueFrames[i], &ok);  // dwSampleOffset
    }
  }
  fwrite("data", 1, 4, file);
  writeU32(file, dataBytes, &ok);
  if (ok && fwrite(sample->data, sizeof(int16_t), (size_t)sample->frameCount * channels, file) !=
      (size_t)sample->frameCount * channels) {
    ok = false;
  }

  if (fileCloseSynced(file, ok ? 0 : 1) != 0) ok = false;
#ifndef WEB_BUILD
  if (ok && fileReplace(tempPath, path) != 0) ok = false;
#endif
  if (!ok) {
    remove(writePath);
    snprintf(error, errorSize, "Cannot write WAV");
    return 1;
  }
  error[0] = 0;
  return 0;
}

int sampleSaveWav16(const InstrumentSample* sample, const char* path,
                    char* error, size_t errorSize) {
  return sampleSaveWav16WithCues(sample, path, NULL, 0, error, errorSize);
}
