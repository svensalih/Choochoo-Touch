// Read-only snapshot for the Fill detail. Materialise on entry, never from a
// draw call or the audio callback. No retained pointers to a project/sample.
struct FillStep {
  char sound[16]{},from[12]{},why[48]{},detail[48]{};
  bool extra=false;
};
static FillStep fillSteps[PHRASE_STEPS];
static char fillHeading[48];
static char fillGrid[32];

static int fillTranspose(const Project& p) {
  const int shift=barValue(p,p.song[batchSong][batchTrack],batchBar,true);
  return shift==EMPTY_VALUE_16 ? 0:shift;
}

static void stepSound(FillStep& dst,const Project& p,const PhraseRow& row,int shift,
                      const evolveFill::ScaleContext* scale) {
  if (row.note>=p.pitchTable.length) {
    snprintf(dst.sound,sizeof(dst.sound),"%s",row.note==EMPTY_VALUE_8 ? "--":"Off");
    return;
  }
  if (row.instrument<PROJECT_MAX_INSTRUMENTS) {
    const auto& inst=p.instruments[row.instrument];
    if (inst.type==InstrumentType::Sample && sampleActsAsSliced(&inst.chip.sample)) {
      const auto chop=sampleMotion::originalIndex(inst.chip.sample,inst,row,p.pitchTable.length,shift);
      snprintf(dst.sound,sizeof(dst.sound),"Chop %u",unsigned(chop+1));
      return;
    }
    if (scale && inst.type==InstrumentType::Sample && inst.chip.sample.rootMidi>=12 &&
        inst.chip.sample.rootMidi<=119 && p.pitchTable.octaveSize==12) {
      const int cents=100*inst.chip.sample.rootMidi+
          sampleBaseCents(p,row,shift,scale->root,scale->mask)+row.dynamics.pitchCents;
      const int midi=int(std::lround(cents/100.));
      snprintf(dst.sound,sizeof(dst.sound),"%s%d",pitchNote((midi%12+12)%12),int(std::floor(midi/12.))-1);
      return;
    }
  }
  if (p.pitchTable.octaveSize==12)
    snprintf(dst.sound,sizeof(dst.sound),"%s%d",pitchNote(row.note%12),row.note/12);
  else snprintf(dst.sound,sizeof(dst.sound),"Note %d",int(row.note));
}

static const char* blockedStep(const PhraseRow& row) {
  if (row.timing || row.dynamics.micros || row.dynamics.wideTiming) return "Row has timing";
  if (row.swing) return "Row has swing";
  if (row.instrument!=EMPTY_VALUE_8) return "Instrument set";
  if (row.volume!=EMPTY_VALUE_16) return "Volume set";
  for (auto fx:row.fx) if (fx.command!=FX_ID_EMPTY || fx.value) return "Row has FX";
  return "Row has data";
}

