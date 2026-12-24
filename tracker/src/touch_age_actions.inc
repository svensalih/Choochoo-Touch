// The first wear line is the Print target. Keep the selected track stable
// while different chops on other tracks retrigger.
static int ageTrack=-1,ageChop=0;
static AgeTarget ageTarget(int rank) {
  const auto& inst=chipnomadState->project.instruments[cInstrument];
  const int track=ageTrack<0 ? *pSongTrack:ageTrack;
  return findAgeTarget(inst,cInstrument,*chipnomadGetPlaybackStatus(chipnomadState),track,ageChop,rank);
}

static const char* ageReading(int row) {
  const auto hit=ageTarget(row);
  if (hit.track<0) {
    if (!row) return selected(30) ? "Waiting for a hit":"Press Play to hear";
    const auto& inst=chipnomadState->project.instruments[cInstrument];
    const auto& s=inst.chip.sample;
    if (inst.ageFreeze.active(s)) return "Wear frozen";
    if (s.age.timed) return s.age.back ? "Wear cycles with time":"Holds at full wear";
    return s.age.recovery==9 ? "Each hit adds wear":"Wear fades between hits";
  }
  static char line[2][48];
  hit.format(line[row],sizeof(line[row]),!row);
  return line[row];
}

static void ageSelect(int row) {
  const auto hit=ageTarget(row);
  if (hit.track<0) return;
  auto& inst=chipnomadState->project.instruments[cInstrument];
  ageTrack=hit.track;
  ageChop=row ? 0:nextHeldChop(inst,hit);
  if (!row && !ageChop && hit.chop) screenMessage(MESSAGE_TIME,"Freeze to select chops");
  touchInvalidate();
}

static int printSlot() {
  for (int i=0;i<PROJECT_MAX_INSTRUMENTS;i++) {
    if (chipnomadState->project.instruments[i].type==InstrumentType::none && !touchSoundReferenced(i))
      return i;
  }
  return -1;
}

static std::future<std::unique_ptr<AgePrint>> printing;
static void printAge() {
  if (printing.valid()) return;
  if (recording()) { screenMessage(MESSAGE_TIME,"Finish recording first"); return; }
  if (printSlot()<0) { screenMessage(MESSAGE_TIME_ERROR,"No unused instrument"); return; }
  char root[PATH_LENGTH+1];
  if (fileGetDefaultDirectory(root,sizeof(root))) {
    screenMessage(MESSAGE_TIME_ERROR,"Check storage"); return;
  }
  try {
    auto task=std::make_unique<AgePrint>();
    task->source=cInstrument;
    task->session=ageSession;
    auto& s=chipnomadState->project.instruments[cInstrument].chip.sample;
    if (auto* problem=task->prepare(s,ageTarget(0))) {
      screenMessage(MESSAGE_TIME_ERROR,"%s",problem); return;
    }
    printing=std::async(std::launch::async,[task=std::move(task),base=std::string(root)]() mutable {
      const auto dir=base+"/samples/Recordings";
      if (fileCreateDirectoryRecursive(dir.c_str()) || !task->write(base.c_str())) return std::unique_ptr<AgePrint>{};
      return std::move(task);
    });
    screenMessage(MESSAGE_TIME,"Printing...");
    touchInvalidate();
  } catch (...) { screenMessage(MESSAGE_TIME_ERROR,"Cannot start Print"); }
}

static void pollPrint() {
  if (!printing.valid() || printing.wait_for(std::chrono::seconds(0))!=std::future_status::ready) return;
  std::unique_ptr<AgePrint> task;
  try { task=printing.get(); } catch (...) {}
  touchInvalidate();
  if (!task) { screenMessage(MESSAGE_TIME_ERROR,"Print failed - check storage"); return; }
  if (!chipnomadState || task->session!=ageSession) {
    std::remove(task->path);
    return;
  }
  const auto& source=chipnomadState->project.instruments[task->source];
  const int slot=printSlot();
  if (source.type!=InstrumentType::Sample || source.chip.sample.data!=task->identity ||
      SampleAgeFreeze::identify(source.chip.sample)!=task->layout || slot<0 || recording()) {
    std::remove(task->path);
    screenMessage(MESSAGE_TIME_ERROR,"Print cancelled - check slots");
    return;
  }
  EditHistoryScope edit("Print Age");
  if (!editHistoryCaptureInstrument(slot) || !task->install(chipnomadState->project.instruments[slot])) {
    std::remove(task->path);
    screenMessage(MESSAGE_TIME_ERROR,"Cannot create instrument");
    return;
  }
  projectModified=1;
  appPublishProjectEdit();
  screenMessage(MESSAGE_TIME,"Printed to Instr %02d",slot);
}

static void ageAction(int col) {
  if (col==2) { printAge(); return; }
  auto& inst=chipnomadState->project.instruments[cInstrument];
  if (inst.type!=InstrumentType::Sample || !inst.chip.sample.age.amount) {
    screenMessage(MESSAGE_TIME,"Drag Age to start"); return;
  }
  auto& hold=inst.ageFreeze;
  const bool frozen=hold.active(inst.chip.sample);
  SampleAgeFreeze captured{};
  if (!frozen) {
    audioLock();
    const bool ready=chipnomadCaptureAge(chipnomadState,cInstrument,captured);
    audioUnlock();
    if (!ready) { screenMessage(MESSAGE_TIME,"Play the instrument first"); return; }
  }
  const bool reset=col==1;
  if (!applyAgeHold(inst,cInstrument,reset,captured)) return;
  ageChop=0;
  projectModified=1;
  appPublishProjectEdit();
  touchInvalidate();
  screenMessage(MESSAGE_TIME,reset ? "Age reset - Undo to restore":frozen ? "Age moving":"Age frozen");
}
