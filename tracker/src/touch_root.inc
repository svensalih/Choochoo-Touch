// Auto Detect produces independent note, key and tempo drafts. Only the
// action on the visible page can be committed. Never infer a project edit.
static uint64_t rootRevision;
static void openRoot() {
  silence();
  openSound();
  soundGroup=SoundGroup::root;
  rootKeyView=rootTempoView=false;
  rootRevision=editHistoryRevision();
  rootEditor.open(cInstrument,chipnomadState->project.instruments[cInstrument].chip.sample);
  touchInvalidate();
}
static void leaveRoot() {
  silence();
  rootEditor.close();
  rootKeyView=rootTempoView=false;
  soundSlot=-1;
  soundGroup=SoundGroup::basic;
  touchInvalidate();
}
static bool validRoot() {
  if (!chipnomadState || currentScreen!=&screenInstrument || soundSlot!=cInstrument ||
      detailed || !appHasProject() || rootRevision!=editHistoryRevision()) return false;
  const auto& inst=chipnomadState->project.instruments[cInstrument];
  return inst.type==InstrumentType::Sample && rootEditor.matches(cInstrument,inst.chip.sample);
}

static const char* tempoLink() {
  const auto& d=rootEditor.tempoDraft;
  static char label[48];
  if (!d.value()) return rootEditor.pulse==tempo::State::varies ?
    "BPM varies / Bars  >":"BPM / Count bars  >";
  snprintf(label,sizeof(label),"Sample  %s  >",tempo::text(d.value()));
  return label;
}
static const char* tempoResultText(int r,int c) {
  const auto& ed=rootEditor;
  const auto& d=ed.tempoDraft;
  const int value=d.value();
  const int current=tempo::projectValue(chipnomadState->project.tickRate);
  const bool internal=appSettings.clockSource==ClockSource::internal;
  static char label[48];
  switch (r) {
    case 1: return number("< Instr %02d   Sample BPM",ed.slot);
    case 2:
      snprintf(label,sizeof(label),"Trim %.3f s",d.seconds);
      return label;
    case 4:
      if (d.bars) return d.bars==1 ? "From 1 bar":number("From %d bars",d.bars);
      if (ed.pulse==tempo::State::estimate) return "Estimate - check by ear";
      if (ed.pulse==tempo::State::varies) return "Tempo varies - trim";
      if (ed.pulse==tempo::State::shortClip) return "Try a longer region";
      return value ? "At original speed":"No clear pulse";
    case 5: return value ? tempo::text(value):"Try 4+ steady beats";
    case 6: return d.byRatio(c) ? (!c ? "Half":c==1 ? "Auto":"Double"):"";
    case 7: return "Exact loop (4/4 bars)";
    case 8: return d.byBars(1<<c) ? number("%d",1<<c):"--";
    case 9:
      snprintf(label,sizeof(label),"Project  %s",tempo::text(current));
      return label;
    case 10:
      if (!internal) return "External clock";
      if (!value) return "";
      return value==current ? "Already at this BPM":"Set Project BPM";
    case 11: return ed.keys.count ? "Sample Key >":"";
    case 12: return c ? "Root Note":audition ? "Stop preview":"Preview";
    case 13:
      if (!d.confirm || !internal) return "Sample stays unchanged";
      snprintf(label,sizeof(label),"Apply %s to song",tempo::text(value));
      return label;
    case 14: return !c ? "Cancel":c==2 ? (selected(30) ? "Stop":"Play"):
      d.confirm && internal ? "Apply":"";
    default: return "";
  }
}
static void tempoResultTap(int r,int c,const InstrumentSample& s) {
  auto& ed=rootEditor;
  auto& d=ed.tempoDraft;
  auto& tickRate=chipnomadState->project.tickRate;
  if (r==6 || r==8) d.choose(r,c);
  if (r==11 && ed.keys.count) {
    ed.tempoView=d.confirm=false;
    ed.keyView=true;
  }
  if (r==12 && c==1) ed.useNote();
  if (r==10 || (r==14 && c==1 && d.confirm)) {
    if (appSettings.clockSource!=ClockSource::internal || !d.value() ||
        d.value()==tempo::projectValue(tickRate)) {
      d.confirm=false;
      return;
    }
    if (r==10) { d.confirm=!d.confirm; return; }
    if (!ed.currentAudio(s)) {
      leaveRoot();
      screenMessage(MESSAGE_TIME_ERROR,"Sample changed");
      return;
    }
    if (tempo::update(tickRate,d.value())) {
      projectModified=1;
      appPublishProjectEdit();
    }
    leaveRoot();
  }
}

