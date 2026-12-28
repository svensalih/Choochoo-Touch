// Activity details share the Evolve draft. Protect uses source row numbers,
// so repeated hits under Cycle always refer to the same lock.
static StepMask activitySources(const PlaybackStatus& status) {
  const auto* live=evolveLive(status,batchTrack,batchPhrase) ? &status.tracks[batchTrack]:nullptr;
  return playbackRequiredHits(chipnomadState->project,batchPhrase,batchTrack,batchSong,batchBar,live);
}

// Exempt inherited sources after ranking. Re-ranking as Protect would
// silently move the rest to a different hit.
static int activityPlaying(const PlaybackStatus& status,const EvolveSettings& e,bool peak,int* source=nullptr) {
  const int n=batch.evolveReachable;
  if (!e.activity || e.filling() || n<2 || batchTrack<0) return n;
  const auto ticks=status.evolve[batchTrack].ticks;
  const int silent=peak ? evolveRestCount(n,e.activity,batch.protectedCount()):
      evolveRestingAt(n,e,ticks,batch.protectedCount());
  if (!silent) return n;
  const auto required=activitySources(status);
  int playing=n-silent;
  if (required) {
    protectGroup.rank(e,ticks);
    for (int i=0;i<PHRASE_STEPS;++i) {
      if (!required.has(i) || !protectGroup.position[i] || !protectGroup.restOrder[i] ||
          protectGroup.restOrder[i]>silent) continue;
      if (source && *source<0) *source=i;
      ++playing;
    }
  }
  return playing;
}

static const char* activityHint() {
  if (batch.evolveActivity && !batch.filling() && !batch.evolveBypass) {
    int source=-1;
    const auto& status=chipnomadState->uiPlaybackStatus;
    activityPlaying(status,batch.evolveValues(true),!batch.evolveFrozen && !evolveLive(status,batchTrack,batchPhrase),&source);
    if (source>=0) return number("%02d plays for next hit",source+1);
  }
  if (batch.filling()) {
    if (batch.scaling()) return scaleHint();
    if (!batch.firstExisting) return "Repeat only";
    return batch.fillExisting ? "Borrow selected hits":"Repeat last hit";
  }
  switch (batch.activityOrder()) {
    case EvolveSettings::FollowVelocity: return "Follows accents";
    case EvolveSettings::RestRandom: return "New each cycle";
    case EvolveSettings::RestRotate: return "Shift one hit";
    case EvolveSettings::RestWander: return "Slow changes";
    case EvolveSettings::RestWave: return "Moving gap";
    default: return "Quiet hits rest";
  }
}

struct ProtectGesture {
  bool active=false,moved=false;
  int64_t finger=0;
  int x=0,y=0,top=0,hit=0,w=0,h=0;
};
static ProtectGesture protectGesture;
static EvolveSettings protectDraft;

static void layoutProtect(EvolvePanel& panel) {
  using E=EvolvePanel;
  panel.append(E::ProtectBack);
  panel.append(E::ProtectHint);
  panel.protectTop=std::clamp(panel.protectTop,0,panel.protectLimit());
  if (panel.protectLimit()) panel.append(E::ProtectRange);
  const int lines=std::min(8,(panel.protectSteps+3)/4);
  for (int line=0;line<lines;++line) panel.append(E::ProtectGrid+line);
  panel.append(E::ProtectDone);
  panel.append(E::Transport);
  protectDraft=batch.evolveValues(true);
}

