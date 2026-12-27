// Inside Evolve. A project change travels with the rhythm preview and
// shares one Apply/Cancel operation with the phrase.
static const char* pitchNote(int index) {
  static constexpr const char* names[]={"C","C#","D","D#","E","F","F#","G","G#","A","A#","B"};
  return names[index%12];
}
static const char* pitchScale(int index) {
  static constexpr const char* names[]={"Free","Chromatic","Major","Minor","Major Pent","Minor Pent","Blues","Custom"};
  return names[index];
}
// Only offer a shortcut when the selected pitch rows name one source.
static int pitchSourceSlot() {
  const auto& p=chipnomadState->project;
  const auto& ph=p.phrases[batchPhrase];
  int slot=-1;
  for (int i=0;i<ph.steps();++i) if (batch.evolvePitchRows.has(i)) {
    const auto n=ph.rows[i].instrument;
    if (n>=PROJECT_MAX_INSTRUMENTS || p.instruments[n].type!=InstrumentType::Sample ||
        (slot>=0 && slot!=n)) return -1;
    slot=n;
  }
  return slot;
}
static source::Result pitchSource(int slot) {
  if (slot<0) return {};
  return source::library.get(slot,chipnomadState->project.instruments[slot].chip.sample);
}
static void layoutPitchKey(EvolvePanel& panel) {
  using E=EvolvePanel;
  panel.append(E::KeyBack);
  panel.append(E::KeyScope);
  panel.append(E::Inherit);
  panel.append(E::RootA);
  panel.append(E::RootB);
  panel.append(E::ScalesA);
  panel.append(E::ScalesB);
  panel.append(E::ScalesC);
  const bool copied=music::copiedKey.available(chipnomadState->project);
  if (copied) panel.append(E::CopiedKey);
  const bool fromSample=pitchSource(pitchSourceSlot()).data.key!=0;
  if (fromSample) panel.append(E::SourceKey);
  if (batch.selectedKey().scale==EvolveKey::Custom) {
    if (!copied && !fromSample) panel.append(E::CustomLabel);
    panel.append(E::CustomA);
    panel.append(E::CustomB);
  }
  if (panel.size+4<=E::capacity) panel.append(E::KeyHint);
  panel.append(E::Switches);
  panel.append(E::Apply);
  panel.append(E::Transport);
}
static bool editingScale() {
  return batch.scaling() && evolvePanel.detail==EvolvePanel::Activity;
}
static const char* scaleHint() {
  if (!batch.selectedKey().scale) return "Choose a scale";
  const auto& plan=batch.scalePlan;
  if (!plan.count) {
    if (plan.sliced) return "Chops: use Relative";
    if (plan.unknown) return "Set Root Note in Instr";
    return "No note: widen range";
  }
  if (plan.sliced || plan.unknown) return number("Skipped %d sources",plan.sliced+plan.unknown);
  return batch.scaleRelative ? "Intervals from each hit":"In scale";
}
static const char* pitchHint() {
  if (editingScale()) return scaleHint();
  if (!batch.evolvePitches) return "Use Speed 100%";
  if (!batch.pitchMode) return "Classic tuning";
  if (!batch.selectedKey().scale) return "Free pitch";
  auto& p=chipnomadState->project;
  const auto draft=batch.evolveValues(false);
  const int transpose=barValue(p,p.song[batchSong][batchTrack],batchBar,true);
  EvolveGroup hits;
  hits.prepare(p,batchPhrase,draft,transpose,&batch.projectKey,batchTrack);
  const auto& plan=hits.pitch;
  if (plan.blocked && plan.together) return "No common shift";
  if (plan.blocked==hits.pitchCount) return "No target in range";
  if (plan.blocked) return number("%d out of range",plan.blocked);
  if (plan.relative==hits.pitchCount) return "Relative (no root)";
  if (plan.relative) return number("%d without root",plan.relative);
  return "In scale";
}
static unsigned pitchBit(const EvolveKey& key,int note) {
  return 1u<<((note+12-key.root)%12);
}
static const char* pitchKeyText(int id,int c) {
  using E=EvolvePanel;
  static char buf[64];
  const auto key=batch.selectedKey();
  if (id==E::PitchKey || id==E::KeyBack) {
    if (editingScale()) {
      if (id==E::KeyBack) return "< Scale";
      if (!key.scale) return "Choose key and scale >";
      if (batch.scaleRelative) snprintf(buf,sizeof(buf),"Intervals  %s  >",pitchScale(key.scale));
      else snprintf(buf,sizeof(buf),"%s  %s %s  >",batch.localKey ? "Phrase":"Project",pitchNote(key.root),pitchScale(key.scale));
      return buf;
    }
    if (id==E::PitchKey && !batch.pitchMode) return "Classic   Free  >";
    const char* label=id==E::KeyBack ? "< Pitch   Root":batch.localKey ? "Phrase":"Project Key";
    if (id==E::PitchKey && !key.scale) return batch.localKey ? "Phrase   Free  >":"Project Key   Free  >";
    snprintf(buf,sizeof(buf),"%s  %s %s%s",label,pitchNote(key.root),pitchScale(key.scale),
             id==E::PitchKey ? "  >":"");
    return buf;
  }
  if (id==E::KeyScope) return c ? "This Phrase":"Project Key";
  if (id==E::Inherit) {
    if (!batch.localKey) return "Shared by linked phrases";
    const auto global=batch.projectKey;
    snprintf(buf,sizeof(buf),"Inherit   %s %s",global.scale ? pitchNote(global.root):"",pitchScale(global.scale));
    return buf;
  }
  if (id==E::SourceKey) {
    const int slot=pitchSourceSlot();
    const auto value=pitchSource(slot);
    if (!value.data.key) return "";
    const auto k=source::keyOf(value.data.key);
    snprintf(buf,sizeof(buf),"Use I%02d %s%s %s in Ph",slot,value.saved ? "":"~",pitchNote(k.root),pitchScale(k.scale));
    return buf;
  }
  if (id==E::CopiedKey) {
    const auto& clip=music::copiedKey;
    snprintf(buf,sizeof(buf),"Paste %02d %s %s to Ph",clip.slot,pitchNote(clip.key.root),pitchScale(clip.key.scale));
    return buf;
  }
  if (id==E::KeyHint) return pitchHint();
  if (id==E::CustomLabel) return "Allowed notes";
  if (id>=E::ScalesA && id<=E::ScalesC) return pitchScale(3*(id-E::ScalesA)+c);
  return pitchNote(c+6*(id==E::RootB || id==E::CustomB));
}
static bool pitchKeyFocus(int id,int c) {
  using E=EvolvePanel;
  const auto key=batch.selectedKey();
  if (id==E::PitchPattern) return batch.pitchMode==c+1;
  if (id==E::PitchPattern2) return batch.pitchMode==(c+4)%6;
  if (id==E::KeyScope) return c==int(batch.localKey);
  if (id==E::RootA || id==E::RootB) return key.root==6*(id-E::RootA)+c;
  if (id==E::CustomA || id==E::CustomB) return key.mask&pitchBit(key,6*(id-E::CustomA)+c);
  return id>=E::ScalesA && id<=E::ScalesC && key.scale==3*(id-E::ScalesA)+c;
}
static void pitchKeyTap(int id,int c) {
  using E=EvolvePanel;
  if (id==E::PitchKey || id==E::KeyBack) { evolvePanel.keyOpen=id==E::PitchKey; return; }
  if (id==E::SourceKey) {
    const auto value=pitchSource(pitchSourceSlot());
    if (!value.data.key) return;
    batch.setScope(true);
    batch.phraseKey=source::keyOf(value.data.key);
  } else if (id==E::CopiedKey) {
    if (!music::copiedKey.available(chipnomadState->project)) {
      screenMessage(MESSAGE_TIME,"Sample changed");
      return;
    }
    batch.setScope(true);
    batch.phraseKey=music::copiedKey.key;
  } else if (id==E::PitchPattern || id==E::PitchPattern2) {
    batch.pitchMode=id==E::PitchPattern ? c+1:(c+4)%6;
    if (!batch.pitchMode && !batch.scaling()) {
      batch.localKey=false;
      batch.projectKey=chipnomadState->project.grooveSettings.pitchKey;
    }
  } else if (id==E::KeyScope || (id==E::Inherit && batch.localKey)) {
    batch.setScope(id==E::KeyScope && c);
  } else {
    auto& key=batch.selectedKey();
    if (id==E::RootA || id==E::RootB) key.root=6*(id-E::RootA)+c;
    else if (id>=E::ScalesA && id<=E::ScalesC) {
      const auto next=3*(id-E::ScalesA)+c;
      if (next==EvolveKey::Custom && key.scale!=EvolveKey::Custom) key.mask=key.scale ? key.degrees():1;
      if (next!=EvolveKey::Custom) key.mask=0;
      key.scale=uint8_t(next);
    } else if (id==E::CustomA || id==E::CustomB) {
      const auto toggled=key.mask^pitchBit(key,6*(id-E::CustomA)+c);
      if (!toggled) { screenMessage(MESSAGE_TIME,"Keep at least one note"); return; }
      key.mask=uint16_t(toggled);
    } else return;
    if (!batch.pitchMode && !editingScale()) batch.pitchMode=EvolveSettings::Turn;
  }
  batch.evolveBypass=false;
  rhythmDirty=true;
}
