// Forecast early attacks only as they enter the current render interval.
// Re-evaluate the future on each tick so a live edit never has to wait for
// a prefetched beat. 50 ticks at 500 BPM plus Swing, early reads and Drift.
static void forecastTiming(ChipNomadState* engine,int index,const DriftInput& input) {
  auto& state=engine->playbackState;
  auto* p=state.p;
  auto& t=state.tracks[index];
  auto& q=state.timing[index];
  if (t.mode==PlaybackMode::stopped || t.mode==PlaybackMode::phraseRow ||
      t.songRow==EMPTY_VALUE_16 || t.queue.mode!=PlaybackMode::none ||
      t.queue.liveAction!=LiveQueueAction::none || t.speedPhase>=6 ||
      p->grooves[t.grooveIdx].speed[t.grooveRow]!=6 ||
      t.speedRatio!=(p->signedTrackSpeed ? 0:9)) return;
  int song=t.songRow,chain=t.chainRow,step=t.phraseRow;
  auto phase=t.cyclePhase;
  const auto& d=t.drift;
  const int horizon=std::min(50,std::max(24,int(std::ceil(p->tickRate*.25))))+7;
  const int distance=6-int(t.speedPhase);
  const int maxRows=d.wide ? 24:10;
  // Forecast from the same clock for the whole window. Candidate source
  // ticks increase monotonically, even across a loop or a Cycle boundary.
  auto future=d;
  int projected=1;
  int owners[24];
  int owner=playbackResolvePhraseAt(p,song,index,chain);
  for (int n=1;n<=maxRows;++n) {
    const int ticks=distance+6*(n-1);
    if ((d.wide ? ticks*.4:ticks)>horizon) break;
    owners[n-1]=owner;
    if (!forecastPosition(state,index,t,song,chain,step,phase)) break;
    const int id=owner=playbackResolvePhraseAt(p,song,index,chain);
    if (id>=PROJECT_MAX_PHRASES) break;
    const auto& ph=p->phrases[id];
    if (step<0 || step>=ph.steps()) break;
    const int source=ph.sourceStep(step,phase);
    const auto& row=ph.rows[source];
    if (!driftRowFX(p,row,true)) break; // no speculative reads across jumps
    const auto grid=t.gridStep+n;
    if (!extendedTiming(ph,source) || timingOwns(q,grid,song,chain,step) ||
        !driftHit(p,t,row) || !evolveVelocityEligible(*p,row)) continue;
    int active=0;
    for (int k=0;k<n;++k) if (owners[k]==id) active+=k ? 6:distance;
    const int offset=grooveOffset(p,index,source,row,6,t.swingPhase+t.phraseRow+n);
    float ms=0;
    const double shift=timingTicks(engine,index,id,source,active,ms);
    double when=ticks;
    if (d.wide && !d.blocked) {
      // d now describes the next source tick, relative to the next callback.
      // Even a follower catching up needs at least 0.4 tick per step
      // of its clock. Skip projections that cannot enter this interval.
      if (d.due()+(ticks-1)*.4+offset+shift>=0.) continue;
      for (;projected<ticks;++projected) {
        if (input.leader==index) future.advance(input.settings,p->tickRate,input.span);
        else future.stepTo(state.driftTimeline[input.leader].at(input.source,future.lead+2,
                input.settings,p->tickRate,input.span)*input.percent/100.,.6);
      }
      when=1.+future.due();
    } else if (d.random && !d.wide) {
      when+=double(d.nextShift)*p->tickRate/engine->sampleRate;
    }
    const double due=when+offset+shift;
    if (due>=1.-1.e-7) continue;
    if (auto* print=chipnomadPhrasePrint(engine)) print->timing(index,grid,ms,true);
    reserveTiming(q,grid,song,chain,step,id,source,phase,due);
  }
}

// A monophonic track has one attack slot per transport tick. Give a normal
// grid hit priority, then drain collisions by deadline and source order.
// This also keeps two crossing notes from overwriting one another.
static void dispatchTiming(ChipNomadState* engine,int index,const DriftInput& input,int frames) {
  if (frames<2 || engine->sampleRate<=0) return;
  auto& state=engine->playbackState;
  auto& t=state.tracks[index];
  auto& q=state.timing[index];
  forecastTiming(engine,index,input);
  if (!q.pending) return;
  TimingReservation* next=nullptr;
  for (auto& h:q.hits) if (h.pending) {
    if (h.remaining<1.-1.e-7 && (!next || h.remaining<next->remaining ||
        (h.remaining==next->remaining && h.grid<next->grid))) next=&h;
    h.remaining-=1.;
  }
  if (!next || t.note.noteTriggered || (state.activityWaiting&(1u<<index))) return;
  auto h=*next;
  next->pending=false;
  --q.pending;
  if (t.mode==PlaybackMode::stopped ||
      playbackResolvePhraseAt(state.p,h.song,index,h.chain)!=h.phrase) return;
  const auto& ph=state.p->phrases[h.phrase];
  if (h.step>=ph.steps() || ph.sourceStep(h.step,h.phase)!=h.source ||
      !evolveVelocityEligible(*state.p,ph.rows[h.source]) || t.midiHeld || t.midiPending) return;
  auto& d=t.drift;
  d.delay=std::clamp(int(std::lround((1.+h.remaining)*frames)),0,frames-1);
  d.tickFrames=frames;
  std::swap(t.songRow,h.song);
  std::swap(t.chainRow,h.chain);
  std::swap(t.phraseRow,h.step);
  std::swap(t.cyclePhase,h.phase);
  std::swap(t.gridStep,h.grid);
  const int early=t.earlyRow;
  t.earlyRow=-1;
  readRowOrJump(&state,index,0,engine,true);
  t.earlyRow=early;
  std::swap(t.gridStep,h.grid);
  std::swap(t.cyclePhase,h.phase);
  std::swap(t.phraseRow,h.step);
  std::swap(t.chainRow,h.chain);
  std::swap(t.songRow,h.song);
}
