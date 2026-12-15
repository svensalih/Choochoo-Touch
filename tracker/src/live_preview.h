#pragma once
#include "chipnomad_lib.h"

// The preview uses slot zero and borrows PCM. Never swap resources under a voice.
inline bool publishPreviewControls(ChipNomadState* preview, Instrument& source) {
  auto& target=preview->project.instruments[0];
  if (target.type!=source.type) return false;
  if (source.type==InstrumentType::Sample) {
    auto& from=source.chip.sample;
    auto& to=target.chip.sample;
    if (to.data!=from.data) return false;
    to.pitch=from.pitch;
    to.fineTune=from.fineTune;
    to.speedPercent=from.speedPercent;
    to.speedAlgorithm=from.speedAlgorithm;
    to.stretchMode=from.stretchMode;
    to.start=from.start;
    to.end=from.end;
    to.loopStart=from.loopStart;
    to.loopMode=from.loopMode;
  }
  target.volume=source.volume;
  target.pan=source.pan;
  auto* from=instrumentVoicePostSettings(&source);
  auto* to=instrumentVoicePostSettings(&target);
  if (from && to) *to=*from;
  return chipnomadQueueProjectRefresh(preview)!=0;
}