static void openFillSteps() {
  auto& v=evolvePanel;
  auto& p=chipnomadState->project;
  const auto& ph=p.phrases[batchPhrase];
  const auto e=batch.evolveValues(true);
  const int shift=fillTranspose(p);
  // Batch::fillPlan contains alternatives for *all* ranks. Mutation order
  // depends on the active subset, so reproduce playbackFill's exact plan.
  evolveFill::Plan plan;
  plan.prepareFor(p,ph,e);
  evolveFill::ScalePlan scale;
  const bool scaled=e.fill.scaleRange!=0;
  if (scaled) scale.build(p,batchPhrase,e,plan,
      evolveFill::ScaleContext::at(p,batchTrack,shift,p.scaleRoot,p.scalePreset),batch.projectKey);
  const auto tick=e.timeAt(evolveRise(e));
  const auto& accent=scaled ? scale.accent:plan.accent;
  const int active=scaled ? scale.active(e,tick):plan.active(e,tick);
  const int goal=std::min<int>(e.fill.extra,scaled ? scale.count:plan.count);
  fillGrid[0]=0;
  if (e.fill.rhythm) {
    const char* result=rhythmMatch(plan,scaled ? &scale:nullptr,e.fill.extra);
    if (!goal || plan.grid.match==evolveFill::Euclid::KeptCurrent)
      snprintf(fillGrid,sizeof(fillGrid),"%s",result);
    else snprintf(fillGrid,sizeof(fillGrid),"%s R%d",result,int(plan.grid.turn));
  }
  const char* priority=e.fill.rhythm ? "Order":"Gap";
  snprintf(fillHeading,sizeof(fillHeading),"< Fill  %s  +%d/%d",
           e.bypass ? "Bypass":e.frozen ? "Frozen":"Target",active,int(e.fill.extra));
  int first=-1,gap=-1;
  for (int i=0;i<ph.steps();++i) {
    const auto& row=ph.rows[i];
    auto& line=fillSteps[i];
    line={};
    const int rank=scaled ? scale.slots[i].rank:plan.rank[i];
    const bool own=row.note!=EMPTY_VALUE_8;
    const bool blank=evolveFill::blank(row);
    PhraseRow out{};
    line.extra=scaled ? scale.resolve(ph,e,plan,i,tick,out):plan.resolve(ph,e,i,tick,out);
    stepSound(line,p,line.extra ? out:row,shift,
              scaled && !e.fill.scaleRelative ? &scale.context:nullptr);
    if (line.extra) {
      if (rank==1) first=i;
      const int src=plan.sourceAt(e,i,tick);
      snprintf(line.from,sizeof(line.from),"%02d",src);
      const char* mode=e.fill.existing ? (src==plan.from[i] ? "Existing":"Mutation"):"Repeat";
      if (scaled) {
        const int cents=out.dynamics.pitchCents;
        if (e.fill.scaleConnect) {
          const auto link=scale.slots[i].link;
          if (linkedStep(link)) {
            const int target=plan.afterRun(i);
            FillStep end{};
            stepSound(end,p,ph.rows[target],shift,&scale.context);
            snprintf(line.from,sizeof(line.from),"%02d>%02d",src,target+1);
            snprintf(line.why,sizeof(line.why),"%02d %s  %s %s",i+1,line.sound,linkText(link),end.sound);
          } else snprintf(line.why,sizeof(line.why),"%02d %s  %s",i+1,line.sound,linkText(link));
        } else if (e.fill.scaleRelative) {
          snprintf(line.why,sizeof(line.why),"%02d  Relative  %+d ct",i+1,cents);
        } else {
          snprintf(line.why,sizeof(line.why),"%02d  %s from %02d  %+d ct",i+1,line.sound,src,cents);
        }
      } else {
        snprintf(line.why,sizeof(line.why),"%02d  %s from %02d",i+1,mode,src);
      }
      if (e.accent()) {
        snprintf(line.detail,sizeof(line.detail),"%s %d/%d  %.1f dB  %d%%",priority,rank,goal,
                 20.*std::log10(accent.gain(e,i,tick)),int(std::lround(100.f*out.trim())));
        continue;
      }
      const int percent=e.fill.ghost ? (100*int(out.dynamics.gain)+32767)/65535:100;
      snprintf(line.detail,sizeof(line.detail),"%s %d/%d  %s%s %d%%",priority,rank,goal,
               scaled ? (e.fill.scaleConnect ? "":e.fill.scaleWide ? "Wide ":"Near "):"",e.fill.ghost ? "Ghost":"Level",percent);
      continue;
    }
    snprintf(line.from,sizeof(line.from),"%s",own ? "Own":"--");
    const char* reason=nullptr;
    if (ph.cycle && i>=ph.cycle) reason="Outside Cycle";
    else if (!e.fill.range.has(i)) reason="Outside selection";
    else if (own) reason=evolveFill::usable(p,row) ? "Written hit":"Not a Fill source";
    else if (!blank) reason=blockedStep(row);
    else if (e.bypass) reason="Fill bypassed";
    else if (!plan.from[i]) reason="No earlier source";
    else if (scaled && !rank) {
      const auto& s=p.instruments[ph.rows[plan.from[i]-1].instrument].chip.sample;
      const auto key=e.fillKey(batch.projectKey);
      if (!key.valid() || key.scale==EvolveKey::Free) reason="Choose a scale";
      else if (!e.fill.scaleRelative && sampleActsAsSliced(&s)) reason="Try Relative";
      else if (!e.fill.scaleRelative && (s.rootMidi<12 || s.rootMidi>119)) reason="Needs Root Note";
      else reason="No scale target";
    } else reason=rank>goal ? "Outside target":"Waiting";
    if (gap<0 && blank && plan.from[i]) gap=i;
    snprintf(line.why,sizeof(line.why),"%02d  %s",i+1,reason);
    if (rank && !e.bypass) snprintf(line.detail,sizeof(line.detail),"%s %d  Target +%d",priority,rank,goal);
    else if (own && e.accent() && !e.bypass && (!ph.cycle || i<ph.cycle) &&
             e.selected(i) && evolveVelocityEligible(p,row))
      snprintf(line.detail,sizeof(line.detail),"Own I%02d  Accent %.1f dB",int(row.instrument),
               20.*std::log10(accent.gain(e,i,tick)));
    else if (own && row.instrument<PROJECT_MAX_INSTRUMENTS)
      snprintf(line.detail,sizeof(line.detail),"Own  Instrument %02d",int(row.instrument));
    else if (!blank) snprintf(line.detail,sizeof(line.detail),"Kept by Fill");
    else if (plan.from[i]) snprintf(line.detail,sizeof(line.detail),"Source %02d",int(plan.from[i]));
    else snprintf(line.detail,sizeof(line.detail),"No extra hit");
  }
  protectGesture={};
  v.stepsOpen=true;
  v.stepsCount=ph.steps();
  if (v.stepsSelected<0 || v.stepsSelected>=v.stepsCount) {
    v.stepsSelected=first>=0 ? first:std::max(0,gap);
    v.stepsTop=v.stepsSelected-fillListRows/2;
  }
  layoutFillList(v);
}

