// Temporary editor for a selection on one Phrase track.
static Batch batch;
static uint64_t suggestionRevision;
static bool confirmGrooveStop=false;
static bool batchStops() {
  return batch.op==BatchOp::fill && batch.fill>=5 &&
         touch::fxValues::stops(chipnomadState->project,batch.fx);
}
static HumanChoices choices;
static bool batchOpen, rhythmDirty, swingEdited, lengthAvailable;
static int batchTrack=-1;
static int appliedEvolve=-1;
static EvolveGroup protectGroup;
static int batchSong=-1,batchBar=-1;
static int batchPhrase=-1, batchInstrument=-1;
static void layoutEvolve();
static int fillTranspose(const Project& p);
static int eqFirst,eqNotes;
static void loadBatchEQ() {
  auto& p=chipnomadState->project;
  auto& row=::touch::readPhrase(p,batchPhrase).rows[eqFirst];
  instrumentEQDefaults(&batch.eq);
  batch.bypass=false;
  if (batch.scope==0) {
    for (int b=0;b<3;b++) {
      if (row.noteEQ.hz[b]) batch.eq.bands[b].frequency=row.noteEQ.hz[b];
      batch.eq.bands[b].gain=row.noteEQ.gain[b];
      if (row.noteEQ.q[b]) batch.eq.bands[b].q=row.noteEQ.q[b];
    }
    batch.bypass=row.noteEQ.bypass;
  } else if (batch.scope==1 && batchInstrument>=0) {
    auto& inst=p.instruments[batchInstrument];
    if (inst.eq<PROJECT_EQ_BANKS) batch.eq=p.eqBanks[inst.eq];
    batch.bypass=inst.eqBypass;
  } else if (batch.scope==2) {
    batch.eq=p.masterEQ;
    batch.bypass=p.grooveSettings.masterBypass;
  }
}
static bool validBatch();
#include "touch_eq.inc"
static bool validBatch() {
  return currentScreen==&screenPhrase && batchPhrase==touchPhraseIndex() &&
    batchTrack==*pSongTrack && (!suggestMenu || (batchSong==*pSongRow &&
      batchBar==*pChainRow && suggestionRevision==editHistoryRevision())) && (!batch.single ||
      (tools==Dock::step && touchPhraseRow()==batch.first()));
}

static void closePrint() {
  auto& v=evolvePanel;
  if (!v.printing) return;
  if (v.printArmed) if (auto* capture=chipnomadPhrasePrint(chipnomadState)) capture->cancel();
  if (v.printStarted) chipnomadQueuePlaybackStop(chipnomadState);
  v.printArmed=v.printing=v.printStarted=false;
  v.printBars=0;
}
static void cancelBatch() {
  if (!batchOpen) return;
  closePrint();
  // An Apply can still be waiting for its audio slot when Done or Cancel
  // is tapped. The committed project is already the correct exit target.
  stopBeatPreview();
  if (eqMenu) { closeEQ(); eqMenu=false; }
  batchOpen=rhythmDirty=suggestMenu=humanMenu=evolveMenu=driftMenu=followMenu=batch.single=false;
  if (batch.rhythm()) appPublishProjectEdit();
  touchInvalidate();
}

static bool originalBatch() {
  if (suggestMenu) return !batch.suggestion.added();
  if (evolveMenu) {
    const auto& e=chipnomadState->project.phrases[batchPhrase].evolve;
    const auto next=batch.evolveValues(false);
    if (next.frozen && next.range.active()) for (int i=0;i<PHRASE_STEPS;++i)
      if (next.selected(i) && !(chipnomadState->project.phrases[batchPhrase].rows[i].dynamics.held==batch.heard[i])) return false;
    return !batch.evolveBypass && e.range==next.range && e.pitchCents==next.pitchCents &&
      (!e.range.grid || !memcmp(e.beats,next.beats,sizeof(e.beats))) &&
      e.memory==next.memory && e.healing==next.healing &&
      !memcmp(e.heldLoad,next.heldLoad,sizeof(e.heldLoad)) &&
      e.pitchDirection==next.pitchDirection && e.semitones==next.semitones &&
      e.pitchMode==next.pitchMode && e.ownKey==next.ownKey && e.pitchKey==next.pitchKey &&
      (!batch.updateKey() || chipnomadState->project.grooveSettings.pitchKey==batch.projectKey) &&
      e.startMs==next.startMs && e.velocity==next.velocity && e.velocityMode==next.velocityMode && e.timing==next.timing &&
      e.timingMode==next.timingMode && e.timingDirection==next.timingDirection && e.timingBeats==next.timingBeats &&
      e.frozen==next.frozen && e.frozenTick==next.frozenTick &&
      e.activity==next.activity && e.activityMode==next.activityMode && e.duration==next.duration &&
      e.fill==next.fill && e.buildActivity==next.buildActivity && !memcmp(e.protectedRows,next.protectedRows,sizeof(e.protectedRows)) &&
      e.recovery==next.recovery && !memcmp(e.mask,next.mask,sizeof(e.mask));
  }
  if (driftMenu) {
    const auto& d=chipnomadState->project.grooveSettings.drift[batchTrack];
    const auto link=chipnomadState->project.grooveSettings.links[batchTrack];
    if (followMenu && !batch.followSource) return true;
    if (batch.followSource && !batch.driftBypass)
      return link.source==batch.followSource && link.percent==batch.followAmount;
    if (link.source) return false;
    if (batch.driftBypass || !batch.driftAmount) return !d.amount;
    auto v=batch.driftValues();
    return d.amount==v.amount && d.speed==v.speed && d.pull==v.pull &&
           d.direction==v.direction && d.beats==v.beats && d.limit==v.limit &&
           d.mode==v.mode && d.end==v.end && d.target==v.target;
  }
  return (humanMenu && choices.current<0) ||
         (batch.op==BatchOp::swing && !swingEdited) ||
         (batch.op==BatchOp::timing && !batch.single && !batch.delta);
}

static void loadSwing() {
  const auto& p=chipnomadState->project;
  int encoded=batch.scope==2 ? p.grooveSettings.global : batch.scope==1 ?
    p.grooveSettings.track[batchTrack] : ::touch::readPhrase(p,batchPhrase).rows[batch.first()].swing;
  batch.amount=encoded%100;
  batch.division=encoded>=100;
  swingEdited=false;
}