static const char* keyResultText(int r,int c) {
  const auto& ed=rootEditor;
  static char text[64];
  if (r==1) return number("< Instr %02d   Sample Key",ed.slot);
  if (r==2) return tempoLink();
  if (r==4) return ed.keys.state==music::State::uncertain ? "Unsure - compare keys":"Compare relative keys";
  if (r>=5 && r<=7) {
    if (r-5>=ed.keys.count) return "";
    const auto k=ed.keys.choices[r-5];
    snprintf(text,sizeof(text),"%s %s",root::name(k.root),k.scale==EvolveKey::Minor ? "Minor":"Major");
    return text;
  }
  if (r==12) return c ? "Root Note":audition ? "Stop preview":"Preview";
  if (r==14) return !c ? "Cancel":c==2 ? (selected(30) ? "Stop":"Play"):
    ed.pick<0 ? "":ed.projectTarget ? "Apply":"Copy";
  if (ed.pick<0) {
    if (r==8) return "Tap to see scale notes";
    if (r==9) return "First two share notes";
    if (r==11) return "Root Note stays unchanged";
    if (r==13) return "No transposition applied";
    return "";
  }
  if (r==8) {
    const auto k=ed.picked();
    const auto mask=k.degrees();
    int n=0;
    for (int i=0;i<12;++i) if (mask&(1u<<i))
      n+=snprintf(text+n,sizeof(text)-n,"%s%s",i ? " ":"",root::name(k.root+i));
    return text;
  }
  if (r==9) return ed.projectTarget ? number("Linked phrases: %d",music::followers(chipnomadState->project)):
                                         "Paste in Evolve > Pitch";
  if (r==10) return "Copy for Phrase";
  if (r==11) return "Set Project Key";
  if (r==13) {
    if (!ed.projectTarget) return "Paste in this session";
    auto key=ed.picked();
    snprintf(text,sizeof(text),"Apply %s %s to project",root::name(key.root),
             key.scale==EvolveKey::Minor ? "Minor":"Major");
    return text;
  }
  return "";
}