// Reuse the progress line, without adding a permanent display to Phrase.
static const char* mutationProgress() {
  if (batch.evolveBypass) return "Bypass";
  if (batch.evolveFrozen) return "Mutation frozen";
  const auto& status=chipnomadState->uiPlaybackStatus;
  if (!evolveLive(status,batchTrack,batchPhrase)) return "Waiting for phrase";
  const unsigned n=batch.mutationCount();
  if (!n) return "No sound changes";
  const unsigned tick=status.evolve[batchTrack].ticks;
  const unsigned up=96u<<batch.evolveDuration,period=96u<<batch.mutationSpeed;
  const unsigned left=tick<up ? up-tick+period:period-(tick-up)%period;
  static char buf[64];
  if (n>1 && batch.mutationHits>1)
    snprintf(buf,sizeof(buf),"Next in %.1f Bars",left/96.);
  else {
    unsigned index=tick<up ? 0:((tick-up)/period)%n;
    for (size_t i=0;i<PHRASE_STEPS;++i) {
      if (batch.scaling()) {
        const auto& s=batch.scalePlan.slots[i];
        if (s.count<2 || s.rank>batch.fillExtra) continue;
      } else if (i>=batch.fillPlan.targets.size() || !batch.fillPlan.targets[i].count ||
                 batch.fillPlan.rank[i]>batch.fillExtra) continue;
      if (!index--) {
        snprintf(buf,sizeof(buf),"Next %02d in %.1f Bars",int(i+1),left/96.);
        break;
      }
    }
  }
  return buf;
}

static constexpr int scaleRanges[]={2,5,7,12};
static const char* linkText(evolveFill::ScalePlan::Link link) {
  using S=evolveFill::ScalePlan;
  switch (link) {
    case S::Pass: return "Pass to";
    case S::Toward: return "Toward";
    case S::Neighbour: return "Neighbour";
    case S::Adjacent: return "Near: adjacent";
    case S::OtherInstrument: return "Near: other instr";
    case S::Dense: return "Near: many hits";
    case S::OffScale: return "Near: off scale";
    case S::Limit: return "Near: range";
    case S::MovingPitch: return "Near: Pitch on";
    case S::Tuning: return "Near: tuning";
    default: return "Near: no target";
  }
}

static bool linkedStep(evolveFill::ScalePlan::Link link) {
  using S=evolveFill::ScalePlan;
  return link==S::Pass || link==S::Toward || link==S::Neighbour;
}

static const char* scaleStatus() {
  if (batch.evolveBypass) return "Scale bypassed";
  const auto& plan=batch.scalePlan;
  if (!plan.count || plan.sliced || plan.unknown) return scaleHint();
  const auto& status=chipnomadState->uiPlaybackStatus;
  const auto e=batch.evolveValues(true);
  const bool playing=evolveLive(status,batchTrack,batchPhrase);
  const auto ticks=playing ? status.evolve[batchTrack].ticks:evolveRise(e);
  const auto active=plan.active(e,ticks);
  if (!active) return "Waiting for Fill";
  int i=0;
  while (i<PHRASE_STEPS && plan.slots[i].rank!=1) ++i;
  if (i>=PHRASE_STEPS) return scaleHint();
  const int cents=plan.interval(e,i,ticks);
  static char buf[64];
  if (batch.scaleRelative) {
    snprintf(buf,sizeof(buf),"%02d  Relative  %+d st",i+1,cents/100);
  } else {
    const auto& p=chipnomadState->project;
    const auto& r=p.phrases[batchPhrase].rows[batch.repeatPlan.from[i]-1];
    const auto& ctx=plan.context;
    const int base=100*p.instruments[r.instrument].chip.sample.rootMidi+
        sampleBaseCents(p,r,ctx.transpose,ctx.root,ctx.mask);
    const int midi=(base+cents)/100;
    const auto name=pitchNote((midi%12+12)%12);
    const int octave=int(std::floor(midi/12.))-1;
    if (batch.scaleConnect) {
      const auto link=plan.slots[i].link;
      if (linkedStep(link))
        snprintf(buf,sizeof(buf),"%02d %s%d  %s %02d",i+1,name,octave,linkText(link),batch.repeatPlan.afterRun(i)+1);
      else snprintf(buf,sizeof(buf),"%02d %s%d  %s",i+1,name,octave,linkText(link));
    } else snprintf(buf,sizeof(buf),"%02d  %s%d   %+d ct",i+1,name,octave,cents);
  }
  return buf;
}
// Describe the peak, not the changing number of sounding hits. Scale
// can drop an anchor in this occurrence, compacting the remaining ranks.
static const char* rhythmMatch(const evolveFill::Plan& plan,const evolveFill::ScalePlan* scale,int extra) {
  using G=evolveFill::Euclid;
  if (!plan.count) return "No gaps";
  if (scale) {
    if (!scale->count) return "No pitches";
    for (int i=0;i<PHRASE_STEPS;++i)
      if (plan.rank[i] && plan.rank[i]<=extra && !scale->slots[i].rank) return "Adapted";
  }
  if (plan.grid.match==G::KeptCurrent) return "Kept Current";
  return plan.grid.match==G::Exact ? "Exact":"Adapted";
}

