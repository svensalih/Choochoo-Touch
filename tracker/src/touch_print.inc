// Print is a temporary Evolve page. No project mutation until the user
// accepts a complete take and its change in Chain duration.
static bool printSourceMatches() {
  const auto& p=chipnomadState->project;
  return validBatch() && batchSong==*pSongRow && batchBar==*pChainRow &&
         barValue(p,p.song[batchSong][batchTrack],batchBar)==batchPhrase;
}
static const char* printLabel(int id,int c) {
  using E=EvolvePanel;
  const auto& v=evolvePanel;
  static char text[80];
  switch (id) {
    case E::Print: return "Print to Phrase";
    case E::PrintBack: return "< Evolve";
    case E::PrintHeader: return "Print to Phrase";
    case E::PrintSource:
      snprintf(text,sizeof(text),"T%d  Phrase %d  Copy",batchTrack+1,batchPhrase);
      return text;
    case E::PrintStatus:
      if (!v.printBars) return "Choose bars to capture";
      if (v.printStatus==PhrasePrint::Waiting) return "Waiting for bar";
      if (v.printStatus==PhrasePrint::Ready) return "Copy - Evolve off";
      if (v.printStatus==PhrasePrint::Changed) return "Loop the same phrase";
      if (v.printStatus<0) return "Stopped - No changes";
      snprintf(text,sizeof(text),"Step %d of %d",v.printStatus,16*v.printBars);
      return text;
    case E::PrintBars: return !c ? "1 Bar":c==1 ? "2 Bars":c==2 ? "4 Bars":"8 Bars";
    case E::PrintLength:
      snprintf(text,sizeof(text),"Row %d   %d > %d steps",batchBar+1,
               chipnomadState->project.phrases[batchPhrase].steps(),v.printBars*16);
      return text;
    case E::PrintUse: return "Use new Phrase";
    case E::PrintStop: return "Cancel";
    default: return "";
  }
}

// Wait until the rhythm preview has been submitted. An idle transport
// can loop this particular Chain row without walking into the next phrase.
static void printTick() {
  auto& v=evolvePanel;
  if (!v.printing || !v.printBars || !batchOpen || !evolveMenu) return;
  auto* capture=chipnomadPhrasePrint(chipnomadState);
  if (!capture || !printSourceMatches()) { cancelBatch(); return; }
  if (!v.printArmed) {
    auto& p=chipnomadState->project;
    const int shift=barValue(p,p.song[batchSong][batchTrack],batchBar,true);
    if (!capture->request(batchTrack,batchPhrase,shift,v.printBars)) {
      closePrint(); layoutEvolve(); screenMessage(MESSAGE_TIME,"Print busy"); return;
    }
    v.printArmed=true;
    if (!chipnomadGetPlaybackStatus(chipnomadState)->transportPlaying) {
      v.printStarted=chipnomadQueuePlaybackStartPhrase(chipnomadState,batchTrack,batchSong,batchBar,1);
      if (!v.printStarted) { closePrint(); layoutEvolve(); screenMessage(MESSAGE_TIME,"Cannot start"); return; }
    }
  }
  const int status=capture->status();
  if (status==v.printStatus || (status==PhrasePrint::Ready && capture->busy())) return;
  if (v.printStarted && !capture->busy()) {
    chipnomadQueuePlaybackStop(chipnomadState);
    v.printStarted=false;
  }
  v.printStatus=status;
  layoutEvolve();
  touchInvalidate();
}

static void printTap(int id,int c) {
  using E=EvolvePanel;
  auto& v=evolvePanel;
  if (id==E::PrintStop || id==E::PrintBack) { closePrint(); return; }
  if (!printSourceMatches()) { cancelBatch(); return; }
  if (id==E::Print) {
    if (!beatReady(true)) return;
    if (batch.startPlan.transient && !cutReady()) { screenMessage(MESSAGE_TIME,"Analysing sample"); return; }
    if (batch.scaling() && !batch.scalePlan.count) { screenMessage(MESSAGE_TIME,scaleHint()); return; }
    auto& p=chipnomadState->project;
    const auto& ph=p.phrases[batchPhrase];
    for (int i=0;i<ph.steps();++i) {
      const auto& row=ph.rows[i];
      if (row.note==EMPTY_VALUE_8 && row.instrument==EMPTY_VALUE_8 && row.volume==EMPTY_VALUE_16 &&
          std::all_of(row.fx,row.fx+3,[](auto fx){return fx.command==FX_ID_EMPTY;})) continue;
      auto hit=row;
      hit.dynamics.rest=false;
      if (!evolveVelocityEligible(p,hit) && !evolvePitchEligible(p,hit)) {
        screenMessage(MESSAGE_TIME,"Use clean sample hits"); return;
      }
    }
    v.printing=true;
    v.printBars=0;
    v.printStatus=PhrasePrint::Waiting;
  } else if (id==E::PrintBars && !v.printBars) {
    v.printBars=1<<c;
    rhythmDirty=true;
  } else if (id==E::PrintUse && v.printStatus==PhrasePrint::Ready) {
    Phrase copy;
    auto* take=chipnomadPhrasePrint(chipnomadState);
    if (!take || !take->read(copy) || copy.steps()!=16*v.printBars) return;
    auto& p=chipnomadState->project;
    const auto result=makeUnique(p,batchSong,batchTrack,batchBar,&copy,"Print to Phrase");
    if (result!=UniqueResult::changed) {
      screenMessage(MESSAGE_TIME,result==UniqueResult::noChain ? "No free chain":
        result==UniqueResult::noPhrase ? "No free phrase":"Cannot save copy");
      return;
    }
    closePrint();
    batchOpen=rhythmDirty=evolveMenu=false;
    batch.mask=0;
    tools=Dock::closed;
    showSavedPhrase(batchPhrase);
  }
}