static const char* rootText(int r,int c) {
  const auto& ed=rootEditor;
  static char label[48];
  using E=root::Editor;
  if (r==3) return ed.status==E::working ? "Analyzing...":"Auto Detect";
  if (ed.tempoView) return tempoResultText(r,c);
  if (ed.keyView) return keyResultText(r,c);
  switch (r) {
    case 1: return number("< Instr %02d    Root Note",ed.slot);
    case 2:
      if (!ed.saved) return "Saved   Unset";
      snprintf(label,sizeof(label),"Saved   %s%d",root::name(ed.saved),ed.saved/12-1);
      return label;
    case 4:
      switch (ed.status) {
        case E::found: return ed.suggestion.uncertain ? "Uncertain - check pitch":"Stable pitch";
        case E::unclear:
          switch (ed.keys.state) {
            case music::State::shortClip: return "Try a longer region";
            case music::State::sparse: return "Too few different notes";
            case music::State::tuning: return "Between semitones";
            case music::State::split: return "Key changes - trim audio";
            case music::State::weak: return "No clear key or note";
            default: return "Choose a note manually";
          }
        case E::tooShort: return "Check sample length";
        case E::unavailable: return "Audio unavailable";
        case E::working: return "Using trimmed audio";
        default: return "Note, key and BPM";
      }
    case 5:
      if (ed.status==E::unclear && !ed.keys.count)
        return ed.keys.state==music::State::shortClip ? "Key needs 1.6 s or more":"Try a melodic section";
      if (ed.status!=E::found) return ed.status==E::working ? "":"Choose note and octave";
      snprintf(label,sizeof(label),"%.1f Hz   %+d cents",ed.suggestion.hz,ed.suggestion.cents);
      return label;
    case 6:
      if (!ed.draft) return "Root Note   --";
      snprintf(label,sizeof(label),"Root Note   %s%d",root::name(ed.draft),ed.octave);
      return label;
    case 7: case 8: return root::name(6*(r-7)+c);
    case 9: return number("Octave   %d",ed.octave);
    case 10: case 11: return number("%d",5*(r-10)+c);
    case 12: return !c ? (audition ? "Stop preview":"Preview"):(ed.draft ? "Clear":"");
    case 13: return ed.keys.count ? "Sample Key >":ed.hasTempoPage() ? tempoLink():"Keeps playback unchanged";
    case 14:
      if (!c) return "Cancel";
      if (c==1) return ed.status==E::working ? "":ed.draft==ed.saved ? "Done":"Apply";
      return selected(30) ? "Stop":"Play";
    default: return "";
  }
}
static void useSampleKey() {
  auto& ed=rootEditor;
  if (ed.pick<0) return;
  auto& project=chipnomadState->project;
  if (!ed.currentAudio(project.instruments[cInstrument].chip.sample)) {
    leaveRoot();
    screenMessage(MESSAGE_TIME_ERROR,"Sample changed");
    return;
  }
  if (!ed.projectTarget) {
    ed.copyForPitch();
    screenMessage(MESSAGE_TIME,"Copied for Evolve Pitch");
  } else if (project.grooveSettings.pitchKey!=ed.picked()) {
    EditHistoryScope edit("Project Key");
    if (!editHistoryCapture(EditObject::groove)) return;
    project.grooveSettings.pitchKey=ed.picked();
    projectModified=1;
    appPublishProjectEdit();
  }
  leaveRoot();
}
static void rootTap(int r,int c) {
  if (!validRoot()) { leaveRoot(); return; }
  auto& s=chipnomadState->project.instruments[cInstrument].chip.sample;
  auto& ed=rootEditor;
  if (r==1 || (r==14 && !c)) { leaveRoot(); return; }
  if (r==3) ed.start(cInstrument,s);
  else if (r==12 && !c) {
    if (audition) silence();
    else if (!(audition=playEditorRegion(&s,false)))
      screenMessage(MESSAGE_TIME_ERROR,"Check sample region");
  } else if (r==14 && c==2) transport(selected(30) ? 1:0);
  else if (ed.tempoView) tempoResultTap(r,c,s);
  else if (ed.hasTempoPage() && ((ed.keyView && r==2) || (!ed.keyView && !ed.keys.count && r==13))) {
    ed.tempoView=true;
    ed.keyView=ed.projectTarget=false;
  } else if (ed.keyView) {
    if (r>=5 && r<5+ed.keys.count) ed.pick=r-5;
    if ((r==10 || r==11) && ed.pick>=0) ed.projectTarget=r==11;
    if (r==12 && c==1) ed.useNote();
    if (r==14 && c==1) useSampleKey();
  } else if (r==13 && ed.keys.count) ed.keyView=true;
  else if (r==7 || r==8 || r==10 || r==11 || (r==12 && c)) ed.choose(r,c);
  else if (r==14 && c==1 && ed.status!=root::Editor::working) {
    if (ed.apply(cInstrument,s)) {
      projectModified=1;
      appPublishProjectEdit();
    }
    leaveRoot();
  }
  rootKeyView=ed.keyView;
  rootTempoView=ed.tempoView;
  touchInvalidate();
}
static void pollRoot() {
  if (rootEditor.slot>=0) {
    if (!validRoot()) leaveRoot();
    else if (audition && editorPreviewFrame(chipnomadState->project.instruments[cInstrument].chip.sample.data)<0) {
      silence();
      touchInvalidate();
    }
  }
  if (rootEditor.poll()) {
    if (!rootEditor.currentAudio(chipnomadState->project.instruments[cInstrument].chip.sample)) {
      leaveRoot();
      screenMessage(MESSAGE_TIME_ERROR,"Sample changed");
    }
    rootKeyView=rootEditor.keyView;
    rootTempoView=rootEditor.tempoView;
    touchInvalidate();
  }
}
