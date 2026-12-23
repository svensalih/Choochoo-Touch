#pragma once
#include "project.h"

// Loaded PCM is sufficient even if the original WAV has since been moved.
// A deliberately empty slot has neither a source nor any audio.
inline int missingProjectAudio(const Project& project) {
  auto missing=[](const InstrumentSample& s) {
    return (s.path[0] || s.data || s.frameCount) && (!s.data || !s.frameCount);
  };
  for (int i=0; i<PROJECT_MAX_INSTRUMENTS; ++i) {
    const auto& inst=project.instruments[i];
    if (inst.type==InstrumentType::Sample && missing(inst.chip.sample)) return i;
    if (inst.type==InstrumentType::SCWF)
      for (const auto& osc:inst.chip.scwf.oscillator) if (missing(osc)) return i;
    if (inst.type==InstrumentType::BYOWTBL)
      for (const auto& osc:inst.chip.byowtbl.oscillator) if (missing(osc)) return i;
  }
  return -1;
}

// Save As only. Never replace a song or change its backup.
int projectSaveNewCopy(Project* project, const char* path);
