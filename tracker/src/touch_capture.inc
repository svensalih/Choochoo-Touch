// Kept on the SDL thread. Only blank slots may be filled by these gestures.
static int heldSlot=-1,returnRow=-1,returnPhrase=-1,importTarget=-1;
static Page captureOrigin=Page::detail;
static Page importOrigin=Page::detail;
static void assignSlot();

int cableTarget(int id) {
  if (id<100 || (id-100)%8!=0) return -1;
  int row=(id-100)/8,slot=-1;
  auto v=page();
  if (v==Page::sampler && row==14 && !chopOpen && !recording() && touchInputTrack()<0 &&
      !chipnomadState->project.instruments[cInstrument].chip.sample.frameCount) return cInstrument;
  if (v==Page::instruments && row>=3 && row<=9) slot=instrumentTop+row-3;
  if (v==Page::slots && row>=3 && row<=12) slot=slotTop+row-3;
  return slot>=0 && slot<PROJECT_MAX_INSTRUMENTS &&
    chipnomadState->project.instruments[slot].type==InstrumentType::none ? slot:-1;
}

static bool prepareBlank(int target) {
  if (target<0 || target>=PROJECT_MAX_INSTRUMENTS || recording()) return false;
  auto v=page();
  returnRow=-1;
  captureOrigin=v;
  if (v!=Page::sampler) sampleReturn.row=-1;
  if (v==Page::sampler) return target==cInstrument &&
    !chipnomadState->project.instruments[target].chip.sample.frameCount;
  if ((v!=Page::slots && v!=Page::instruments) ||
      chipnomadState->project.instruments[target].type!=InstrumentType::none) return false;
  if (v==Page::slots) { returnRow=slotRow; returnPhrase=slotPhrase; slotRow=-1; }
  if (v==Page::instruments && instrumentReturn.row>=0) {
    slotDestination=instrumentReturn;
    slotPrevious=cInstrument;
    returnRow=instrumentReturn.row;
    returnPhrase=instrumentReturn.phrase;
    stepTop=instrumentReturn.top;
    instrumentReturn.row=-1;
  }
  cInstrument=target;
  touchCreateSampler();
  screenApplyPending();
  return page()==Page::sampler && cInstrument==target;
}

static void returnTake() {
  int row=returnRow;
  returnRow=-1;
  if (!chipnomadState->project.instruments[cInstrument].chip.sample.frameCount) return;
  if (row<0) {
    if (captureOrigin==Page::instruments) {
      screenSetup(&screenInstrument,cInstrument);
      screenApplyPending();
    }
    return;
  }
  screenSetup(&screenPhrase,-2);
  screenApplyPending();
  if (currentScreen!=&screenPhrase || touchPhraseIndex()!=returnPhrase) return;
  slotRow=row;
  assignSlot();
}

static void abandonBlank(int target) {
  // A failed start must not consume a newly created slot or erase an
  // existing sample. The sampler tab may have owned an empty slot already.
  auto& sound=chipnomadState->project.instruments[target];
  if (captureOrigin==Page::sampler || cInstrument!=target ||
      sound.type!=InstrumentType::Sample || sound.chip.sample.frameCount) return;
  touchSelectType(int(InstrumentType::none));
  screenApplyPending();
  if (returnRow>=0) {
    screenSetup(&screenPhrase,-2);
    screenApplyPending();
    if (currentScreen==&screenPhrase &&
        slotDestination.matches(*pSongTrack,*pSongRow,*pChainRow,touchPhraseIndex())) {
      stepTop=slotDestination.top;
      stepField=slotDestination.fromNote ? 0:1;
      touchSelectStep(returnRow,stepField);
      cInstrument=slotPrevious;
    }
  } else if (captureOrigin==Page::instruments) {
    screenSetup(&screenInstrument,target);
    screenApplyPending();
  }
  returnRow=-1;
}

void startCable(int target) {
  silence();
  touchInvalidate();
  if (heldSlot>=0 || !touchArmCable()) return;
  const bool prepared=prepareBlank(target);
  if (!prepared || !touchStartCable(true)) {
    audioInputManager.disarmAll();
    if (prepared) abandonBlank(target);
    returnRow=-1;
    return;
  }
  heldSlot=target;
}

void releaseQuickTake() {
  if (appSettings.quickStop==2) finishCable();
}

void finishCable() {
  if (heldSlot<0) return;
  int target=heldSlot;
  heldSlot=-1;
  if (currentScreen==&screenSampleSettings && cInstrument==target) {
    touchFinishExternal();
    audioInputManager.disarmAll();
    if (captureOrigin!=Page::sampler &&
        !chipnomadState->project.instruments[target].chip.sample.frameCount) {
      abandonBlank(target);
    } else returnTake();
  }
  touchInvalidate();
}

// The Android picker can finish long after the initiating tap. Reject stale
// destinations even if a different song is showing the same numbered slot.
static InstrumentReturn importStep;
static uint64_t importRevision;
static int importInstrument;
static bool importStillCurrent() {
  if (page()!=importOrigin || importRevision!=uint64_t(editHistoryRevision())) return false;
  if (importOrigin==Page::sound || importOrigin==Page::sampler)
    return cInstrument==importInstrument;
  const auto& now=importOrigin==Page::slots ? slotDestination:instrumentReturn;
  if (importStep.row<0) return importOrigin==Page::instruments && now.row<0;
  return importStep.row==now.row && importStep.fromNote==now.fromNote &&
    importStep.matches(*pSongTrack,*pSongRow,*pChainRow,now.phrase) &&
    now.matches(*pSongTrack,*pSongRow,*pChainRow,importStep.phrase);
}

void importSlot(int target) {
  importTarget=target;
  importOrigin=page();
  importStep=importOrigin==Page::slots ? slotDestination:instrumentReturn;
  importRevision=editHistoryRevision();
  importInstrument=cInstrument;
  fileImportDocument("*/*","touch-wav");
}

void markSong(int id) {
  if (id>=100 && (id-100)%8==0) {
    openSongRows((id-100)/8);
    return;
  }
  if (songNameTarget(Page::song,tools,id)) {
    int t=songTrack(bank,(id-100)%8);
    auto& p=chipnomadState->project;
    if (t>=0 && t<p.tracksCount) {
      trackNameEdit={t,editHistoryRevision()};
      androidStorage(13,p.trackNames[t]);
    }
    return;
  }
  int row=songTop+(id-100)/8-3,track=bank+(id-100)%8-1;
  auto& p=chipnomadState->project;
  if (row<0 || row>=PROJECT_MAX_LENGTH || track<0 || track>=p.tracksCount) return;
  trackerTap(Page::song,(id-100)/8,(id-100)%8);
  tools=Dock::chains;
  touchInvalidate();
}
