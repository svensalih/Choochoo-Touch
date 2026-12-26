// Part of ChopEditor. Keep four small marker lists so comparing methods or
// toggling the grid never destroys a carefully placed draft cut.
harmony::Analysis analysis;
harmony::Cuts edits[4]{};
bool more=false,aligned=false;

int variation() const { return int(more)*2+int(aligned); }
bool harmonyReady() const { return analysis.state==harmony::Analysis::ready; }
bool canAlign() const { return harmonyReady() && analysis.music.milliBpm; }
const harmony::Cuts& proposed() const {
  return more ? analysis.result.more:analysis.result.strict;
}
void startHarmony(const InstrumentSample& s) {
  using A=harmony::Analysis;
  switch (analysis.begin(cInstrument,s,editHistoryRevision())) {
    case A::invalid: screenMessage(MESSAGE_TIME,"Check sample trim"); return;
    case A::tooShort: screenMessage(MESSAGE_TIME,"Need at least 1 second"); return;
    case A::tooLong: screenMessage(MESSAGE_TIME,number("Trim to %d s or less",analysis.seconds)); return;
    case A::noMemory: screenMessage(MESSAGE_TIME,"Not enough memory"); return;
    case A::started: break;
  }
  silence();
  mode=harmonic;
  more=aligned=singleChop=false;
  for (auto& saved:edits) saved={};
  selected=0;
  pending=s; pending.slice=0;
  touchSetWindow(regionOf(s));
  touchDraftMarkers(pending,0);
  touchInvalidate();
}
void rememberHarmonyDrag() {
  auto& saved=edits[variation()];
  saved.count=sampleSliceBoundCount(&pending);
  std::copy_n(pending.sliceBounds,saved.count,saved.points);
}
void showHarmony(const InstrumentSample& s) {
  silence();
  singleChop=false;
  selected=0;
  pending=s;
  const auto& saved=edits[variation()];
  if (saved.valid()) saved.render(pending,analysis.music,false);
  else proposed().render(pending,analysis.music,aligned);
  touchDraftMarkers(pending,0);
  touchInvalidate();
}
void pollHarmony() {
  if (analysis.state==harmony::Analysis::idle) return;
  if (mode!=harmonic || currentScreen!=&screenSampleSettings || !bound()) {
    analysis.cancel();
    if (mode==harmonic) mode=closed;
    return;
  }
  auto& s=chipnomadState->project.instruments[cInstrument].chip.sample;
  if (!analysis.poll(s,editHistoryRevision())) return;
  if (harmonyReady()) {
    const auto latest=source::library.get(cInstrument,s).data;
    if (latest.source==analysis.music.source) analysis.music=latest;
    showHarmony(s);
  } else {
    const bool stale=analysis.state==harmony::Analysis::stale;
    analysis.cancel();
    mode=home;
    silence();
    selected=0;
    touchChopRedraw(0);
    screenMessage(MESSAGE_TIME,stale ? "Sample changed":"Analysis failed");
    touchInvalidate();
  }
}
const char* harmonyText(const InstrumentSample& s,int r,int c) const {
  if (r==14 && c) return "Cancel";
  if (r==2) {
    if (!harmonyReady() || !proposed().valid()) return "Harmonic Chop";
    static char line[44];
    snprintf(line,sizeof(line),"Harmony  Chop %d/%d",selected+1,proposed().count);
    return line;
  }
  if (!harmonyReady()) return r==3 ? "Analysing...":"";
  if (r==3) {
    if (proposed().count>PROJECT_SAMPLE_MAX_SLICES) return "Over 128 - trim shorter";
    if (!proposed().valid()) return !more ? "No cuts - try More cuts":"No clear changes";
    if (s.slice) return number("Replaces %d chops",sampleSliceBoundCount(&s));
    return edits[variation()].valid() ? "Cuts adjusted":"Tap to hear / Drag cuts";
  }
  if (r==12 && canAlign()) {
    static char label[44];
    snprintf(label,sizeof(label),"Follow beat  %s  %.1f BPM",aligned?"on":"off",analysis.music.milliBpm/1000.);
    return label;
  }
  if (r==13) return c ? "More cuts":"Strict";
  if (r==14 && proposed().valid()) return "Apply";
  return "";
}
void tapHarmony(InstrumentSample& s,int r,int c) {
  if (r==14 && c) {
    analysis.cancel();
    finishCuts(s,false);
    return;
  }
  if (!harmonyReady()) return;
  if (r==14 && proposed().valid()) {
    const bool valid=analysis.matches(s,editHistoryRevision());
    analysis.cancel();
    finishCuts(s,valid);
    if (!valid) screenMessage(MESSAGE_TIME,"Sample changed");
  } else if (r==13 && more!=bool(c)) {
    more=c;
    showHarmony(s);
  } else if (r==12 && canAlign()) {
    aligned=!aligned;
    showHarmony(s);
  }
}
