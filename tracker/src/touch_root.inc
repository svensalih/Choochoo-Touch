// Root Note is a draft. Only Apply writes to the selected instrument.
static root::Editor rootEditor;
static void openRoot() {
  silence();
  openSound();
  soundGroup=SoundGroup::root;
  rootEditor.open(cInstrument,chipnomadState->project.instruments[cInstrument].chip.sample);
  touchInvalidate();
}
static void leaveRoot() {
  silence();
  rootEditor.close();
  soundSlot=-1;
  soundGroup=SoundGroup::basic;
  touchInvalidate();
}
static bool validRoot() {
  if (!chipnomadState || currentScreen!=&screenInstrument || soundSlot!=cInstrument ||
      detailed || !appHasProject()) return false;
  const auto& inst=chipnomadState->project.instruments[cInstrument];
  return inst.type==InstrumentType::Sample && rootEditor.matches(cInstrument,inst.chip.sample);
}
static const char* rootText(int r,int c) {
  const auto& ed=rootEditor;
  static char label[48];
  using E=root::Editor;
  switch (r) {
    case 1: return number("< Instr %02d    Root Note",ed.slot);
    case 2:
      if (!ed.saved) return "Saved   Unset";
      snprintf(label,sizeof(label),"Saved   %s%d",root::name(ed.saved),ed.saved/12-1);
      return label;
    case 3: return ed.status==E::working ? "Analyzing...":"Auto Detect";
    case 4:
      switch (ed.status) {
        case E::found: return ed.suggestion.uncertain ? "Uncertain - check pitch":"Stable pitch";
        case E::unclear: return "No clear single note";
        case E::tooShort: return "Check sample length";
        case E::unavailable: return "Audio unavailable";
        case E::working: return "Using trimmed audio";
        default: return "Pitch at original speed";
      }
    case 5:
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
    case 13: return "Keeps playback unchanged";
    case 14:
      if (!c) return "Cancel";
      if (c==1) return ed.status==E::working ? "":ed.draft==ed.saved ? "Done":"Apply";
      return selected(30) ? "Stop":"Play";
    default: return "";
  }
}
static void rootTap(int r,int c) {
  if (!validRoot()) { leaveRoot(); return; }
  auto& s=chipnomadState->project.instruments[cInstrument].chip.sample;
  if (r==1 || (r==14 && !c)) { leaveRoot(); return; }
  if (r==3) rootEditor.start(cInstrument,s);
  if (r==7 || r==8 || r==10 || r==11 || (r==12 && c)) rootEditor.choose(r,c);
  if (r==12 && !c) {
    if (audition) silence();
    else if (!(audition=playEditorRegion(&s,false)))
      screenMessage(MESSAGE_TIME_ERROR,"Check sample region");
  }
  if (r==14 && c==2) transport(selected(30) ? 1:0);
  if (r==14 && c==1 && rootEditor.status!=root::Editor::working) {
    if (rootEditor.apply(cInstrument,s)) {
      projectModified=1;
      appPublishProjectEdit();
    }
    leaveRoot();
  }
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
  if (rootEditor.poll()) touchInvalidate();
}
