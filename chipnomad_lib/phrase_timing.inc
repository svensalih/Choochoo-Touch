// Extended Evolve Timing. Keep the transport running on the original grid.
// Cache only occurrences that are due early or waiting for their late attack.
// No sample pointers or mutable RNG state survive across audio snapshots.
static bool extendedTiming(const Phrase& ph,int source) {
  const auto& row=ph.rows[source];
  return (row.dynamics.wideTiming && row.dynamics.micros) ||
         (ph.evolve.timingMode && ph.evolve.timing && !ph.evolve.bypass && ph.evolve.selected(source));
}

static bool timingOwns(const TimingQueue& q,uint64_t grid,int song,int chain,int step) {
  const auto& h=q.hits[grid%TimingQueue::slots];
  return h.claimed && h.grid==grid && h.song==song && h.chain==chain && h.step==step;
}

static double timingTicks(ChipNomadState* engine,int index,int id,int source,int activeTicks,float& ms) {
  const double rate=engine->playbackState.p->tickRate;
  const int shift=playbackEvolveFrames(engine,index,id,source,activeTicks,&ms);
  // One beat or 250 ms, whichever is longer. Also bounds repeated prints
  // and a long absolute shift reopened at a much faster tempo.
  const double limit=std::min(50.,std::max(24.,rate*.25));
  return std::clamp(shift*rate/engine->sampleRate,-limit,limit);
}

static void reserveTiming(TimingQueue& q,uint64_t grid,int song,int chain,int step,
                          int id,int source,CyclePhase phase,double remaining) {
  auto& h=q.hits[grid%TimingQueue::slots];
  if (!h.pending) ++q.pending;
  h={grid,song,chain,step,id,source,phase,remaining,true,true};
}

// Called before the ordinary Swing / Microtiming read. The new deadline
// already includes both, so they must never be applied a second time.
static bool deferTiming(ChipNomadState* engine,int index,int id,int source,int offset) {
  auto& state=engine->playbackState;
  auto& t=state.tracks[index];
  auto& q=state.timing[index];
  if (timingOwns(q,t.gridStep,t.songRow,t.chainRow,t.phraseRow)) return true;
  const auto& ph=state.p->phrases[id];
  const auto& row=ph.rows[source];
  if (!extendedTiming(ph,source) || engine->frameSampleCounter<2 ||
      !driftHit(state.p,t,row) || !evolveVelocityEligible(*state.p,row)) return false;
  const auto& d=t.drift;
  const double clock=d.wide ? d.due():double(d.shift)*state.p->tickRate/engine->sampleRate;
  float ms=0;
  const double due=clock+offset+timingTicks(engine,index,id,source,0,ms);
  if (auto* print=chipnomadPhrasePrint(engine)) print->timing(index,t.gridStep,ms,true);
  reserveTiming(q,t.gridStep,t.songRow,t.chainRow,t.phraseRow,id,source,t.cyclePhase,due);
  return true;
}

// Advance a private cursor, respecting the same explicit loop and bounce
// boundaries as moveToNextPhraseRow. Never advance the actual Cycle phase.
static bool forecastPosition(PlaybackState& s,int index,const PlaybackTrackState& t,
                             int& song,int& chain,int& step,CyclePhase& phase) {
  auto* p=s.p;
  const int id=playbackResolvePhraseAt(p,song,index,chain);
  if (id>=PROJECT_MAX_PHRASES) return false;
  const auto& ph=p->phrases[id];
  const auto& loop=s.loopRange;
  const auto& stop=s.stopRange;
  const bool wrap=t.loop && loop.enabled && song==loop.endSongRow;
  if (wrap && loop.level==2 && chain==loop.endChainRow && step==loop.endPhraseRow) {
    step=loop.startPhraseRow;
    return true;
  }
  if (stop.enabled && stop.level==2 && step==stop.endPhraseRow) return false;
  if (step+1>=ph.steps()) {
    phase=ph.nextPhase(phase);
    const bool end=chain+1>=playbackResolveLengthAt(p,song,index) ||
                   playbackResolvePhraseAt(p,song,index,chain+1)==EMPTY_VALUE_16;
    if (wrap && ((loop.level==1 && chain==loop.endChainRow) || (!loop.level && end))) {
      song=loop.startSongRow;chain=loop.startChainRow;step=loop.startPhraseRow;
      return true;
    }
    if (stop.enabled && ((stop.level==1 && chain==stop.endChainRow) ||
        (!stop.level && end && song==stop.endSongRow))) return false;
  }
  return advanceTimingPosition(p,index,t,song,chain,step);
}