static bool activityFocus(int id,int c) {
  using E=EvolvePanel;
  if (id==E::ActivityDirection) return c==(batch.filling() ? 2:int(batch.buildActivity));
  if (id==E::FillSource) return c==(batch.fillScale ? 2:int(batch.fillExisting));
  if (id==E::ScaleRange) return batch.scaleRange==scaleRanges[c];
  if (id==E::ScaleMotion) return c==2 ? batch.scaleRelative:c==(batch.scaleConnect ? 3:int(batch.scaleWide));
  if (id==E::Mutation) return batch.mutationHits!=0;
  if (id==E::Ghost) return c ? batch.euclid:batch.ghostNotes;
  if (id==E::RhythmMode) return c==int(batch.euclid);
  if (id==E::ActivityModes) return batch.activityOrder()==c+EvolveSettings::RestRandom;
  if (id<E::ProtectGrid || id>E::ProtectLast) return false;
  const int i=evolvePanel.protectRow(id,c);
  return batch.activityRows.has(i) && batch.protectedRows.has(i);
}

static const char* activityText(int id,int c) {
  using E=EvolvePanel;
  static char buf[64];
  if (id==E::FillSource) return c==3 ? "Remove":c==2 ? "Scale":c ? "Existing":"Repeat";
  if (id==E::ScaleBack) return "< Fill   Ghost Notes";
  if (id==E::ScaleRange) return number("+/-%d",scaleRanges[c]);
  if (id==E::ScaleMotion) return c==3 ? "Connect":c==2 ? "Relative":c ? "Wide":"Near";
  if (id==E::Mutation) return batch.mutationHits ? "Mutation  On  >":"Mutation  Off";
  if (id==E::MutationBack) return c ? "Turn off":"< Mutation";
  if (id==E::MutationAmount) {
    const int count=batch.mutationCount();
    snprintf(buf,sizeof(buf),"Amount  %d of %d",std::min(batch.mutationHits,count),count);
    return buf;
  }
  if (id==E::MutationEvery) return batch.mutationSpeed ?
      number("Every  %d Bars",1<<batch.mutationSpeed):"Every  1 Bar";
  if (id==E::MutationReturn) return number("Return  %d %%",batch.mutationReturn*25);
  if (id==E::MutationHint) {
    if (!batch.mutationCount()) return "No alternate sounds";
    if (!batch.mutationCount(2)) return "Two sounds alternate";
    constexpr const char* home[]={"Keep other sounds","Back 1 in 5 turns",
      "Back 1 in 3 turns","Back 3 in 7 turns","Back 1 in 2 turns"};
    return home[batch.mutationReturn];
  }
  if (id==E::Ghost) return c ? (batch.euclid ? "Euclid >":"Rhythm >"):
      (batch.ghostNotes ? "Ghost On":"Ghost Off");
  if (id==E::RhythmBack) return "< Fill   Rhythm";
  if (id==E::RhythmMode) return c ? "Euclid":"Current";
  if (id==E::Rotation) {
    if (batch.rotation>=0) return number("Rotation  %d",batch.rotation%batch.fillSpan);
    if (batch.repeatPlan.grid.match==evolveFill::Euclid::KeptCurrent || !batch.fillGoal())
      return "Rotation  Auto";
    return number("Rotation  Auto %d",int(batch.repeatPlan.grid.turn));
  }
  if (id==E::RhythmResult) {
    const auto& plan=batch.repeatPlan;
    if (batch.euclid)
      snprintf(buf,sizeof(buf),"%d of %d  %s",plan.sources+batch.fillGoal(),batch.fillSpan,
               rhythmMatch(plan,batch.scaling() ? &batch.scalePlan:nullptr,batch.fillExtra));
    else snprintf(buf,sizeof(buf),"%d + %d = %d hits",plan.sources,batch.fillGoal(),plan.sources+batch.fillGoal());
    return buf;
  }
  if (id==E::GhostLow) return number("Low  %d %%",batch.ghostLow);
  if (id==E::GhostHigh) return number("High  %d %%",batch.ghostHigh);
  if (id==E::ActivityDirection) {
    if (c==2) return batch.fillPlan.count || batch.filling() ? "Fill":"No gaps";
    if (batch.filling() || batch.evolveReachable<2) return c ? "Build":"Thin";
    const int n=batch.evolveReachable;
    const int sparse=activityPlaying(chipnomadState->uiPlaybackStatus,batch.evolveValues(true),true);
    snprintf(buf,sizeof(buf),c ? "Build %d>%d":"Thin %d>%d",c ? sparse:n,c ? n:sparse);
    return buf;
  }
  if (id==E::ActivityModes) {
    constexpr const char* labels[]={"Random","Rotate","Wander","Wave"};
    return labels[c];
  }
  if (id==E::Protect) {
    const int count=batch.protectedCount();
    return count ? number(count==1 ? "Protect  %d hit  >":"Protect  %d hits  >",count):"Protect hits  >";
  }
  if (id==E::ProtectBack) return number("< Activity   %d locked",batch.protectedCount());
  if (id==E::ProtectHint) return "Tap hit  * Lock  x Rest";
  if (id==E::ProtectDone) return c ? "Done":"Clear locks";
  if (id==E::ProtectRange) {
    if (c!=1) return c ? "Next >":"< Prev";
    const int start=4*evolvePanel.protectTop;
    snprintf(buf,sizeof(buf),"%02d-%02d",start+1,std::min(start+32,evolvePanel.protectSteps));
    return buf;
  }
  const int i=evolvePanel.protectRow(id,c);
  if (!batch.activityRows.has(i)) return "--";
  const auto& status=chipnomadState->uiPlaybackStatus;
  const bool rest=(batch.evolveFrozen || evolveLive(status,batchTrack,batchPhrase)) &&
      protectGroup.rests(protectDraft,i,status.evolve[batchTrack].ticks) && !activitySources(status).has(i);
  snprintf(buf,sizeof(buf),"%02d%s",i+1,batch.protectedRows.has(i) ? "*":rest ? "x":"");
  return buf;
}