static void openBatch(int op,bool single=false) {
  if (!batch.mask) return;
  if (touchPhraseIndex()<0 && BatchOp(op)!=BatchOp::fill) {
    screenMessage(MESSAGE_TIME,"Add notes first");
    return;
  }
  confirmGrooveStop=false;
  batchPhrase=touchPhraseIndex();
  batchTrack=*pSongTrack;
  batchSong=*pSongRow;
  batchBar=*pChainRow;
  batch.single=single;
  auto& p=chipnomadState->project;
  auto& row=::touch::readPhrase(p,batchPhrase).rows[batch.first()];
  batch.op=BatchOp(op);
  eqMenu=batch.op==BatchOp::eq;
  driftMenu=batch.op==BatchOp::drift;
  evolveMenu=batch.op==BatchOp::evolve;
  if (evolveMenu) {
    evolvePanel={};
    batch.prepareEvolve(p,batchPhrase,tools==Dock::selection);
    protectGroup.prepare(p,batchPhrase,batch.evolveValues(true));
    layoutEvolve();
    if (!batch.evolveVelocityHits && !batch.evolveStarts && !batch.evolvePitches && !p.phrases[batchPhrase].evolve.enabled()) {
      screenMessage(MESSAGE_TIME,batch.evolveOutsideCycle ? "Select hits inside Cycle":"Select one-shots or chops");
      evolveMenu=false;
      return;
    }
    rhythmDirty=true;
  }
  if (driftMenu) {
    const auto d=p.grooveSettings.drift[batchTrack];
    const auto link=p.grooveSettings.links[batchTrack];
    followMenu=link.source!=0;
    batch.followSource=link.source;
    batch.followAmount=link.source ? link.percent:100;
    batch.driftAmount=d.amount;
    batch.driftDirection=d.direction;
    batch.driftLimit=d.limit;
    batch.driftMode=d.mode;
    driftLayout=batch.directed() ? batch.driftMode:-1;
    batch.rateEnd=d.mode==DriftSettings::Rate ? d.end:DriftSettings::Milliseconds;
    batch.endMs=batch.rateEnd==DriftSettings::Milliseconds && d.mode==DriftSettings::Rate ? d.target:100;
    batch.endBeat=batch.rateEnd==DriftSettings::Beats ? d.target:6;
    batch.cycleEnd=d.mode==DriftSettings::FullCycle ? d.end:DriftSettings::Phrase;
    batch.cyclePower=5;
    if (d.mode==DriftSettings::FullCycle) {
      batch.cyclePower=0;
      while ((1<<batch.cyclePower)<d.target) ++batch.cyclePower;
    }
    batch.driftBeats=d.beats;
    batch.driftAlternate=-1;
    batch.driftSpeed=d.amount ? d.speed:1;
    batch.driftReturn=d.amount ? d.pull:35;
    batch.driftBypass=false;
  }
  if (eqMenu) {
    eqFirst=batch.first();
    eqNotes=0;
    for (int i=0;i < ::touch::readPhrase(p,batchPhrase).steps();++i) {
      if (!(batch.mask.has(i)) || ::touch::readPhrase(p,batchPhrase).rows[i].note>=p.pitchTable.length) continue;
      if (!eqNotes) eqFirst=i;
      ++eqNotes;
    }
  }
  batchInstrument=touchFXInstrument(eqMenu ? eqFirst:batch.first());
  if (batchInstrument>=PROJECT_MAX_INSTRUMENTS) batchInstrument=cInstrument;
  if (batchInstrument<0 || batchInstrument>=PROJECT_MAX_INSTRUMENTS ||
      p.instruments[batchInstrument].type==InstrumentType::none) batchInstrument=-1;
  humanMenu=batch.op==BatchOp::humanize;
  batch.instrument=batchInstrument<0 ? 0:batchInstrument;
  batch.note=row.note<p.pitchTable.length ? row.note:sampleRoot(p.pitchTable);
  batch.volume=row.volume==EMPTY_VALUE_16 ? 100:row.volume;
  batch.scope=0;
  if (batch.fill>=5) batch.fx=row.fx[batch.fill-5];
  if (eqMenu) {
    ++eqVisit;
    spectrumFrame=nullptr;
    chipnomadReadSpectrum(chipnomadState); // discard a window from an earlier visit
    openEQScope(eqNotes ? 0:batchInstrument>=0 ? 1:2);
  }
  if (batch.op==BatchOp::timing) batch.delta=single ? row.timing:0;
  if (batch.op==BatchOp::swing) loadSwing();
  batchOpen=true;
  if (humanMenu) {
    lengthAvailable=false;
    for (int i=0;i < ::touch::readPhrase(p,batchPhrase).steps();++i) {
      auto& step=::touch::readPhrase(p,batchPhrase).rows[i];
      if ((batch.mask.has(i)) && step.note<p.pitchTable.length)
        for (auto fx:step.fx) if (fx.command==fxOFF && fx.value) lengthAvailable=true;
    }
    choices.suggest(batch);
    rhythmDirty=true;
  }
}
// All rhythm controls share the same range for taps and horizontal drags.
struct RhythmControl {
  int* field=nullptr;
  int low=0,high=0,step=1;
  int value() const {
    // A shorter Cycle wraps a saved rotation without rewriting it.
    if (field==&batch.rotation && *field>=0) return *field%batch.fillSpan;
    return std::clamp(*field,low,high);
  }
  // Quadratic travel gives finer resolution near zero. The same transform
  // is used by the thumb and by taps, including both endpoints.
  bool pitch() const { return field==&batch.evolvePitch; }
  bool progressive() const { return (pitch() && !batch.evolveSemitones) || field==&batch.endMs || (field==&batch.driftAmount && !batch.driftBeats); }
  bool wideMs() const { return field==&batch.evolveTiming && !batch.timingBeats && batch.timingMode; }
  int thumb() const {
    if (wideMs()) return value()<=30 ? int(std::lround(value()*127.5/30)):
      int(std::lround(127.5+(value()-30)*127.5/(high-30)));
    return progressive() ? int(std::lround(255.*std::sqrt(value()/double(high)))):
      scale(value()-low,high-low+1,255);
  }
  int at(int x,int width) const {
    if (pitch() && batch.evolveSemitones) return 100*scale(x,width,high/100);
    if (wideMs()) {
      const double u=std::clamp(x/double(std::max(1,width-1)),0.,1.);
      return int(std::lround(u<=.5 ? 60*u:30+(u-.5)*2*(high-30)));
    }
    if (!progressive()) return low+scale(x,width,high-low);
    const double t=std::clamp(x/double(std::max(1,width-1)),0.,1.);
    return std::max(low,int(std::lround(high*t*t)));
  }
  void set(int v,bool finish=true) const {
    v=std::clamp(v,low,high);
    if (pitch() && batch.evolveSemitones) v=100*((v+50)/100);
    if (batch.op==BatchOp::swing) {
      swingEdited=true;
      if (v==49) v=0; // one position below 50% clears this override
    }
    auto& groove=batch.suggestion.groove;
    if (suggestMenu && groove.swing() && field==&groove.control()) v=groove.snap(v);
    if (field==&batch.driftAmount && *field!=v) batch.driftAlternate=-1;
    if (field==&batch.evolveTiming && *field!=v) batch.timingAlternate=-1;
    const bool changed=*field!=v;
    *field=v;
    if (driftMenu) batch.driftBypass=false;
    if (evolveMenu) {
      batch.evolveBypass=false;
      if (field==&batch.sensitivity) batch.startPlan.transient=uint8_t(v+1);
      if (finish && field==&batch.evolveStartMs && !v) {
        batch.startPlan={};
        evolvePanel.cutOpen=false;
      }
      if (finish && field==&batch.evolveVelocity && !v) batch.evolveMode=EvolveSettings::Rotate;
      if (field==&batch.ghostLow) batch.ghostHigh=std::max(v,batch.ghostHigh);
      if (field==&batch.ghostHigh) batch.ghostLow=std::min(v,batch.ghostLow);
      if (changed && batch.euclid && (field==&batch.rotation || field==&batch.fillExtra)) {
        auto& p=chipnomadState->project;
        batch.prepareFill(p,p.phrases[batchPhrase]);
        if (batch.scaling()) batch.refreshScale(p,batchPhrase,batchTrack,fillTranspose(p));
      }
      if (finish && field==&batch.fillExtra && batch.canMutate() && batch.mutationCount())
        batch.mutationHits=std::min(batch.mutationHits,batch.mutationCount());
      if (finish && (field==&batch.evolveActivity || field==&batch.fillExtra) && !v) {
        batch.fillMode=batch.fillExisting=batch.fillScale=false;
        batch.euclid=false;
        batch.rotation=-1;
        batch.scaleRange=5;batch.scaleRelative=batch.scaleWide=batch.scaleConnect=false;
        batch.fillExtra=batch.evolveActivity=batch.mutationHits=0;
        batch.mutationSpeed=1;
        batch.mutationReturn=2;
        batch.activityMode=EvolveSettings::Weakest;
        batch.buildActivity=false;
        batch.protectedRows=0;
      }
      if (finish && field==&batch.evolvePitch && !v && !batch.scaling()) {
        batch.pitchMode=EvolveSettings::Turn;
        batch.localKey=false;
        batch.projectKey=chipnomadState->project.grooveSettings.pitchKey;
        evolvePanel.keyOpen=false;
      }
      if (finish && field==&batch.evolveTiming && !v) {
        batch.timingMode=EvolveSettings::Turn;
        batch.timingSide=batch.timingBeats=0;
        batch.timingAlternate=-1;
      }
      // Keep all physical rows fixed until the finger lifts, even at zero.
      if (finish) layoutEvolve();
    }
    if (humanMenu) choices.adjust(batch);
    if (suggestMenu && changed) {
      batch.suggestion.hearDraft();
      batch.suggestion.rebuild();
    }
    rhythmDirty=!suggestMenu || batchPhrase>=0;
    touchInvalidate();
  }
};
static int driftReference(int end) {
  const auto& d=chipnomadGetPlaybackStatus(chipnomadState)->tracks[batchTrack].drift;
  if (d.travel.mode && d.travel.end==end && !d.following) return d.travel.span;
  return playbackDriftSpan(&chipnomadState->project,*pSongRow,batchTrack,*pChainRow,end);
}
static RhythmControl rhythmControl(int r) {
  if (suggestMenu) {
    if (patternPad!=PatternPad::none) return {};
    auto& s=batch.suggestion;
    if (suggestView==SuggestView::human) {
      if (r==6) return {&s.human.amount,0,100};
      return {};
    }
    if (suggestView==SuggestView::groove) {
      if (r==6 && s.groove.mode!=PatternGroove::Straight) return {&s.groove.control(),0,100};
      return {};
    }
    if (suggestView==SuggestView::accent) {
      if (r==6 && s.accent.mode!=PatternAccent::Flat) return {&s.accent.amount,0,100};
      return {};
    }
    if (s.fixed && s.style>=RhythmSuggestions::Offbeat && r==8) return {&s.shift,-8,8};
    if (suggestView==SuggestView::euclidean && r==4) return {&s.hits,1,s.grid};
    if (suggestView!=SuggestView::pick && !batch.suggestion.fixed && r==3 && batch.suggestion.capacity>1)
      return {&batch.suggestion.amount,1,batch.suggestion.capacity};
    return {};
  }
  if (evolveMenu) {
    // Existing settings can temporarily be outside Cycle or incompatible
    // with an edited sample. Keep them editable down to zero on release.
    const bool shown=evolvePanel.rowFor(r)>=0;
    if (r==EvolvePanel::CutSensitivity && batch.startPlan.transient && !batch.evolveFrozen)
      return {&batch.sensitivity,0,100};
    if (r==1 && (batch.evolveStarts || batch.evolveStartMs || shown)) {
      return {&batch.evolveStartMs,0,batch.startPlan.scope?100:SampleStart::maxMs};
    }
    if (r==2 && (batch.evolvePitches || batch.evolvePitch || shown)) return {&batch.evolvePitch,0,EvolveSettings::maxPitch};
    if (r==EvolvePanel::MutationAmount && batch.mutationCount()>1)
      return {&batch.mutationHits,1,batch.mutationCount()};
    if (r==EvolvePanel::MutationEvery) return {&batch.mutationSpeed,0,3};
    if (r==EvolvePanel::MutationReturn) return {&batch.mutationReturn,0,4};
    if (r==EvolvePanel::GhostLow) return {&batch.ghostLow,1,99};
    if (r==EvolvePanel::GhostHigh) return {&batch.ghostHigh,1,99};
    if (r==EvolvePanel::Rotation && batch.euclid) return {&batch.rotation,-1,batch.fillSpan-1};
    if (r==EvolvePanel::Activity && batch.filling())
      return {&batch.fillExtra,0,std::max(1,batch.fillPlan.count)};
    if (!shown && batch.onlySampleControls() && ((r==3 && !batch.evolveVelocity && !batch.evolveVelocityHits) ||
        (r==4 && !batch.evolveTiming && !batch.evolveVelocityHits) || (r==5 && !batch.evolveActivity && !batch.fillPlan.count))) return {};
    if (r==3) return {&batch.evolveVelocity,0,100};
    if (r==4) return {&batch.evolveTiming,0,!batch.timingMode ? EvolveSettings::legacyTimingMs:
        batch.timingBeats ? EvolveSettings::maxBeatIndex:EvolveSettings::maxTimingMs};
    if (r==5) return {&batch.evolveActivity,0,100};
    if (r==EvolvePanel::Memory) return {&batch.evolveMemory,0,EvolveSettings::maxMemory};
    if (r==EvolvePanel::Healing && !batch.evolveFrozen) return {&batch.evolveHealing,0,4};
    if (batch.evolveFrozen) return {}; // keep cycle number and direction intact
    if (r==7) return {&batch.evolveDuration,0,8};
    if (r==8) return {&batch.evolveRecovery,0,9};
    return {};
  }
  if (driftMenu) {
    if (followMenu) {
      if (r==5 && batch.followSource) return {&batch.followAmount,-100,100};
      return {};
    }
    if (driftLayout==DriftSettings::FullCycle) {
      if (r!=6) return {};
      const int bars=batch.driftValues().minimumBars(driftReference(batch.cycleEnd));
      int low=0;
      while ((1<<low)<bars) ++low;
      return {&batch.cyclePower,low,12};
    }
    if (r==(batch.directed() ? 5:4))
      return {&batch.driftAmount,0,batch.driftBeats ? 8:500};
    if (driftLayout==DriftSettings::Rate && r==8 && batch.driftLimit!=DriftSettings::Continue) {
      if (batch.rateEnd==DriftSettings::Milliseconds) return {&batch.endMs,1,500};
      if (batch.rateEnd==DriftSettings::Beats) return {&batch.endBeat,1,8};
    }
    if (r==6) {
      const int low=batch.driftValues().minimumSpeed(chipnomadState->project.tickRate);
      return {&batch.driftSpeed,low,6};
    }
    if (r==8 && !batch.driftDirection) return {&batch.driftReturn,0,100};
    return {};
  }
  if (batch.op==BatchOp::timing && r==2) return {&batch.delta,-5,5};
  if (batch.op==BatchOp::swing && r==4) return {&batch.amount,49,75,5};
  if (humanMenu) {
    if (r==2) return {&batch.jitter,0,5};
    if (r==3) return {&batch.velocity,0,100,10};
    if (r==4) return {&batch.feel,0,100,10};
    if (r==5) return {&batch.eager,-100,100,10};
    if (r==6 && lengthAvailable) return {&batch.duration,0,100,10};
  }
  return {};
}
static bool canSaveEvolvedPhrase() {
  return batch.evolveFrozen && !batch.evolveBypass && batch.hasEvolveTarget();
}
struct EvolveParameter {
  int id;
  const char* label;
  int initial;
};
static constexpr EvolveParameter evolveParameters[]={
  {EvolvePanel::Velocity,"+ Velocity",Batch::defaultVelocity}, {EvolvePanel::Timing,"+ Timing",10},
  {EvolvePanel::Pitch,"+ Pitch",500}, {EvolvePanel::Start,"+ Sample Start",10},
  {EvolvePanel::Activity,"+ Activity",50}, {EvolvePanel::Memory,"+ Memory",60}
};
static bool canAddEvolve(int id) {
  auto control=rhythmControl(id);
  if (!control.field || control.value()) return false;
  if (id==EvolvePanel::Velocity) return batch.velocityHits()>0;
  if (id==EvolvePanel::Timing) return batch.timingHits()>0;
  if (id==EvolvePanel::Activity) return batch.evolveReachable>=2 || batch.fillPlan.count;
  if (id==EvolvePanel::Memory) return batch.evolveStarts>0 && !batch.evolveFrozen;
  if (id==EvolvePanel::Start) return batch.evolveStarts>0;
  if (id==EvolvePanel::Pitch) return batch.evolvePitches>0;
  return batch.evolveReachable>0;
}
#include "touch_pitch_key.inc"
#include "touch_cut.inc"
#include "touch_activity.inc"
static void layoutEvolve() {
  using E=EvolvePanel;
  auto& panel=evolvePanel;
  if (panel.stepsOpen) { layoutFillList(panel); return; }
  panel.stepsLink=false;
  panel.size=0;
  if (panel.printing) {
    panel.append(E::PrintBack);
    panel.append(E::PrintHeader);
    panel.append(E::PrintSource);
    panel.append(E::PrintStatus);
    if (!panel.printBars) panel.append(E::PrintBars);
    else if (panel.printStatus==PhrasePrint::Ready) {
      panel.append(E::PrintLength);
      panel.append(E::PrintUse);
    }
    panel.append(E::PrintStop);
    return;
  }
  if (panel.cutOpen) { layoutCut(panel); return; }
  const bool showActivity=panel.detail==E::Activity && batch.evolveActivity;
  if (showActivity && panel.protectOpen) { layoutProtect(panel); return; }
  panel.protectOpen=false;
  if (batch.scaling()) {
    auto& p=chipnomadState->project;
    batch.refreshScale(p,batchPhrase,batchTrack,fillTranspose(p));
  }
  if (!showActivity || !batch.scaling()) panel.scaleOpen=false;
  if (!showActivity || !batch.filling() || panel.scaleOpen) panel.rhythmOpen=false;
  if (!showActivity || !batch.filling() || !batch.canMutate() || !batch.mutationHits)
    panel.mutationOpen=false;
  panel.classic=batch.evolveReachable || (panel.detail==E::Timing ? !batch.timingMode:!batch.evolveMode);
  panel.accent=EvolveSettings::accentMode(batch.evolveMode);
  if (panel.accent && panel.detail==E::Velocity) {
    const auto e=batch.evolveValues(true);
    EvolveAccent a;
    for (int i=0;i<PHRASE_STEPS;++i)
      if (batch.evolveVelocityRows.has(i)) a.include(e.velocityMode,i);
    if (e.filling()) {
      if (batch.scaling()) a.addFill(e,batch.scalePlan.count,[&](int i){ return batch.scalePlan.slots[i].rank; });
      else a.addFill(e,batch.repeatPlan.count,[&](int i){ return batch.repeatPlan.rank[i]; });
    }
    panel.contrast=a.contrast();
  }
  const bool showStart=panel.detail==E::Start && batch.evolveStartMs;
  const bool showTiming=panel.detail==E::Timing && batch.evolveTiming;
  const bool showPitch=panel.detail==E::Pitch && batch.evolvePitch;
  if (!showPitch && !panel.scaleOpen) panel.keyOpen=false;
  if (panel.keyOpen) { layoutPitchKey(panel); return; }
  panel.append(E::Title);
  // Follow is always available on Activity. Keep its shortcut on Velocity
  // whenever the extra row fits above the transport.
  const int active=!!batch.evolveVelocity+!!batch.evolveActivity+!!batch.evolveTiming+
                   !!batch.evolveStartMs+!!batch.evolvePitch+!!batch.evolveMemory;
  const bool shortcut=batch.evolveFrozen || active<5;
  auto appendControl=[&](int id) {
    panel.append(id);
    if (id!=panel.detail) return;
    const bool chooseSource=id==E::Activity && batch.filling();
    panel.append(chooseSource ? E::FillSource:E::Help);
    if (id==E::Start) panel.append(E::CutScope);
    if (id==E::Velocity) {
      panel.append(E::Motion);
      panel.append(E::Accent);
    }
    if (id==E::Timing) {
      panel.append(E::TimePattern);
      panel.append(E::TimePattern2);
      panel.append(E::TimeSide);
      panel.append(E::TimeUnit);
      if (batch.timingBeats) panel.append(E::Division);
    }
    if (id==E::Pitch) {
      panel.append(E::PitchPattern);
      panel.append(E::PitchPattern2);
      panel.append(E::Direction);
      panel.append(E::PitchKey);
    }
    if (id==E::Memory && !batch.evolveFrozen) panel.append(E::Healing);
    if (id==E::Activity) {
      if (panel.rhythmOpen) {
        panel.append(E::RhythmBack);
        panel.append(E::RhythmMode);
        if (batch.euclid) panel.append(E::Rotation);
        panel.append(E::RhythmResult);
        return;
      }
      if (panel.mutationOpen) {
        panel.append(E::MutationBack);
        if (batch.mutationCount()) {
          panel.append(E::MutationAmount);
          panel.append(E::MutationEvery);
          if (batch.mutationCount(2)) panel.append(E::MutationReturn);
        }
        panel.append(E::MutationHint);
        return;
      }
      if (panel.scaleOpen) {
        panel.append(E::ScaleBack);
        panel.append(E::PitchKey);
        panel.append(E::ScaleRange);
        panel.append(E::ScaleMotion);
        if (batch.canMutate() && (batch.mutationHits || batch.mutationCount())) panel.append(E::Mutation);
        return;
      }
      panel.append(E::ActivityDirection);
      if (batch.filling()) {
        if (batch.canMutate() && (batch.mutationHits || batch.mutationCount()))
          panel.append(E::Mutation);
        panel.append(E::Ghost);
        if (batch.ghostNotes) {
          panel.append(E::GhostLow);
          panel.append(E::GhostHigh);
        }
        return;
      }
      panel.append(E::Order);
      panel.append(E::ActivityModes);
      panel.append(E::Protect);
    } else if (id==E::Velocity && shortcut && batch.canFollowVelocity()) panel.append(E::Order);
  };
  bool add=false;
  for (auto param:evolveParameters) {
    auto control=rhythmControl(param.id);
    if (control.field && control.value()) {
      // Expanded controls borrow the other parameter rows. Tap the name
      // again to restore the complete list without closing the editor.
      if (panel.detail==E::Velocity && batch.evolveVelocity && active>=4 && param.id!=E::Velocity) continue;
      if ((!showActivity || param.id==E::Activity) && (!showStart || param.id==E::Start) && (!showTiming || param.id==E::Timing) && (!showPitch || param.id==E::Pitch))
        appendControl(param.id);
    }
    else if (canAddEvolve(param.id)) add=true;
  }
  if (panel.removable() && panel.rowFor(panel.detail)<0) panel.detail=0;
  if (add) panel.append(E::Add);
  else panel.picking=false;
  if (panel.picking)
    for (auto param:evolveParameters) if (canAddEvolve(param.id)) panel.append(E::Pick+param.id);
  if (!batch.evolveOn()) {
    // Clearing the last parameter must also allow adding Memory again.
    batch.evolveFrozen=false;
    batch.evolveFrozenTick=0;
    batch.evolveBypass=false;
    // Removing the final saved parameter still needs an explicit Apply off.
    panel.append(E::Info);
    if (chipnomadState->project.phrases[batchPhrase].evolve.enabled()) panel.append(E::Apply);
    panel.append(E::Transport);
    return;
  }
  if (!batch.onlyMemory() && !(batch.evolveFrozen && (showActivity || panel.size>=9))) {
    appendControl(E::Duration);
    appendControl(E::Recovery);
  }
  panel.stepsLink=showActivity && batch.filling();
  panel.append(E::Progress);
  // The picker and help never coexist. Reserve room for Save and the footer
  // even with all six controls plus both lines of Pitch options.
  const bool print=!batch.evolveFrozen && !batch.evolveBypass && !panel.picking &&
                   batch.hasEvolveTarget() && panel.size+4<=E::capacity;
  if (panel.size+int(canSaveEvolvedPhrase() || print)+3<E::capacity) panel.append(E::Info);
  if (canSaveEvolvedPhrase()) panel.append(E::Save);
  if (print) panel.append(E::Print);
  panel.append(E::Switches);
  panel.append(E::Apply);
  panel.append(E::Transport);
}
static const char* evolveHint(int row) {
  switch (row) {
  case 1: return batch.startPlan.scope ? "Edit range below":batch.evolveStarts ? "Skip attack":"Use Speed 100%";
  case 2: return pitchHint();
  case 3:
    if (evolvePanel.accent && !evolvePanel.contrast) return "No contrast";
    switch (batch.evolveMode) {
    case EvolveSettings::AccentBeat: return "01 05 09 13";
    case EvolveSettings::AccentOffbeat: return "03 07 11 15";
    case EvolveSettings::AccentGroups: return "01 07 13";
    case EvolveSettings::Rotate: return "Shift accents";
    case EvolveSettings::Wander: return "Levels wander";
    case EvolveSettings::Random: return "Random each cycle";
    default: return "Original curve";
    }
  case 4: {
    constexpr const char* hints[]={"Original curve","Rotate offsets","New each cycle",
      "Each hit drifts","Wave across hits","Move together"};
    return hints[batch.timingMode];
  }
  case 5: return activityHint();
  case EvolvePanel::Memory: return batch.evolveFrozen ? "Held per row":"Rests restore hits";
  case EvolvePanel::Healing: return "Skipped turns to full";
  case 7: return batch.evolveFrozen ? "Unfreeze to set rise time":"Bars to full effect";
  case 8: return batch.evolveFrozen ? "Unfreeze to set return":"Bars back to original";
  default: return nullptr;
  }
}
static int evolvePlaying(const PlaybackStatus& status) {
  if (batch.filling()) {
    if (!batch.evolveFrozen && !evolveLive(status,batchTrack,batchPhrase)) return -1;
    const auto e=batch.evolveValues(true);
    const auto ticks=status.evolve[batchTrack].ticks;
    return batch.fillPlan.sources+(batch.scaling() ? batch.scalePlan.active(e,ticks):batch.fillPlan.active(e,ticks));
  }
  if (!batch.evolveOn() || !batch.evolveReachable ||
      (!batch.evolveFrozen && !evolveLive(status,batchTrack,batchPhrase))) return -1;
  const auto e=batch.evolveValues(true);
  return activityPlaying(status,e,false);
}
static const char* evolveStatus(char* buf,size_t size) {
  const int n=batch.evolveReachable;
  if (batch.evolveStartMs && !batch.evolveActivity) {
    const auto& status=chipnomadState->uiPlaybackStatus;
    if (batch.evolveBypass) return "Start bypassed";
    if (batch.startPlan.scope) return cutText(EvolvePanel::CutStatus,0);
    if (!evolveLive(status,batchTrack,batchPhrase)) return "";
    const int value=int(status.evolve[batchTrack].lastStartPlusOne)-1;
    if (value<0) return "Waiting for a hit";
    snprintf(buf,size,"Last start  %d.%d ms",value/10,value%10);
    return buf;
  }
  if (batch.filling()) {
    if (!batch.fillPlan.count) return "No gaps after hits";
    const int now=evolvePlaying(chipnomadState->uiPlaybackStatus);
    const int src=batch.fillPlan.sources, target=src+batch.fillGoal();
    if (batch.evolveBypass) return number(src==1 ? "Bypass  %d hit":"Bypass  %d hits",src);
    if (batch.scaling() && !batch.scalePlan.count) return scaleHint();
    if (batch.fillExisting && !batch.firstExisting) return "Repeat only";
    if (batch.fillExisting && batch.fillGoal()<batch.firstExisting)
      return number("Try +%d to vary",batch.firstExisting);
    if (now<0) snprintf(buf,size,"%s  %d > %d hits",batch.scaling() ? "Scale":batch.fillExisting ? "Existing":"Repeat",src,target);
    else snprintf(buf,size,"Now %d  Target %d",now,target);
    return buf;
  }
  if (batch.evolveActivity && n<2) return "Select 2 or more hits";
  const int now=evolvePlaying(chipnomadState->uiPlaybackStatus);
  const int peak=activityPlaying(chipnomadState->uiPlaybackStatus,batch.evolveValues(true),true);
  if (now<0 && !batch.evolveActivity) return "";
  if (batch.evolveActivity && !batch.evolveBypass && batch.protectedCount()==n) return "All hits protected";
  if (now<0) snprintf(buf,size,batch.buildActivity ? "At start  %d of %d play":"At peak  %d of %d play",peak,n);
  else if (batch.evolveBypass) snprintf(buf,size,"Bypass  %d/%d play",now,n);
  else if (!batch.evolveActivity) snprintf(buf,size,"Now  %d/%d play",now,n);
  else snprintf(buf,size,batch.buildActivity ? "Now %d/%d  Start %d/%d":"Now %d/%d  Peak %d/%d",now,n,peak,n);
  return buf;
}
// Match the engine's distinct eligibility groups. The denominator counts
// selected notes, excluding empty rows, even when Cycle skips some notes.
static int evolveHits(int id) {
  using E=EvolvePanel;
  if (id==E::Start || id==E::Memory) return batch.evolveStarts;
  if (id==E::Pitch) return batch.evolvePitches;
  if (id==E::Velocity) return batch.velocityHits();
  if (id==E::Timing) return batch.timingHits();
  if (id==E::Activity) return batch.filling() || (batch.evolveReachable<2 && batch.fillPlan.count) ?
    batch.fillPlan.sources:batch.evolveReachable;
  return batch.evolveTotal;
}
#include "touch_suggest.inc"
static const char* batchText(int r,int c) {
  if (suggestMenu) return suggestionText(r,c);
  static char buf[64];
  if (eqMenu) return eqText(r,c);
  if (evolveMenu) {
    if (batch.onlySampleControls() && r>=3 && r<=5 && !rhythmControl(r).field)
      return r==4 ? "Slice / Pitch FX only":"";
    switch (r) {
    case 0:
      snprintf(buf,sizeof(buf),"< Evolve  T%d  Ph %d%s",batchTrack+1,batchPhrase,batch.evolveShared ? " Shared":"");
      return buf;
    case 1:
      if (!batch.evolveStarts && !batch.evolveStartMs) return "Sample Start  N/A";
      if (batch.startPlan.scope) return number(evolvePanel.cutOpen ? "Amount  %d %%":
        batch.startPlan.grid ? "Beat  %d %%":batch.startPlan.transient ? "Transient  %d %%":
        batch.startPlan.scope==StartPattern::Whole ? "Free Chop  %d %%":
        batch.startPlan.scope==StartPattern::Chops ? "All Chops  %d %%":"Sample Start  %d %%",batch.evolveStartMs);
      return batch.evolveStartMs ? number("Sample Start  %d ms",batch.evolveStartMs):"Sample Start  Off";
    case 2:
      if (!batch.evolvePitch && !batch.evolvePitches) return "Pitch  N/A";
      if (!batch.evolvePitch) return batch.evolveSemitones ? "Pitch  Off (Semi)":"Pitch  Off";
      snprintf(buf,sizeof(buf),"Pitch  %s%d %s",
               batch.evolveDirection==EvolveSettings::Both ? "+/-":batch.evolveDirection==EvolveSettings::Up ? "+":"-",
               batch.evolveSemitones ? batch.evolvePitch/100:batch.evolvePitch,
               batch.evolveSemitones ? "st":"ct");
      return buf;
    case EvolvePanel::Memory: return batch.evolveMemory ? number("Memory  %d %%",batch.evolveMemory):"Memory  Off";
    case EvolvePanel::Healing: return batch.evolveHealing ? number("Healing  %d turns",1<<batch.evolveHealing):"Healing  1 turn";
    case 3: return batch.evolveVelocity ? number(EvolveSettings::accentMode(batch.evolveMode) ?
      "Accent  %d %%":"Velocity  %d %%",batch.evolveVelocity):"Velocity  Off";
    case 4: {
      if (!batch.evolveTiming) return "Timing  Off";
      const char* sign=batch.timingSide==EvolveSettings::Ahead ? "-":
                       batch.timingSide==EvolveSettings::Behind ? "+":"+/- ";
      if (batch.timingBeats) {
        constexpr const char* beat[]={"","1/32","1/16","1/8","1/4","1/2","1"};
        snprintf(buf,sizeof(buf),"Timing  %s%s Beat",sign,beat[batch.evolveTiming]);
      } else snprintf(buf,sizeof(buf),"Timing  %s%d ms",sign,batch.evolveTiming);
      return buf;
    }
    case 5:
      if (batch.filling()) return number(batch.fillGoal()==1 ? "Fill  +%d hit":"Fill  +%d hits",batch.fillGoal());
      return batch.evolveActivity ? number("Activity  %d %%",batch.evolveActivity):"Activity  Off";
    case EvolvePanel::Direction: {
      static constexpr const char* directions[]={"Both","Up","Down"};
      return c<3 ? directions[c]:batch.evolveSemitones ? "Semi":"Cents";
    }
    case 7: return batch.evolveDuration ? number("Duration  %d Bars",1<<batch.evolveDuration):"Duration  1 Bar";
    case 8: return !batch.evolveRecovery ? "Recovery  Off - hold":batch.evolveRecovery==1 ? "Recovery  1 Bar":
      number("Recovery  %d Bars",1<<(batch.evolveRecovery-1));
    case 9: {
      if (!batch.evolveOn()) return "Evolve off";
      if (editingScale() && !evolvePanel.mutationOpen) return scaleStatus();
      if (!batch.hasEvolveTarget()) return "No reachable hits";
      if (evolvePanel.mutationOpen) return mutationProgress();
      if (evolvePanel.detail==EvolvePanel::Timing) {
        if (!batch.timingMode) return "Classic  max 30 ms";
        if (batch.timingBeats) {
          const auto e=batch.evolveValues(true);
          return number("Up to %d ms",int(std::lround(e.timingLimitMs(chipnomadState->project.tickRate))));
        }
        return batch.timingSide==1 ? "Earlier only":batch.timingSide==2 ? "Later only":"Earlier and later";
      }
      if (batch.onlyMemory() || evolvePanel.detail==EvolvePanel::Memory) {
        if (batch.evolveBypass) return "Memory bypassed";
        if (batch.evolveFrozen) return "Frozen per row";
        const auto& status=chipnomadState->uiPlaybackStatus;
        if (!evolveLive(status,batchTrack,batchPhrase)) return "Waiting for phrase";
        const auto& last=status.evolve[batchTrack];
        if (!last.memoryRow) return "Waiting for hit";
        snprintf(buf,sizeof(buf),"Row %02d   %d %% left",last.memoryRow,last.memoryLevel);
        return buf;
      }
      if (batch.evolveFrozen) {
        bool returning;
        const auto e=batch.evolveValues(true);
        const float progress=evolveProgress(e,e.frozenTick,returning);
        return number(returning ? "Frozen  %d %%  Return":"Frozen  %d %%",int(progress*100.f+.5f));
      }
      const auto& status=chipnomadState->uiPlaybackStatus;
      if (!evolveLive(status,batchTrack,batchPhrase)) return "Waiting for phrase";
      const auto& now=status.evolve[batchTrack];
      return number(now.returning ? "Returning  %d %%":"Progress  %d %%",now.percent);
    }
    case EvolvePanel::PitchPattern:
    case EvolvePanel::TimePattern: {
      constexpr const char* modes[]={"Rotate","Random","Wander"};
      return modes[c];
    }
    case EvolvePanel::PitchPattern2:
    case EvolvePanel::TimePattern2: {
      constexpr const char* modes[]={"Wave","Together","Classic"};
      return modes[c];
    }
    case EvolvePanel::TimeSide: return c==1 ? "Ahead":c==2 ? "Behind":"Both";
    case EvolvePanel::TimeUnit: return c ? "Beats":"ms";
    case EvolvePanel::Division: {
      constexpr const char* labels[]={"1/32","1/16","1/8","1/4","1/2","1"};
      return labels[c];
    }
    case EvolvePanel::Motion: {
      constexpr const char* modes[]={"Rotate","Wander","Random","Classic"};
      return modes[c];
    }
    case EvolvePanel::Accent: {
      constexpr const char* labels[]={"Beat","Offbeat","3+3+2"};
      return evolvePanel.accent ? labels[c]:"Accent >";
    }
    case EvolvePanel::Order: return c ? "Follow Velocity":"Weakest";
    case EvolvePanel::Save: return canSaveEvolvedPhrase() ? "Save as Phrase (copy)":"";
    case EvolvePanel::Info: {
      if (batch.evolveReplacing) return "Replaces prior selection";
      if (batch.filling() && evolvePanel.detail==EvolvePanel::Activity) return evolveStatus(buf,sizeof(buf));
      if (!batch.evolveOn()) {
        if (batch.evolveOutsideCycle) {
          snprintf(buf,sizeof(buf),"%d/%d hits inside Cycle",batch.evolveTotal-batch.evolveOutsideCycle,batch.evolveTotal);
          return buf;
        }
        return number(batch.evolveTotal==1 ? "%d hit selected":"%d hits selected",batch.evolveTotal);
      }
      const int skipped=batch.evolveTotal-evolveHits(evolvePanel.detail);
      if (skipped>0) {
        if (skipped==batch.evolveOutsideCycle) return "Cycle limits selection";
        if (batch.evolveOutsideCycle) return "Check Cycle and samples";
        if ((evolvePanel.detail==EvolvePanel::Velocity || evolvePanel.detail==EvolvePanel::Timing ||
             evolvePanel.detail==EvolvePanel::Activity) && batch.evolveStarts==batch.evolveTotal)
          return "Slice FX hits excluded";
        return evolvePanel.detail==EvolvePanel::Pitch || evolvePanel.detail==EvolvePanel::Memory ||
               evolvePanel.detail==EvolvePanel::Start ? "Check Speed, FX or loop":"Check FX, loop or note";
      }
      if (batch.evolveBypass && !batch.evolveActivity) return "Bypass is temporary";
      if (batch.onlyMemory() || evolvePanel.detail==EvolvePanel::Memory) {
        if (batch.evolveFrozen) return batch.evolveShared ? "Shared frozen levels":"Levels held per row";
        if (evolvePanel.detail==EvolvePanel::Memory) return "Missed turns to full";
        return number("Softest  %d %%",100-batch.evolveMemory);
      }
      if (evolvePanel.detail==EvolvePanel::Velocity && evolvePanel.accent) {
        if (!evolvePanel.contrast) return "Try another pattern";
        snprintf(buf,sizeof(buf),"Other hits  -%.1f dB",.12*batch.evolveVelocity);
        return buf;
      }
      if (evolvePanel.detail==EvolvePanel::Velocity)
        return number("Softest  %d %%",int(velocityFloor(batch.evolveVelocity,batch.evolveMode)*100.f+.5f));
      if (evolvePanel.detail==EvolvePanel::Pitch) {
        snprintf(buf,sizeof(buf),"Pitch  %d of %d hits",batch.evolvePitches,batch.evolveTotal);
        return buf;
      }
      if (batch.evolveActivity || batch.evolveStartMs) {
        const auto* status=evolveStatus(buf,sizeof(buf));
        if (*status) return status;
        snprintf(buf,sizeof(buf),"Start  %d of %d",batch.evolveStarts,batch.evolveTotal);
        return buf;
      }
      if (batch.evolveVelocity && batch.velocityHits()<batch.evolveTotal && !batch.evolvePitch) {
        snprintf(buf,sizeof(buf),"Velocity  %d of %d",batch.velocityHits(),batch.evolveTotal);
        return buf;
      }
      if (batch.evolveTiming && batch.timingHits()<batch.evolveTotal && !batch.evolvePitch) {
        snprintf(buf,sizeof(buf),"Timing  %d of %d",batch.timingHits(),batch.evolveTotal);
        return buf;
      }
      if (canSaveEvolvedPhrase()) return "Original stays intact";
      return batch.hasEvolveTarget() && evolveLive(chipnomadState->uiPlaybackStatus,batchTrack,batchPhrase) ?
        "Freeze to save a copy":"Tap a name for help";
    }
    case 12:
      if (c && batch.startPlan.scope>=StartPattern::Chops && !batch.evolveFrozen) return cutFreezeLabel();
      if (c) return batch.evolveFrozen ? "Unfreeze":"Freeze";
      return batch.evolveBypass ? "Bypassed":"Bypass";
    case 13:
      if (!batch.evolveOn()) return "Apply off";
      if (batch.updateKey() && batch.projectKey!=chipnomadState->project.grooveSettings.pitchKey)
        return "Apply project key + phrase";
      if (batch.evolveReplacing) return "Apply new selection";
      if (batch.evolveShared) return "Apply to shared phrase";
      return number("Apply to Phrase %d",batchPhrase);
    case 14: return !c ? "Play":c==1 ? "Stop":"Cancel";
    default: return "";
    }
  }
  if (driftMenu) {
    if (r==1) {
      if (!c) return followMenu ? number("Own T%d",batchTrack+1):number("Track %d",batchTrack+1);
      return batch.followSource ? number("Follow T%d",batch.followSource):"Follow";
    }
    if (followMenu && r>=2 && r<=9) {
      const auto& p=chipnomadState->project;
      if (r==2 || r==3) {
        const int source=(r-2)*4+c+1;
        if (source>p.tracksCount) return "";
        if (source==batchTrack+1) return "Self";
        if (!p.grooveSettings.canFollow(batchTrack,source,p.tracksCount)) return "-";
        return number("T%d",source);
      }
      if (!batch.followSource) return r==4 ? "Choose a track":"";
      const auto& leader=p.grooveSettings.drift[batch.followSource-1];
      if (r==4) return "Follow amount";
      if (r==5) return number("%+d %%",batch.followAmount);
      if (r==6) return number("%d",50*(c-2));
      if (r==7) return !batch.followAmount ? "Straight timing":
        batch.followAmount<0 ? "Opposite direction":"Same direction";
      if (r==8) {
        if (!leader.amount) return number("T%d Drift off",batch.followSource);
        const auto& source=chipnomadGetPlaybackStatus(chipnomadState)->tracks[batch.followSource-1];
        if (source.drift.blocked) return number("T%d bypassed",batch.followSource);
        if (source.mode==PlaybackMode::stopped) return number("T%d stopped",batch.followSource);
        return number("Source  %+d ms",source.drift.currentMs);
      }
      return "";
    }
    if (!followMenu && batch.directed() && r>=3 && r<=9) {
      using D=DriftSettings;
      const auto d=batch.driftValues();
      const bool cycle=d.mode==D::FullCycle;
      const bool rate=d.mode==D::Rate;
      static const char* modes[]={"Classic","Rate","Full Cycle"};
      static const char* refs[]={"ms","Beats","1 Bar","Phrase","Chain"};
      static const char* units[]={"Off","1/32 Beat","1/16 Beat","1/8 Beat","1/4 Beat",
                                  "1/2 Beat","1 Beat","2 Beats","1 Bar"};
      if (r==3) return modes[c];
      if (r==4) return refs[cycle ? c+D::Bar:c];
      if (r==5 && cycle) {
        snprintf(buf,sizeof(buf),"Full %s  %d steps",d.end==D::Bar ? "bar":refs[d.end],
                 driftReference(d.end)/6);
        return buf;
      }
      if (r==5 || (r==8 && rate)) {
        if (r==8 && d.limit==D::Continue) return "No limit";
        if (r==5 && !d.amount) return "Off";
        const char* label=r==8 ? "Limit":rate ? "Rate":"Amount";
        const int value=r==8 ? d.target:d.amount;
        if (r==8 && d.end>=D::Bar)
          snprintf(buf,sizeof(buf),"Limit  %d steps",driftReference(d.end)/6);
        else if (r==8 ? d.end==D::Beats:bool(d.beats))
          snprintf(buf,sizeof(buf),"%s  %s",label,units[value]);
        else snprintf(buf,sizeof(buf),"%s  %d ms",label,value);
        return buf;
      }
      if (r==6) {
        if (cycle) {
          const int bars=1<<rhythmControl(6).value();
          return bars==1 ? "Cycle time  1 Bar":number("Cycle time  %d Bars",bars);
        }
        const int beats=d.period(chipnomadState->project.tickRate)/24;
        snprintf(buf,sizeof(buf),"%s  %d %s",rate ? "Every":"Travel time",beats<4 ? beats:beats/4,
                 beats==1 ? "Beat":beats==2 ? "Beats":beats==4 ? "Bar":"Bars");
        return buf;
      }
      if (r==7 && rate) return refs[c<2 ? c:c+1];
      if (r==7) return "At limit";
      if (r==8 && cycle && d.limit==D::Continue) return "Keep circling";
      if (r==9 && c==D::Continue && d.mode) return cycle ? "Repeat":"No end";
    }
    const bool active=followMenu ? batch.followSource!=0:batch.driftAmount!=0;
    switch (r) {
    case 0: return "< Cancel Drift";
    case 2: {
      static const char* names[]={"Free","Ahead","Behind","Pendulum"};
      return names[c];
    }
    case 3: return c ? "Beats":"ms";
    case 4: {
      if (!batch.driftAmount) return "Off";
      if (!batch.driftBeats) return number("Amount  %d ms",batch.driftAmount);
      static const char* amounts[]={"Off","1/32 Beat","1/16 Beat","1/8 Beat","1/4 Beat",
                                   "1/2 Beat","1 Beat","2 Beats","4 Beats (1 Bar)"};
      return amounts[batch.driftAmount];
    }
    case 5: return batch.driftDirection ? "Travel time":"Speed";
    case 6: {
      const auto d=batch.driftValues();
      const int beats=d.period(chipnomadState->project.tickRate)/24;
      if (beats==1) return "1 Beat";
      if (beats==2) return "2 Beats";
      return beats==4 ? "1 Bar":number("%d Bars",beats/4);
    }
    case 7: return !batch.driftDirection ? "Return to grid":
      batch.directed() ? "At limit":"Behind / Ahead";
    case 8: {
      if (!batch.driftDirection) return number("%d %%",batch.driftReturn);
      if (!batch.directed()) return "Across the grid";
      static const char* hints[]={"Stay at limit","Back once","Back and repeat","Keep moving"};
      return hints[batch.driftLimit];
    }
    case 9: {
      static const char* limits[]={"Hold","Return","Bounce","Continue"};
      return batch.directed() ? limits[c]:"";
    }
    case 10: return active ? (batch.driftBypass ? "Off - hear Drift":"Bypass"):"";
    case 11: {
      const auto& d=chipnomadGetPlaybackStatus(chipnomadState)->tracks[batchTrack].drift;
      if (!d.random) return "One-shots and chops";
      if (d.blocked) return "Phrase bypassed";
      if (!followMenu && d.travel.mode==DriftSettings::FullCycle && d.travel.distance) {
        double part=d.offset/d.travel.distance;
        if (d.travel.limit==DriftSettings::Continue) part-=std::floor(part);
        return number("Cycle  %d %%",int(std::clamp(part,0.,1.)*100.+1e-8));
      }
      return number("Now  %+d ms",d.currentMs);
    }
    case 12: return "Slice OK, no Tables";
    case 13: return followMenu && !active ? "":batch.driftBypass || !active ? "Apply off":"Apply";
    case 14: return !c ? "Play":c==1 ? "Stop":"Cancel";
    default: return "";
    }
  }
  const char* names[]={"Timing","Humanize","Swing","Autofill","EQ"};
  if (!r) return humanMenu ? "< Cancel Humanize":"< Selection";
  if (r==1) {
    int notes=0;
    auto& p=chipnomadState->project;
    for (int i=0;i < ::touch::readPhrase(p,batchPhrase).steps();++i)
      if ((batch.mask.has(i)) && ::touch::readPhrase(p,batchPhrase).rows[i].note<p.pitchTable.length) ++notes;
    if (humanMenu) snprintf(buf,sizeof(buf),"T%d   %d steps   %d notes",*pSongTrack+1,batch.count(),notes);
    else if (batch.op==BatchOp::swing && batch.scope) {
      if (batch.scope==2) return "Swing   All tracks";
      return number("Swing   Track %d",*pSongTrack+1);
    }
    else snprintf(buf,sizeof(buf),"%s   T%d   %d steps",names[int(batch.op)],*pSongTrack+1,batch.count());
    return buf;
  }
  if (r==13 && batchStops()) {
    if (!confirmGrooveStop) return "Empty groove - review";
    return batch.fx.command==fxGRV ? "Confirm track stop":"Confirm stop on all tracks";
  }
  if (r==13) return humanMenu ? "Done":"Apply";
  if (r==14) return !c?"Play":c==1?"Stop":"Cancel";
  if (r<2 || r>11) return "";
  const char* text=nullptr;
  if (batch.op==BatchOp::timing && r==2) text=number("Shift %+d ticks",batch.delta);
  if (batch.op==BatchOp::humanize) {
    if (r==2) text=number("Timing +/- %d ticks",batch.jitter);
    if (r==3) text=number("Velocity +/- %d%%",batch.velocity);
    if (r==4) text=number("Feel %d%%",batch.feel);
    if (r==5) text=number(batch.eager<0?"Eager %d%% early":"Eager %d%% late",std::abs(batch.eager));
    if (r==6 && !lengthAvailable) return c==1 ? "Length needs OFF":"";
    if (r==6) text=number("Length +/- %d%%",batch.duration);
    if (r==7) return "Shuffle";
    if (r>=8 && r<=11) {
      const char* labels[]={"Original","Latest","Previous","Older"};
      if (r-9>=choices.count) return "";
      snprintf(buf,sizeof(buf),"%s%s",choices.current==r-9 ? "> ":"",labels[r-8]);
      return buf;
    }
  }
  if (batch.op==BatchOp::swing) {
    if (r==2) text=batch.scope==0?"Selection":batch.scope==1?"Track":"Global";
    if (r==3) text=batch.division?"SP  1/8":"MPC  1/16";
    if (r==4) text=batch.amount ? number("Swing %d%%",batch.amount):batch.scope==2?"Off":"Inherit";
    if (r==5 && c==1 && batch.amount) {
      auto ticks=chipnomadState->project.grooves[0].speed[0];
      if (!ticks || ticks==EMPTY_VALUE_8) return "";
      snprintf(buf,sizeof(buf),"+%d ticks at %d/step",swingTicks(batch.groove(),batch.division?2:1,ticks),ticks);
      return buf;
    }
    if (r==6 && c==1) return batch.division ? "Steps 3-4, 7-8...":"Steps 2, 4, 6...";
  }
  if (batch.op==BatchOp::fill) {
    if (r==10) return c==1 ? "Suggest rhythm >":"";
    if (r==11) return c==1 ? "Pattern >":"";
    const char* values[]={"Full hit","Note","Instrument","Volume","Timing","FX 1","FX 2","FX 3"};
    if (r==2) text=values[batch.fill];
    if (r==3) text=number("Every %d steps",batch.interval);
    if (r==4) text=number("Hits %d",batch.pulses);
    if (r==5 && (batch.fill==0 || batch.fill==1)) text=noteName(&chipnomadState->project,batch.note);
    if (r==6 && (batch.fill==0 || batch.fill==2)) text=number("Instrument %d",batch.instrument);
    if (r==7 && (batch.fill==0 || batch.fill==3)) text=number("Volume %d",batch.volume);
    if (r==5 && batch.fill>=5) {
      if (batch.fx.command>=fxTotalCount) return c==1?"First step has no FX":"";
      snprintf(buf,sizeof(buf),"%s   %d",fxNames[batch.fx.command].name,touch::fxValues::display(batch.fx));
      text=buf;
    }
    if (r==6 && c==1 && batch.fill>=5) {
      if (batchStops()) return batch.fx.command==fxGRV ? "Stops track":"Stops all";
      if (touch::fxValues::groove(batch.fx.command)) return "Ready";
      if (touch::fxValues::makeup(chipnomadState->project,batchTrack,batch.fx.command))
        return batch.fx.value ? "Clip risk":"Makeup 0 dB";
    }
    if (r==8 && batch.fill==4) text=number("Timing %+d",batch.delta);
    if (r==9 && c==1) {
      int count=0;
      const auto& phrase=::touch::readPhrase(chipnomadState->project,batchPhrase);
      for (int i=0;i < phrase.steps();++i) count+=batch.fillTarget(i,phrase.rows[i]);
      return number("Write to %d steps",count);
    }
  }
  if (!text) return "";
  return c==1 ? text:!c?"-":"+";
}
#include "touch_print.inc"
static const char* evolveCell(int physical,int c) {
  using E=EvolvePanel;
  const int id=evolvePanel.action(physical);
  if (evolvePanel.applied && (id==E::Apply || (id==E::Transport && c==2)) && originalBatch()) {
    if (id==E::Transport) return "Done";
    return number(batch.evolveShared ? "Applied - shared Ph %d":"Applied to Phrase %d",batchPhrase);
  }
  if (id>=E::StepsBack && id<=E::StepsPlay) return fillStepsText(id,c);
  if (id==E::Progress && evolvePanel.stepsLink && c) return "Steps >";
  if (id>=E::Print && id<=E::PrintStop) return printLabel(id,c);
  if (id>=E::ActivityDirection && id<=E::ProtectLast) return activityText(id,c);
  if (id>=E::CutBack && id<=E::CutEnter) return cutText(id,c);
  if (id>=E::PitchKey && id<=E::KeyHint) return pitchKeyText(id,c);
  if (id==E::Add) return evolvePanel.picking ? "Close list":"+ Parameter";
  if (id==E::Help) return c ? "Remove":evolveHint(evolvePanel.detail);
  const int paramId=id>=E::Pick ? id-E::Pick:id;
  const char* label="";
  if (id>=E::Pick) {
    for (auto param:evolveParameters) if (param.id==paramId) label=param.label;
  } else label=batchText(id,c);
  const int count=evolveHits(paramId);
  if (count==batch.evolveTotal) return label;
  static char marked[88];
  snprintf(marked,sizeof(marked),"%s  %d/%d",label,count,batch.evolveTotal);
  return marked;
}