static const char* fillStepsText(int id,int c) {
  using E=EvolvePanel;
  const auto& v=evolvePanel;
  if (id==E::StepsBack) return fillHeading;
  if (id==E::StepsHead) return c==0 ? "Step":c==1 ? "Sound":"From";
  if (id==E::StepsPlay) return c ? "Stop":"Play";
  if (id==E::StepsRange) {
    static char range[48];
    if (*fillGrid) snprintf(range,sizeof(range),"%02d-%02d  %s",v.stepsTop+1,v.stepsTop+v.stepsVisible,fillGrid);
    else snprintf(range,sizeof(range),"%02d-%02d of %d%s",v.stepsTop+1,v.stepsTop+v.stepsVisible,
             v.stepsCount,v.stepsLimit() ? "  Scroll":"");
    return range;
  }
  if (id==E::StepsWhy) return fillSteps[v.stepsSelected].why;
  if (id==E::StepsLevel) return fillSteps[v.stepsSelected].detail;
  const int i=v.stepsRow(id);
  const auto& line=fillSteps[i];
  return c==0 ? number(line.extra ? "+%02d":"%02d",i+1):c==1 ? line.sound:line.from;
}

static void fillStepsTap(int id,int c) {
  using E=EvolvePanel;
  auto& v=evolvePanel;
  if (id==E::StepsBack) {
    v.stepsOpen=false;
    protectGesture={};
    layoutEvolve();
  } else if (id==E::StepsPlay) transport(c);
  else if (id>=E::StepsFirst && id<=E::StepsLast) v.stepsSelected=v.stepsRow(id);
  touchInvalidate();
}