static void activityTap(int id,int c) {
  using E=EvolvePanel;
  auto& panel=evolvePanel;
  if (id==E::RhythmBack || (id==E::Ghost && c)) {
    panel.rhythmOpen=id==E::Ghost;
    return;
  }
  if (id==E::RhythmMode) {
    if (batch.euclid==bool(c)) return;
    batch.euclid=c!=0;
    auto& p=chipnomadState->project;
    batch.prepareFill(p,p.phrases[batchPhrase]);
    batch.evolveBypass=false;
    rhythmDirty=true;
    return;
  }
  if (id==E::Mutation) {
    panel.mutationOpen=true;
    if (batch.mutationHits) return;
    if (!batch.mutationCount()) { panel.mutationOpen=false; return; }
    batch.mutationHits=1;
    batch.evolveBypass=false;
    rhythmDirty=true;
    return;
  }
  if (id==E::MutationBack) {
    panel.mutationOpen=false;
    if (c) {
      batch.mutationHits=0;
      batch.evolveBypass=false;
      rhythmDirty=true;
    }
    return;
  }
  if (id==E::Protect) {
    auto& p=chipnomadState->project;
    const auto& ph=p.phrases[batchPhrase];
    panel.protectSteps=ph.cycle ? std::min(int(ph.cycle),ph.steps()):ph.steps();
    int first=0;
    while (first<panel.protectSteps && !batch.activityRows.has(first)) ++first;
    panel.protectTop=std::min(first/32*8,panel.protectLimit());
    panel.protectOpen=true;
    protectGesture={};
    return;
  }
  if (id==E::ProtectBack || (id==E::ProtectDone && c)) {
    panel.protectOpen=false;
    return;
  }
  if (id==E::ProtectRange) {
    panel.protectTop=std::clamp(panel.protectTop+(c-1)*8,0,panel.protectLimit());
    return;
  }
  if (id==E::ActivityDirection) {
    if (c==2) {
      if (!batch.fillPlan.count) { screenMessage(MESSAGE_TIME,"Need gaps after a hit"); return; }
      batch.startFill();
    } else {
      if (batch.evolveReachable<2) { screenMessage(MESSAGE_TIME,"Select 2 or more hits"); return; }
      batch.fillMode=false;
      batch.buildActivity=c!=0;
    }
  } else if (id==E::FillSource) {
    if (c==3) { rhythmControl(E::Activity).set(0); return; }
    panel.mutationOpen=false;
    batch.fillExisting=c==1;
    panel.scaleOpen=batch.fillScale=c==2;
    if (!batch.fillScale) batch.scaleConnect=false;
  } else if (id==E::ScaleBack) {
    panel.scaleOpen=false;
    return;
  } else if (id==E::ScaleRange) batch.scaleRange=scaleRanges[c];
  else if (id==E::ScaleMotion) {
    if (c==3 && batch.mutationHits) {
      screenMessage(MESSAGE_TIME,"Turn off Mutation first");
      return;
    }
    batch.scaleConnect=c==3;
    if (c==2) batch.scaleRelative=!batch.scaleRelative;
    else {
      batch.scaleWide=c==1;
      if (batch.scaleConnect) batch.scaleRelative=false;
    }
  } else if (id==E::Ghost) batch.ghostNotes=!batch.ghostNotes;
  else if (id==E::ActivityModes) batch.activityMode=uint8_t(EvolveSettings::RestRandom+c);
  else if (id==E::ProtectDone) {
    // Don't erase protection temporarily hidden by a shorter Cycle.
    for (int i=0;i<PHRASE_STEPS;++i)
      if (batch.activityRows.has(i) && batch.protectedRows.has(i)) batch.protectedRows^=StepMask::single(i);
  } else if (id>=E::ProtectGrid && id<=E::ProtectLast) {
    const int i=panel.protectRow(id,c);
    if (!batch.activityRows.has(i)) return;
    batch.protectedRows^=StepMask::single(i);
  } else return;
  batch.evolveBypass=false;
  rhythmDirty=true;
}

