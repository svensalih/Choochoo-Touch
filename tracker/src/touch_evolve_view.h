#pragma once
#include "chipnomad_lib.h"
#include "phrase_evolve.h"
#include <cstdio>

namespace touch {
// A snapshot of the selected source hits, not a count of voices or attacks
// already heard. A held variation is also available with the transport off.
inline bool evolveLive(const PlaybackStatus& status,int track,int id) {
  return status.transportPlaying && track>=0 && track<PROJECT_MAX_TRACKS && id>=0 &&
    status.evolve[track].phrasePlusOne==id+1;
}

struct EvolveMarks {
  StepMask resting,changed;
  int fineUs[PHRASE_STEPS]{};
  EvolveGroup group;
  evolveFill::ScaleContext accentContext{};
  uint64_t revision=0;
  int preparedTrack=-1;

  // Called on the drawing thread before the grid. Reuse the ranking across
  // rows and ticks. Undo, Redo and changes of phrase invalidate the group.
  bool update(Project& p,int id,int track,const PlaybackStatus& status,uint64_t edit,int transpose=0,int song=-1,int bar=-1) {
    StepMask rest,change;
    bool motion=false;
    if (id>=0 && id<PROJECT_MAX_PHRASES) {
      const auto& ph=p.phrases[id];
      const auto& e=ph.evolve;
      if (e.enabled() && !e.bypass && (e.frozen || evolveLive(status,track,id))) {
        const auto ctx=evolveFill::ScaleContext::at(p,track,transpose,p.scaleRoot,p.scalePreset);
        if (group.phrase!=id || revision!=edit || preparedTrack!=track ||
            (e.accent() && e.filling() && e.fill.scaleRange && !(accentContext==ctx)) ||
            (e.pitchCents && e.pitchMode && group.pitchCount &&
             (group.pitch.transpose!=ctx.transpose || group.pitch.quantRoot!=ctx.root ||
              group.pitch.quantMask!=ctx.mask))) {
          group.prepare(p,id,e,transpose,nullptr,track);
          if (e.accent() && e.filling()) {
            evolveFill::Plan plan;
            plan.prepareFor(p,ph,e);
            group.accent=plan.accent;
            if (e.fill.scaleRange) {
              evolveFill::ScalePlan scale;
              scale.build(p,id,e,plan,ctx,p.grooveSettings.pitchKey);
              group.accent=scale.accent;
              accentContext=ctx;
            }
          }
          preparedTrack=track;
          revision=edit;
        }
        const auto* live=evolveLive(status,track,id) ? &status.tracks[track]:nullptr;
        const StepMask required=e.activity && !e.filling() ?
            playbackRequiredHits(p,id,track,song,bar,live):StepMask{};
        const unsigned ticks=e.frozen ? e.frozenTick:status.evolve[track].ticks;
        for (int i=0;i<ph.steps();++i) {
          const auto& row=ph.rows[i];
          const int fine=group.timingPosition[i] ? int(std::lround(1000.*
            combinedTimingMs(row,e,evolveTimingMs(e,group,i,ticks,p.tickRate),p.tickRate))):row.dynamics.timingUs(p.tickRate);
          if (fine!=fineUs[i]) { fineUs[i]=fine; motion=true; }
          if (group.position[i] && !required.has(i) && group.rests(e,i,ticks)) rest|=StepMask::single(i);
          else if (evolveMultiplier(e,group,i,ticks)<1.f ||
                   fine!=row.dynamics.timingUs(p.tickRate))
            change|=StepMask::single(i);
          else if (group.memoryPosition[i] && (e.frozen ? e.heldLoad[i]:status.evolve[track].memoryLoad[i]))
            change|=StepMask::single(i);
          else if (group.pitchPosition[i] && evolvePitchEligible(p,row) &&
                   combinedPitch(row.dynamics.pitchCents,evolvePitch(e,group,i,ticks))!=row.dynamics.pitchCents)
            change|=StepMask::single(i);
          else if (group.startPosition[i] && evolveStartEligible(p,row)) {
            if (e.range.active()) {
              const auto& inst=p.instruments[row.instrument];
              const auto& s=inst.chip.sample;
              const auto origin=sampleMotion::originalIndex(s,inst,row,p.pitchTable.length,transpose);
              const auto w=sampleMotion::fromSample(s,sampleDecodeSliceCount(s.slice),origin);
              const auto cut=e.frozen ? sampleMotion::resolve(s,row,origin,e,group.startPosition[i],
                group.startCount,i,ticks,0,p.tickRate):status.evolve[track].cuts[i];
              if (sampleMotion::matches(s,row,cut) && (cut.first!=w.first || cut.last!=w.last))
                change|=StepMask::single(i);
              continue;
            }
            auto start=evolveSampleStart(e,group,i,ticks);
            start.baseMicros=row.dynamics.startMicros;
            const auto frames=evolveStartFrames(p,row,transpose,start);
            start.amountMs=0;
            if (frames>evolveStartFrames(p,row,transpose,start)) change|=StepMask::single(i);
          }
        }
      } else group.phrase=-1;
    } else group.phrase=-1;
    const bool dirty=motion || rest!=resting || change!=changed;
    resting=rest;
    changed=change;
    return dirty;
  }
  const char* legend() const {
    if (resting && changed) return "Evolve  x Rest  ~ Changed";
    if (resting) return "Evolve  x Rest";
    return changed ? "Evolve  ~ Changed":nullptr;
  }
  const char* rowLabel(int row,bool active,int offset) const {
    if (!resting.has(row) && !changed.has(row)) return nullptr;
    static char label[16];
    std::snprintf(label,sizeof(label),"%s%02d%s%c",active ? ">":"",row+1,
                  offset<0 ? "-":offset>0 ? "+":"",resting.has(row) ? 'x':'~');
    return label;
  }
};
}
