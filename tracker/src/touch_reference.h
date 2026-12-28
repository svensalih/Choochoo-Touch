#pragma once
#include "touch_note.h"
#include "playback_internal.h"

namespace touch {
// A snapshot of ONE occurrence, measured from Song Play at the selected row.
// The same target source step can coincide with several different reference
// steps. Only an unambiguous hit or gap can be used by a static edit.
struct RhythmReference {
  enum State { Empty, Ready, Shared, Irregular };
  State state=Empty;
  int track=-1, instrument=-1;
  StepMask hits,gaps,unsafe;

  bool allows(int step,bool with) const {
    return state==Ready && !unsafe.has(step) && hits.has(step)!=gaps.has(step) &&
           hits.has(step)==with;
  }
  bool operator==(const RhythmReference& b) const {
    return state==b.state && track==b.track && hits==b.hits && gaps==b.gaps && unsafe==b.unsafe;
  }

  static bool playable(const Project& p,int id) {
    if (id<0 || id>=PROJECT_MAX_INSTRUMENTS || !p.pitchTable.length) return false;
    const auto& inst=p.instruments[id];
    return inst.type!=InstrumentType::none && (inst.type!=InstrumentType::Sample ||
      (inst.chip.sample.data && inst.chip.sample.frameCount));
  }
  static bool changesGrid(const PhraseRow& row) {
    for (auto fx:row.fx)
      if (fx.command==fxHOP || fx.command==fxSNG || fx.command==fxGRV ||
          fx.command==fxGGR || fx.command==fxSPD) return true;
    return false;
  }
  struct Cursor {
    int song,track,bar=0,step=0;
    CyclePhase phase{};
    int id(Project& p) const { return playbackResolvePhraseAt(&p,song,track,bar); }
    bool advance(Project& p,const Phrase& ph,bool loop) {
      if (++step<ph.steps()) return true;
      step=0;
      phase=ph.nextPhase(phase);
      return playbackNextChainPosition(&p,track,PlaybackMode::song,loop,song,bar) &&
             id(p)<PROJECT_MAX_PHRASES;
    }
  };

  // A new hit can change an inherited instrument/level in a later phrase.
  // Stop at the first written note. A long unresolved run is conservative.
  static bool inheritsNext(Project& p,Cursor cursor,bool loop) {
    if (!playbackNextChainPosition(&p,cursor.track,PlaybackMode::song,loop,cursor.song,cursor.bar))
      return false;
    const Cursor first=cursor;
    for (int n=0;n<16*PHRASE_STEPS;n++) {
      int id=cursor.id(p);
      if (id>=PROJECT_MAX_PHRASES) return false;
      const auto& ph=p.phrases[id];
      const auto& row=ph.rows[ph.sourceStep(cursor.step,cursor.phase)];
      if (changesGrid(row)) return true;
      if (row.note<p.pitchTable.length)
        return row.instrument==EMPTY_VALUE_8 || row.volume==EMPTY_VALUE_16;
      if (!cursor.advance(p,ph,loop)) return false;
      if (!cursor.step && cursor.song==first.song && cursor.bar==first.bar &&
          cursor.phase.period==first.phase.period && cursor.phase.offset==first.phase.offset) return false;
    }
    return true;
  }

  // The target may be shared on a different row of the chosen track.
  // Applying here must never also edit the reference track.
  static bool uses(Project& p,int t,int phrase) {
    if (phrase<0) return false;
    for (int song=0;song<PROJECT_MAX_LENGTH;++song) {
      if (p.song[song][t]>=PROJECT_MAX_CHAINS) continue;
      for (int bar=0;bar<playbackResolveLengthAt(&p,song,t);++bar)
        if (playbackResolvePhraseAt(&p,song,t,bar)==phrase) return true;
    }
    return false;
  }

  void scan(Project& p,int song,int target,int bar,int phrase,int ref,bool loop) {
    *this={};
    const int tracks=std::min(int(p.tracksCount),PROJECT_MAX_TRACKS);
    if (ref<0 || ref>=tracks || target<0 || target>=tracks || target==ref ||
        song<0 || song>=PROJECT_MAX_LENGTH || bar<0 || bar>=16 ||
        phrase>=PROJECT_MAX_PHRASES || p.song[song][ref]>=PROJECT_MAX_CHAINS) return;
    track=ref;
    if (uses(p,ref,phrase) || (phrase<0 && p.song[song][ref]==p.song[song][target])) {
      state=Shared;return;
    }
    Cursor other{song,ref};
    if (other.id(p)>=PROJECT_MAX_PHRASES) return;
    // Ready means that a written hit occurred inside the target time window.
    bool running=true;
    int lastInstrument=-1,level=100;
    auto read=[&](int source) {
      if (!running) {
        if (source>=0) unsafe|=StepMask::single(source);
        return true;
      }
      const auto& ph=p.phrases[other.id(p)];
      const auto& row=ph.rows[ph.sourceStep(other.step,other.phase)];
      if (changesGrid(row)) return false;
      if (row.instrument!=EMPTY_VALUE_8) lastInstrument=row.instrument;
      if (row.volume!=EMPTY_VALUE_16) level=row.volume;
      if (source>=0) {
        const auto mask=StepMask::single(source);
        if (row.note<p.pitchTable.length && level && !row.dynamics.rest) {
          if (!playable(p,lastInstrument)) unsafe|=mask;
          else {
            if (instrument<0) instrument=lastInstrument;
            hits|=mask;
          }
        } else gaps|=mask;
      }
      running=other.advance(p,ph,loop);
      return true;
    };
    CyclePhase phase{};
    for (int b=0;b<=bar;++b) {
      const int id=playbackResolvePhraseAt(&p,song,target,b);
      const bool current=b==bar;
      if ((!current && id>=PROJECT_MAX_PHRASES) ||
          (current && id!=(phrase<0 ? EMPTY_VALUE_16:phrase))) { state=Irregular;return; }
      const auto& ph=readPhrase(p,id);
      for (int i=0;i<ph.steps();++i) {
        const int row=ph.sourceStep(i,phase);
        if (changesGrid(ph.rows[row]) || !read(current ? row:-1)) { state=Irregular;return; }
      }
      if (current && phrase>=0 &&
          inheritsNext(p,{song,target,bar,0,ph.nextPhase(phase)},loop)) {
        for (int i=ph.steps()-1;i>=0;--i) {
          int row=ph.sourceStep(i,phase);
          if (ph.rows[row].note<p.pitchTable.length) break;
          unsafe|=StepMask::single(row);
        }
      }
      phase=ph.nextPhase(phase);
    }
    if (hits) state=Ready;
  }
};
} // namespace touch
