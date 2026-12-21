#pragma once
#include "chipnomad_lib.h"

// Preview has its own effect buffers. Match the song's routing and timing
// without borrowing runtime state or copying the project's instruments.
inline void copyPreviewReturns(Project& preview, const Project& song) {
  preview.perceptualEffects=song.perceptualEffects;
  preview.reverbReturn=song.reverbReturn;
  preview.reverbTime=song.reverbTime;
  preview.reverbDamping=song.reverbDamping;
  preview.reverbFilterCutoffHz=song.reverbFilterCutoffHz;
  preview.reverbHighpassCutoffHz=song.reverbHighpassCutoffHz;
  preview.reverbAlgorithm=song.reverbAlgorithm;
  preview.beadsReverbTime=song.beadsReverbTime;
  preview.beadsReverbTone=song.beadsReverbTone;
  preview.beadsReverbHighpassCutoffHz=song.beadsReverbHighpassCutoffHz;
  preview.delayReturn=song.delayReturn;
  preview.delayReverbSend=song.delayReverbSend;
  preview.delayTicks=song.delayTicks;
  preview.delayFeedback=song.delayFeedback;
  preview.delayFilterCutoffHz=song.delayFilterCutoffHz;
  preview.delayAlgorithm=song.delayAlgorithm;
  preview.echoDiffuse=song.echoDiffuse;
  preview.echoAge=song.echoAge;
  preview.echoHighpassCutoffHz=song.echoHighpassCutoffHz;
  preview.tapeDivision=song.tapeDivision;
  preview.tapeHeads=song.tapeHeads;
  preview.tapeTone=song.tapeTone;
  preview.tapeFlutter=song.tapeFlutter;
  preview.tapeSpring=song.tapeSpring;
}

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
