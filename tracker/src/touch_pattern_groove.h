#pragma once
#include "touch_reference.h"
#include "touch_step_editor.h"
#include "swing_ticks.h"

namespace touch {
// A Pattern edit only. The project keeps ordinary fine offsets. Capture the
// local clock for gap estimates, never bake inherited swing into a new row.
struct PatternGroove {
  enum Mode { Straight, Late, Early };
  enum Availability { Ready, Sound, Clock, Grid };
  Mode mode=Straight;
  Availability status=Sound;
  int amount=50;
  bool softOnly=false,bypass=false;
  bool irregular=false,collision=false;
  float stepUs=0,baseUs[16]{};
  int nextStep=-1;
  float nextUs=0;

  int micros() const { return (mode==Late ? 200:mode==Early ? -200:0)*amount; }
  bool active() const { return !bypass && micros()!=0; }
  const char* reason() const {
    if (status==Sound) return "Use a one-shot or chop";
    if (status==Clock) return "Check speed or tables";
    if (status==Grid) return "Check grid FX";
    return "";
  }
  Availability available(Project& p,const PhraseRow& row,const PlaybackTrackState* live) const {
    if (irregular) return Grid;
    if (!evolveVelocityEligible(p,row)) return Sound;
    return StepEditor::fineClock(p,live) ? Ready:Clock;
  }
  float offset(const PhraseRow& row,int i,int inherited) const {
    const int swing=row.swing ? row.swing:inherited;
    const int ticks=std::clamp(int(row.timing)+swingTicks(swing,i,6),-5,5);
    return ticks*(stepUs/6)+row.dynamics.micros;
  }
  void scan(const Project& p,const Phrase& ph,int track) {
    stepUs=6000000.f/std::max(p.tickRate,1.f);
    const auto& g=p.grooveSettings;
    const int swing=g.track[track] ? g.track[track]:g.global;
    irregular=false;
    for (int i=0;i<16;++i) {
      irregular|=RhythmReference::changesGrid(ph.rows[i]);
      baseUs[i]=offset(ph.rows[i],i,swing);
    }
  }
  // Inspect the next written attack on the current Song path, bounded to
  // one successor. A repeated phrase uses the same editable mask instead.
  void successor(const Project& p,const Phrase& ph,int track) {
    const auto& g=p.grooveSettings;
    const int swing=g.track[track] ? g.track[track]:g.global;
    for (int i=0;i<ph.steps();++i) {
      const auto& row=ph.rows[ph.sourceStep(i,{})];
      if (RhythmReference::changesGrid(row)) return;
      if (row.note==EMPTY_VALUE_8 || row.dynamics.rest) continue;
      nextStep=i;
      nextUs=offset(row,i,swing);
      return;
    }
  }
};
}
