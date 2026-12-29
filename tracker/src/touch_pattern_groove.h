#pragma once
#include "touch_reference.h"
#include "touch_step_editor.h"
#include "swing_ticks.h"

namespace touch {
// Editor only. Write either a native row swing ratio or a fine offset.
// Never bake the track clock or inherited swing into a new row.
struct PatternGroove {
  enum Mode { Straight, Late, Early, Swing8, Swing16 };
  enum Inherited { NoSwing, SongSwing, TrackSwing };
  Inherited inherited=NoSwing;
  enum Availability { Ready, Sound, Clock, Grid };
  Mode mode=Straight;
  Availability status=Sound;
  int amount=50,swing8Amount=50,swing16Amount=50;
  bool softOnly=false,bypass=false;
  bool irregular=false,collision=false;
  float stepUs=0,baseUs[16]{};
  int clockSwing=0;
  int nextStep=-1;
  float nextUs=0;

  bool swing() const { return mode==Swing8 || mode==Swing16; }
  int& control() { return mode==Swing8 ? swing8Amount:mode==Swing16 ? swing16Amount:amount; }
  int intensity() const { return mode==Swing8 ? swing8Amount:mode==Swing16 ? swing16Amount:amount; }
  // 50..67% of an alternating pair, on the same six-tick clock as playback.
  // Expose just the distinct audible positions, including zero.
  static int encoded(Mode m,int percent) {
    return (m==Swing8 ? 150:50)+(17*percent+50)/100;
  }
  int ratio() const { return encoded(mode,intensity()); }
  int ticks() const { return swingTicks(ratio(),mode==Swing8 ? 2:1,6); }
  int snap(int percent) const {
    const int count=mode==Swing8 ? 4:2;
    return ((percent*count+50)/100)*100/count;
  }
  static StepMask affected(Mode m,StepMask hits) {
    StepMask out;
    for (int i=0;i<16;++i)
      if (hits.has(i) && swingTicks(encoded(m,100),i,6)) out|=StepMask::single(i);
    return out;
  }
  int micros() const {
    if (swing()) return int(std::lround(ticks()*(stepUs/6)));
    return (mode==Late ? 200:mode==Early ? -200:0)*amount;
  }
  const char* inheritedLabel() const {
    return inherited==TrackSwing ? "Track swing active":"Song swing active";
  }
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
    return ticks*(stepUs/6)+row.dynamics.timingUs(stepUs>0 ? 6000000.f/stepUs:1.f);
  }
  static int effective(const Project& p,int track) {
    const auto& g=p.grooveSettings;
    return g.track[track] ? g.track[track]:g.global;
  }
  static Inherited source(const Project& p,int track) {
    return effective(p,track)%100<=50 ? NoSwing:p.grooveSettings.track[track] ? TrackSwing:SongSwing;
  }
  bool changed(const Project& p,int track) const {
    return clockSwing!=effective(p,track) || inherited!=source(p,track) ||
        stepUs!=6000000.f/std::max(p.tickRate,1.f);
  }
  void scan(const Project& p,const Phrase& ph,int track) {
    stepUs=6000000.f/std::max(p.tickRate,1.f);
    clockSwing=effective(p,track);
    inherited=source(p,track);
    nextStep=-1;
    irregular=false;
    for (int i=0;i<16;++i) {
      irregular|=RhythmReference::changesGrid(ph.rows[i]);
      baseUs[i]=offset(ph.rows[i],i,clockSwing);
    }
  }
  // Inspect the next written attack on the current Song path, bounded to
  // one successor. A repeated phrase uses the same editable mask instead.
  void successor(const Project& p,const Phrase& ph,int track) {
    const int swing=effective(p,track);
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