// Use the same text metrics as the SDL renderer. A tap on the name
// toggles details, a drag on the value starts at the current amount.
enum class EvolveHit { Rail, Name, Value };
static EvolveHit evolveHit(int row,int startX,int w,int h) {
  const int physical=evolvePanel.rowFor(row);
  if (physical<0 || !evolveHint(row)) return EvolveHit::Rail;
  const char* text=evolveCell(physical,0);
  const auto* space=std::strstr(text,"  ");
  if (!space) return EvolveHit::Rail;
  const int gap=std::max(1,w/320), n=int(std::strlen(text));
  const Surface grid{w,h,Page::batch};
  const int advance=panelAdvance(w,w-2*gap,grid.y(physical+1)-grid.y(physical)-2*gap,n);
  const int left=(w-n*advance)/2;
  if (startX<left-advance || startX>=left+(n+1)*advance) return EvolveHit::Rail;
  return startX<left+(space-text+1)*advance ? EvolveHit::Name:EvolveHit::Value;
}
static bool evolveNameGesture(int row,int startX,int x,int w,int h,bool finish,bool dragging) {
  if (dragging || std::abs(x-startX)>=std::max(6,w/40) || evolveHit(row,startX,w,h)!=EvolveHit::Name)
    return false;
  if (finish) {
    if (row==EvolvePanel::Healing || evolvePanel.cutOpen) return true;
    evolvePanel.detail=evolvePanel.detail==row ? 0:row;
    evolvePanel.picking=false;
    layoutEvolve();
    touchInvalidate();
  }
  return true;
}
static bool adjustEvolve(int physical,int startX,int x,int w,int h,bool finish,bool& dragging) {
  const int id=evolvePanel.action(physical);
  if (evolveNameGesture(id,startX,x,w,h,finish,dragging)) return true;
  if (id==EvolvePanel::Start && batch.startPlan.scope && batch.evolveFrozen) return true;
  auto control=rhythmControl(id);
  if (!control.field) return false;
  // Use Android's gesture-safe margins for the entire range. A drag
  // starting on the number anchors the old value at the finger, but both
  // ends must still be reachable without leaving the visible rail.
  const auto rail=waveArea(w);
  const int end=rail.width-1;
  const int origin=std::clamp(startX-rail.left,0,end);
  static int anchor=0;
  if (!dragging) {
    anchor=origin;
    if (evolveHit(id,startX,w,h)==EvolveHit::Value && origin>0 && origin<end) {
      if (std::abs(x-startX)<std::max(6,w/40)) return true;
      anchor=(control.thumb()*end+127)/255;
    }
  }
  dragging=!finish;
  int pos=std::clamp(x-rail.left,0,end);
  if (anchor!=origin) {
    pos=pos<=origin ? scale(pos,origin+1,anchor):
        anchor+scale(pos-origin,end-origin+1,end-anchor);
  }
  control.set(control.at(pos,rail.width),finish);
  return true;
}
static void batchTap(int r,int c) {
  if (!validBatch() || (!r && !eqMenu && !suggestMenu) || (r==14 && c==2)) { cancelBatch(); return; }
  if (suggestMenu && (r<13 || (r==13 && patternPad!=PatternPad::none))) { suggestionTap(r,c);return; }
  if (suggestMenu && r==13) {
    if (suggestView==SuggestView::pick || originalBatch() || batch.suggestion.comparing()) return;
    if (refreshPatternClock() || batch.suggestion.blocked()) {
      const auto& s=batch.suggestion;
      suggestView=s.humanActive() && !s.grooveMissing() ? SuggestView::human:SuggestView::groove;
      return;
    }
    if (!sameSuggestionSource()) {
      cancelBatch();
      screenMessage(MESSAGE_TIME,"Track changed. Try again");
      return;
    }
  }
  if (batch.op==BatchOp::fill && (r==10 || r==11) && c==1) { openSuggestions(r==11);return; }
  if (r!=13) confirmGrooveStop=false;
  if (r==14) { stopBeatPreview(); transport(c); return; }
  if (eqMenu && !(r==13 && c==2)) { eqTap(r,c); return; }
  auto& p=chipnomadState->project;
  if (r==13) {
    if (evolveMenu && batch.scaling() && !batch.scalePlan.count && !originalBatch()) {
      screenMessage(MESSAGE_TIME,scaleHint()); return;
    }
    if (evolveMenu && !batch.evolveFrozen && !beatReady(true)) return;
    if (evolveMenu && batch.startPlan.transient && !batch.evolveFrozen && !cutReady()) {
      screenMessage(MESSAGE_TIME,"Analysing sample");
      return;
    }
    if (evolveMenu && batch.evolveOn() && !batch.evolveCount &&
        !batch.hasEvolveTarget() && !originalBatch()) {
      screenMessage(MESSAGE_TIME,"No playable selection"); return;
    }
    if (driftMenu && followMenu &&
        !p.grooveSettings.canFollow(batchTrack,batch.followSource,p.tracksCount)) {
      screenMessage(MESSAGE_TIME,"Choose source track"); return;
    }
    if (batch.op==BatchOp::fill && batch.fill>=5 && batch.fx.command>=fxTotalCount) {
      screenMessage(MESSAGE_TIME,"Set FX on first step"); return;
    }
    if (batchStops() && !confirmGrooveStop) { confirmGrooveStop=true; return; }
    if (eqMenu && !eqEdited) { cancelBatch(); tools=Dock::closed; return; }
    if (!originalBatch() && !writeBatch(batch,batchInstrument)) {
      screenMessage(MESSAGE_TIME,"Cannot apply selection"); return;
    }
    if (evolveMenu) {
      // Commit the current settings, not the navigation state. The project
      // now serves as the baseline for the next gesture, including Cancel.
      appliedEvolve=batchPhrase;
      batch.evolveReplacing=batch.evolveBypass=false;
      evolvePanel.applied=true;
      rhythmDirty=false;
      tools=Dock::closed;
      appPublishProjectEdit();
      layoutEvolve();
      touchInvalidate();
      return;
    }
    if (eqMenu) { eqCloseAfterRefresh=true; eqMenu=false; }
    batchOpen=rhythmDirty=suggestMenu=humanMenu=evolveMenu=driftMenu=followMenu=batch.single=false;
    tools=Dock::closed;
    appPublishProjectEdit();
    return;
  }
  if (evolveMenu) {
    if (r==6 && batch.evolvePitch) {
      if (c<3) batch.evolveDirection=c;
      else {
        batch.evolveSemitones=!batch.evolveSemitones;
        if (batch.evolveSemitones)
          batch.evolvePitch=100*std::max(1,(batch.evolvePitch+50)/100);
      }
      batch.evolveBypass=false;
      rhythmDirty=true;
      touchInvalidate();
    } else if (r==EvolvePanel::Order && batch.evolveActivity) {
      if (c && !batch.canFollowVelocity()) {
        screenMessage(MESSAGE_TIME,"Add Velocity to follow");
        return;
      }
      batch.activityMode=c ? EvolveSettings::FollowVelocity:EvolveSettings::Weakest;
      batch.evolveBypass=false;
      rhythmDirty=true;
      touchInvalidate();
    } else if (r==11 && canSaveEvolvedPhrase()) {
      if (batchSong!=*pSongRow || batchBar!=*pChainRow) { cancelBatch(); return; }
      const auto result=saveEvolvedPhrase(p,batchSong,batchTrack,batchBar,batchPhrase,batch.evolveValues(false),&batch.projectKey,batch.heard);
      if (result!=UniqueResult::changed) {
        screenMessage(MESSAGE_TIME,result==UniqueResult::noChain ? "No free chain":
          result==UniqueResult::noPhrase ? "No free phrase":
          result==UniqueResult::historyFailed ? "Cannot save undo":"Check phrase and selection");
        return;
      }
      batchOpen=rhythmDirty=evolveMenu=false;
      batch.mask=0;
      tools=Dock::closed;
      showSavedPhrase(batchPhrase);
    } else if (r==12) {
      if (!c) batch.evolveBypass=!batch.evolveBypass;
      else if (batch.evolveFrozen) {
        batch.evolveFrozen=false;
        batch.evolveFrozenTick=0;
        batch.evolveBypass=false;
      } else {
        if (!batch.evolveOn() || (!batch.filling() && !batch.evolveCount && !batch.evolveVelocity && !batch.evolveTiming && !batch.evolveStartMs && !batch.evolvePitch && !batch.evolveMemory) || batch.evolveBypass) {
          screenMessage(MESSAGE_TIME,"Enable Evolve first");
          return;
        }
        if (!batch.hasEvolveTarget()) {
          screenMessage(MESSAGE_TIME,"Select hits inside Cycle");
          return;
        }
        const auto* status=chipnomadGetPlaybackStatus(chipnomadState);
        const auto& now=status->evolve[batchTrack];
        if (!status->transportPlaying || now.phrasePlusOne!=batchPhrase+1) {
          screenMessage(MESSAGE_TIME,"Play this phrase first");
          return;
        }
        if (!beatReady(true)) return;
        if (batch.startPlan.transient && !cutReady()) {
          screenMessage(MESSAGE_TIME,"Analysing sample");
          return;
        }
        if (batch.startPlan.scope>=StartPattern::Chops && batch.evolveStartMs) {
          if (!cutCurrent(now) || !now.cutRevision) {
            screenMessage(MESSAGE_TIME,"Wait for a sample hit");
            return;
          }
          memcpy(batch.heard,now.cuts,sizeof(batch.heard));
        }
        if (batch.evolveMemory) memcpy(batch.evolveHeldLoad,now.memoryLoad,sizeof(batch.evolveHeldLoad));
        batch.evolveFrozenTick=now.ticks;
        batch.evolveFrozen=true;
      }
      rhythmDirty=true;
      touchInvalidate();
    } else if (batch.evolveFrozen && (r==7 || r==8)) {
      screenMessage(MESSAGE_TIME,"Unfreeze to change time");
    }
    return;
  }
  if (driftMenu) {
    if (r==1) {
      if (c && !followMenu) {
        for (auto link:p.grooveSettings.links) if (link.source==batchTrack+1) {
          screenMessage(MESSAGE_TIME,"Unlink followers first"); return;
        }
        batch.followSource=p.grooveSettings.links[batchTrack].source;
      }
      followMenu=c!=0;
      if (!followMenu) batch.followSource=0;
      batch.driftBypass=false;
      rhythmDirty=true;
      return;
    }
    if (followMenu) {
      if (r==2 || r==3) {
        const int source=(r-2)*4+c+1;
        if (!p.grooveSettings.canFollow(batchTrack,source,p.tracksCount)) return;
        batch.followSource=source;
        batch.driftBypass=false;
        rhythmDirty=true;
      } else if (batch.followSource && r==6) {
        rhythmControl(5).set(50*(c-2));
      } else if (batch.followSource && r==10) {
        batch.driftBypass=!batch.driftBypass;
        rhythmDirty=true;
      }
      return;
    }
    if (r==2 || r==3 || (batch.directed() && (r==4 || r==9 ||
        (r==7 && batch.driftMode==DriftSettings::Rate)))) {
      using D=DriftSettings;
      if (r==2) batch.driftDirection=c;
      else if (r==3 && batch.directed()) {
        if (batch.driftMode!=c && c!=D::Classic) {
          if (!batch.driftAmount) {
            batch.driftAmount=batch.driftBeats ? 1:10;
            batch.driftSpeed=4;
          }
          batch.driftLimit=c==D::FullCycle ? D::Continue:D::Bounce;
        }
        batch.driftMode=c;
      } else if (r==4 && batch.driftMode==D::FullCycle) batch.cycleEnd=c+D::Bar;
      else if (r==3 || r==4) batch.driftUnit(c,p.tickRate);
      else if (r==7) {
        batch.rateEnd=c<2 ? c:c+1;
        if (batch.driftLimit==D::Continue) batch.driftLimit=D::Bounce;
      } else if (r==9) batch.driftLimit=c;
      driftLayout=batch.directed() ? batch.driftMode:-1;
      batch.driftBypass=false;
      rhythmDirty=true;
    } else if (r==10 && batch.driftAmount) {
      batch.driftBypass=!batch.driftBypass;
      rhythmDirty=true;
    }
    return;
  }
  int d=c==0?-1:1;
  auto change=[&](int& field,int lo,int hi,int big=1) {
    field=std::clamp(field+d*(c==1 ? big:1),lo,hi);
  };
  auto control=rhythmControl(r);
  if (control.field) {
    control.set(control.value()+d*(c==1 ? control.step:1));
    return;
  }
  if (humanMenu && r>=7 && r<=11) {
    if (r==7) choices.shuffle(batch);
    else choices.choose(batch,r-9);
    rhythmDirty=true;
  }
  if (batch.op==BatchOp::swing) {
    if (r==2) {
      batch.scope=(batch.scope+d+3)%3;
      loadSwing();
      rhythmDirty=true;
    }
    if (r==3) {
      batch.division^=1;
      if (!batch.amount) batch.amount=58;
      rhythmDirty=swingEdited=true;
    }
  }
  if (batch.op==BatchOp::fill) {
    if (r==2) {
      batch.fill=(batch.fill+d+8)%8;
      if (batch.fill>=5) batch.fx=::touch::readPhrase(p,batchPhrase).rows[batch.first()].fx[batch.fill-5];
    }
    if (r==3) { change(batch.interval,1,16); batch.pulses=std::min(batch.pulses,batch.interval); }
    if (r==4) change(batch.pulses,1,batch.interval);
    if (r==5 && batch.fill>=5 && batch.fx.command<fxTotalCount) {
      int low=0,high=255,value=touch::fxValues::display(batch.fx);
      touchFXLimits(touchFXInstrument(batch.first()),batch.fx.command,low,high);
      if (touch::fxValues::bipolar(batch.fx.command)) { low=-128; high=127; }
      if (touch::fxValues::groove(batch.fx.command)) high=PROJECT_MAX_GROOVES-1;
      change(value,low,high,10);
      batch.fx.value=uint8_t(value);
    } else if (r==5 && batch.fill<2) change(batch.note,0,int(p.pitchTable.length)-1,12);
    if (r==6) change(batch.instrument,0,PROJECT_MAX_INSTRUMENTS-1,10);
    if (r==7) change(batch.volume,0,127,10);
    if (r==8) change(batch.delta,-5,5);
  }
}

