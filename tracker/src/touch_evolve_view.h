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
  EvolveGroup group;
  uint64_t revision=0;

  // Called on the drawing thread before the grid. Reuse the ranking across
  // rows and ticks. Undo, Redo and changes of phrase invalidate the group.
  bool update(Project& p,int id,int track,const PlaybackStatus& status,uint64_t edit) {
    StepMask rest,change;
    if (id>=0 && id<PROJECT_MAX_PHRASES) {
      const auto& ph=p.phrases[id];
      const auto& e=ph.evolve;
      if (e.enabled() && !e.bypass && (e.frozen || evolveLive(status,track,id))) {
        if (group.phrase!=id || revision!=edit) {
          group.prepare(p,id);
          revision=edit;
        }
        const unsigned ticks=e.frozen ? e.frozenTick:status.evolve[track].ticks;
        for (int i=0;i<ph.steps();++i) if (group.position[i]) {
          if (group.rests(e,i,ticks)) rest|=StepMask::single(i);
          else if (evolveMultiplier(e,group,i,ticks)<1.f ||
                   noteTimingMs(ph.rows[i],evolveTimingMs(e,group,i,ticks))!=noteTimingMs(ph.rows[i],0))
            change|=StepMask::single(i);
        }
      } else group.phrase=-1;
    } else group.phrase=-1;
    const bool dirty=rest!=resting || change!=changed;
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