#include "touch_fill_steps.inc"

// Own a grid contact through release. A scroll can never toggle a lock,
// including when the finger returns to the original cell or hits the edge.
static bool protectContact(Contact event,int64_t finger,int x,int y,int w,int h) {
  using E=EvolvePanel;
  auto& g=protectGesture;
  auto& panel=evolvePanel;
  const bool steps=panel.stepsOpen;
  int& current=steps ? panel.stepsTop:panel.protectTop;
  Surface surface{w,h,Page::batch};
  if (event==Contact::down) {
    if (g.active) { g.moved=true; return true; }
    const int hit=surface.hit(x,y);
    const int id=panel.action((hit-100)/8);
    if (steps ? (id<E::StepsFirst || id>E::StepsLast):(id<E::ProtectGrid || id>E::ProtectLast)) return false;
    g={true,false,finger,x,y,current,hit,w,h};
    return true;
  }
  if (!g.active) return false;
  if (g.finger!=finger) return true;
  if (g.w!=w || g.h!=h || !validBatch()) { g={}; return true; }
  const int slop=std::max(6,w/50);
  if (std::abs(y-g.y)>slop || std::abs(x-g.x)>slop) g.moved=true;
  if (g.moved) {
    const int height=std::max(1,surface.y(2)-surface.y(1));
    const int limit=steps ? panel.stepsLimit():panel.protectLimit();
    const int top=std::clamp(g.top+int(std::lround((g.y-y)/double(height))),0,limit);
    if (current!=top) { current=top; touchInvalidate(); }
  }
  if (event==Contact::up) {
    if (!g.moved && g.hit==surface.hit(x,y)) {
      const int id=panel.action((g.hit-100)/8), c=(g.hit-100)%8;
      if (steps) fillStepsTap(id,c);
      else {
        activityTap(id,c);
        layoutEvolve();
        touchInvalidate();
      }
    }
    g={};
  }
  return true;
}
