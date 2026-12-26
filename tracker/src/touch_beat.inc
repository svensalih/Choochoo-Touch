// The only mutable state during Beat editing is in the Evolve draft.
// Changing Row changes the reference waveform, not the selection.
static uint32_t cutBPM();
static int beatSlot() {
  return chipnomadState->project.phrases[batchPhrase].rows[cutEditor.row].instrument;
}
static sampleMotion::BeatGrid beatGrid(const CutSource& src) {
  return sampleMotion::BeatGrid::make(*src.sample,batch.beats[beatSlot()],batch.startPlan,src.whole,cutBPM());
}
static bool cutCurrent(const EvolveReading& r) {
  const auto e=batch.evolveValues(true);
  return r.pattern==e.range && r.beatStamp==sampleMotion::readingStamp(e,chipnomadState->project.tickRate);
}
static const char* beatDivision(unsigned grid) {
  switch (grid) {
    case 1:return "1/4 Beat";
    case 2:return "1/2 Beat";
    case 4:return "1 Beat";
    case 8:return "2 Beats";
    case 16:return "1 Bar";
    default:return "2 Bars";
  }
}
static const char* beatProblem(const InstrumentSample& s,int slot) {
  const auto& b=batch.beats[slot];
  const auto state=batch.beatDraft[slot].state;
  if (s.sampleRate<8000 || s.sampleRate>192000) return "Use 8-192 kHz";
  if (b.source!=sampleMotion::onsetSource(s) || batch.beatDraft[slot].pending()) return "Analysing...";
  if (!b.valid()) return state==beat::Variable ? "Tempo varies":state==beat::Short ?
    "Need 1.5 s":"No clear pulse";
  if (!sampleMotion::BeatGrid::make(s,b,batch.startPlan,sampleMotion::fromSample(s),cutBPM()).count())
    return "No full beat";
  return nullptr;
}
static bool beatReady(bool explain) {
  if (!batch.startPlan.grid || !batch.evolveStartMs) return true;
  auto& p=chipnomadState->project;
  auto& ph=p.phrases[batchPhrase];
  bool seen[PROJECT_MAX_INSTRUMENTS]{};
  for (int i=0;i<ph.steps();++i) if (batch.evolveStartRows.has(i)) {
    const auto& row=ph.rows[i];
    if (row.instrument>=PROJECT_MAX_INSTRUMENTS || seen[row.instrument] || !evolveStartEligible(p,row)) continue;
    seen[row.instrument]=true;
    if (auto msg=beatProblem(p.instruments[row.instrument].chip.sample,row.instrument)) {
      if (explain) {
        char label[48];
        snprintf(label,sizeof(label),"Row %02d  %s",i+1,msg);
        screenMessage(MESSAGE_TIME,label);
        if (evolvePanel.cutOpen && cutEditor.row!=i) {
          cutEditor={};
          cutEditor.row=i;
        }
      }
      return false;
    }
  }
  return true;
}