static void evolveTap(int physical,int c) {
  using E=EvolvePanel;
  const int id=evolvePanel.action(physical);
  if (id<0 || c<0 || c>=evolvePanel.columns(physical)) return;
  if (!validBatch()) { cancelBatch(); return; }
  if (evolvePanel.stepsOpen) { fillStepsTap(id,c); return; }
  if (id==E::Progress && evolvePanel.stepsLink) {
    openFillSteps();
    touchInvalidate();
    return;
  }
  if (id>=E::Print && id<=E::PrintStop) {
    printTap(id,c);
    if (!evolveMenu) return;
  } else if (id>=E::ActivityDirection && id<=E::ProtectLast) {
    activityTap(id,c);
  } else if (id>=E::CutBack && id<=E::CutEnter) {
    cutTap(id,c);
  } else if (id==E::Add) {
    evolvePanel.detail=0;
    evolvePanel.picking=!evolvePanel.picking;
  } else if (id>=E::PitchPattern && id<=E::KeyHint) {
    pitchKeyTap(id,c);
  } else if (id>=E::TimePattern && id<=E::Division) {
    if (id==E::TimePattern || id==E::TimePattern2) {
      const int mode=id==E::TimePattern ? c+1:(c+4)%6;
      if (!mode) {
        batch.timingUnit(false,chipnomadState->project.tickRate);
        batch.evolveTiming=std::min(batch.evolveTiming,EvolveSettings::legacyTimingMs);
        batch.timingSide=0;
        batch.timingAlternate=-1;
      }
      batch.timingMode=uint8_t(mode);
    } else if (id==E::TimeSide) {
      if (!batch.timingMode && c) batch.timingMode=EvolveSettings::Turn;
      batch.timingSide=uint8_t(c);
    } else if (id==E::TimeUnit) batch.timingUnit(c,chipnomadState->project.tickRate);
    else rhythmControl(E::Timing).set(c+1);
    batch.evolveBypass=false;
    rhythmDirty=true;
  } else if (id==E::Motion || id==E::Accent) {
    batch.evolveMode=uint8_t(id==E::Accent ? EvolveSettings::AccentBeat+c:(c+1)%4);
    batch.evolveBypass=false;
    rhythmDirty=true;
  } else if (id>=E::Pick) {
    for (auto param:evolveParameters) if (id==E::Pick+param.id && canAddEvolve(param.id)) {
      evolvePanel.picking=false;
      evolvePanel.detail=param.id;
      if (param.id==E::Pitch) batch.evolveSemitones=true;
      if (param.id==E::Activity && batch.evolveReachable<2) batch.startFill();
      rhythmControl(param.id).set(param.initial);
      return;
    }
  } else if (id==E::Help) {
    if (c && evolvePanel.removable()) {
      if (evolvePanel.detail==E::Start && batch.startPlan.scope && batch.evolveFrozen) {
        screenMessage(MESSAGE_TIME,"Unfreeze to edit");
        return;
      }
      auto control=rhythmControl(evolvePanel.detail);
      if (control.field) control.set(0);
      return;
    }
    evolvePanel.detail=0;
  } else {
    batchTap(id,c);
    if (!evolveMenu) return;
  }
  layoutEvolve();
  touchInvalidate();
}