static void beatTick() {
  static beat::Worker task;
  const bool editing=batchOpen && evolveMenu && batch.startPlan.grid && !batch.evolveFrozen && validBatch();
  auto& p=chipnomadState->project;
  if (task.busy()) {
    const int slot=task.slot;
    auto& d=batch.beatDraft[slot];
    auto& b=batch.beats[slot];
    const auto& inst=p.instruments[slot];
    const auto& s=inst.chip.sample;
    const bool current=editing && batchPhrase==task.phrase && d.state==beat::Working &&
        inst.type==InstrumentType::Sample && s.data && task.signature==sampleMotion::onsetSource(s);
    if (!current) task.cancel();
    if (!task.finish(current ? &s:nullptr,b,d)) return;
    if (editing) { rhythmDirty=true; touchInvalidate(); }
  }
  if (!editing) return;
  const auto& ph=p.phrases[batchPhrase];
  bool seen[PROJECT_MAX_INSTRUMENTS]{};
  for (int i=0;i<ph.steps();++i) if (batch.evolveStartRows.has(i)) {
    const auto& row=ph.rows[i];
    const int slot=row.instrument;
    if (slot>=PROJECT_MAX_INSTRUMENTS || seen[slot] || !evolveStartEligible(p,row)) continue;
    seen[slot]=true;
    const auto& s=p.instruments[slot].chip.sample;
    auto& b=batch.beats[slot];
    auto& d=batch.beatDraft[slot];
    if (s.sampleRate<8000 || s.sampleRate>192000 || (s.channels!=1 && s.channels!=2)) continue;
    const auto signature=sampleMotion::onsetSource(s);
    if (b.source!=signature) { b={signature,sampleFirst(s),0}; d={}; }
    if (d.state!=beat::Queued && (b.valid() || d.state!=beat::Idle)) continue;
    if (!b.valid() && d.state==beat::Idle) {
      auto value=source::library.get(slot,s);
      if (source::borrow(value,b,d)) {
        rhythmDirty=true;
        touchInvalidate();
        continue;
      }
    }
    d.state=beat::Working;
    task.start(s,batchPhrase,slot,signature);
    touchInvalidate();
    break;
  }
}
static void beatAnchor(const CutSource& src,uint32_t frame) {
  const int id=beatSlot();
  auto& b=batch.beats[id];
  b.source=sampleMotion::onsetSource(*src.sample);
  b.first=std::clamp(frame,src.whole.first,src.whole.last-1);
  batch.beatDraft[id].anchored=true;
}
static void beatMarkers(CutGraphData& graph,const CutSource& src) {
  const auto g=beatGrid(src);
  const auto& b=batch.beats[beatSlot()];
  graph.beatOne=b.source==sampleMotion::onsetSource(*src.sample) ?
    std::clamp(b.first,src.whole.first,src.whole.last-1):src.whole.first;
  if (!g.count() || graph.last<g.one) return;
  const auto a=std::max(g.begin,graph.first>g.one ? g.lastAt(graph.first-1)+1:0u);
  const auto z=std::min(g.end,g.lastAt(graph.last)+1);
  if (a>=z) return;
  const auto step=(z-a+127)/128;
  for (auto k=a;k<z;k+=step) graph.boundaries[graph.count++]=uint32_t(g.frame(k));
}
static const char* beatText(const CutSource& src,int id,int c) {
  using E=EvolvePanel;
  static char buf[64];
  const int slot=beatSlot();
  const auto& b=batch.beats[slot];
  const auto& s=*src.sample;
  const auto& draft=batch.beatDraft[slot];
  const auto state=draft.state;
  if (id==E::CutGridA || id==E::CutGridB) return beatDivision(1u<<(c+3*(id==E::CutGridB)));
  if (id==E::CutRatio) return c==0?"Half":c==1?"Detect":"Double";
  if (id==E::CutDone) {
    if (!c) return "< Beat";
    const auto value=source::library.get(slot,s).data;
    if (!value.milliBpm) return "";
    snprintf(buf,sizeof(buf),"Use %.1f BPM",value.milliBpm/1000.);
    return buf;
  }
  if (id==E::CutListen) return "Hear beat 1";
  if (id==E::CutBeatInfo) {
    if (draft.pending()) return "Analysing tempo...";
    if (state==beat::Variable) return b.valid() ? "Tempo varies - BPM kept":"Tempo varies - trim";
    if (state==beat::Short) return b.valid() ? "Too short - BPM kept":"Need 1.5 s or more";
    if (state==beat::Unclear) return b.valid() ? "No pulse - BPM kept":"No pulse - tap BPM";
    if (auto msg=beatProblem(s,slot)) return b.valid() ? "Shorten grid or length":msg;
    if (state==beat::Estimate) return "Estimate - check by ear";
    if ((state==beat::Suggested || state==beat::Check) && !batch.beatDraft[slot].anchored)
      return "Check beat 1";
    return "Drag 1 above the wave";
  }
  if (id==E::CutAnchor) {
    const auto f=b.source==sampleMotion::onsetSource(s) ? std::max(b.first,src.whole.first):src.whole.first;
    snprintf(buf,sizeof(buf),"Beat 1   %.2f ms",1000.*(f-src.whole.first)/s.sampleRate);
  } else if (id==E::CutTempo) {
    if (draft.pending()) return "Analysing...";
    if (!b.valid()) return "Set source BPM";
    snprintf(buf,sizeof(buf),state==beat::Estimate ? "Estimate %.2f BPM":"Source  %.3f BPM",b.milliBpm/1000.);
  } else if (c) {
    const auto g=beatGrid(src);
    if (!g.count() && b.valid()) {
      if (batch.evolveFrozen) return "Frozen";
      const auto& ph=chipnomadState->project.phrases[batchPhrase];
      const auto& row=ph.rows[cutEditor.row];
      const auto preview=batch.evolveValues(true);
      if (preview.bypass || !ph.evolve.selected(cutEditor.row) || !(ph.evolve.range==preview.range) ||
          ph.evolve.beatStamp()!=preview.beatStamp()) return "No full beat";
      return sampleMotion::matches(s,row,row.dynamics.cut) ? "No fit - fixed":"No fit - original";
    }
    if (!g.count()) return beatDivision(batch.startPlan.grid);
    snprintf(buf,sizeof(buf),"%s  (%u)",beatDivision(batch.startPlan.grid),g.count());
  } else {
    if (draft.pending()) return "Analysing...";
    if (!b.valid()) {
      if (state==beat::Unclear) return "No pulse / BPM";
      if (state==beat::Variable) return "Varies / Set BPM";
      if (state==beat::Short) return "Short / Set BPM";
      return "Set source BPM";
    }
    if (state==beat::Estimate) snprintf(buf,sizeof(buf),"~%.2f BPM",b.milliBpm/1000.);
    else if (b.milliBpm%1000) snprintf(buf,sizeof(buf),"%.3f BPM",b.milliBpm/1000.);
    else snprintf(buf,sizeof(buf),"%u BPM",b.milliBpm/1000);
  }
  return buf;
}
