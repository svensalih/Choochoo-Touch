// The same full-width text rows are used for empty and occupied slots.
static const char* typeText(const SelectionItem* item) {
  if (!item) return "";
  if (item->label) return caption(item->label);
  return caption(getInstrumentDefinition(InstrumentType(item->value))->uiName);
}

void chooseType() {
  silence();
  detailed=nullptr;
  touchRefreshTypes();
  pickerSlot=cInstrument;
  category=-1;
  pendingType=-1;
  typeTop=0;
  touchInvalidate();
}

static const char* typeRow(int r) {
  if (!r) return category<0 ? "< Instruments":pendingType>=0 ? "< Sounds":"< Categories";
  if (r==1) return number("Instrument %02d",pickerSlot);
  if (r==2) return category<0 ? "Instrument type":typeText(touchTypeItem(-1,category));
  if (pendingType>=0) {
    if (r==4) return "Replace current sound with";
    if (r==5) return typeText(touchTypeItem(category,pendingType));
    if (r==7) return "Replace sound";
    if (r==8) return "Keep current sound";
    return "";
  }
  if (r==14) return "Cancel";
  if (r==13) return touchTypeItem(category,typeTop+10) ? "More sounds":"";
  if (r<=12) {
    auto item=touchTypeItem(category,typeTop+r-3);
    if (!item || (category<0 && !item->childCount)) return "";
    return typeText(item);
  }
  return "";
}

static void typeTap(int r) {
  if (pickerSlot!=cInstrument || r==14 || (pendingType>=0 && r==8)) {
    pickerSlot=-1;
    return;
  }
  if (!r) {
    if (pendingType>=0) pendingType=-1;
    else if (category>=0) { category=-1; typeTop=0; }
    else pickerSlot=-1;
    return;
  }
  if (r<=2) return;
  if (r==13) { typeTop+=10; return; }
  int index=typeTop+r-3;
  if (pendingType>=0) {
    if (r!=7) return;
    index=pendingType;
  }
  const auto* item=touchTypeItem(category,index);
  if (!item) return;
  if (category<0) { category=index; typeTop=0; return; }
  auto type=chipnomadState->project.instruments[cInstrument].type;
  if (item->value==touchCurrentType()) { pickerSlot=-1; return; }
  if (type!=InstrumentType::none && pendingType<0) { pendingType=index; return; }
  pickerSlot=-1;
  touchSelectType(item->value);
  screenApplyPending();
  if (chipnomadState->project.instruments[cInstrument].type==InstrumentType::Sample)
    screenSetup(&screenSampleSettings,cInstrument);
}

static const char* instrumentRow(int r,int c) {
  auto& p=chipnomadState->project;
  auto& inst=p.instruments[cInstrument];
  static char line[80];
  if (!r) return c==0 ? "Song":c==1 ? "Chain":"Phrase";
  if (r==1) {
    if (!c) return instrumentTop ? "<":"";
    if (c==2) return instrumentTop+7<PROJECT_MAX_INSTRUMENTS ? ">":"";
    snprintf(line,sizeof(line),"Instruments %02d - %02d",instrumentTop,instrumentTop+6);
    return line;
  }
  if (r==2) {
    snprintf(line,sizeof(line),"%02d   Type    %.30s",cInstrument,
      inst.type==InstrumentType::none ? "-----":getInstrumentDefinition(inst.type)->uiName);
    return caption(line);
  }
  if (r<=9) {
    int index=instrumentTop+r-3;
    auto& slot=p.instruments[index];
    const char* name=slot.type==InstrumentType::none ? "-----":
      slot.name[0] ? slot.name:getInstrumentDefinition(slot.type)->uiName;
    snprintf(line,sizeof(line),"%c %02d    %.24s",index==cInstrument ? '>':' ',index,name);
    return caption(line);
  }
  if (r==14) return !c ? "Pool":c==1 ? "Parameters":selected(30) ? "Stop":"Play";
  if (inst.type==InstrumentType::none) return r==10 ? "Tap WAV  Hold Line In  2x Type":"";
  if (r==10) return number("Volume    %d",inst.volume);
  if (r==11 && inst.type==InstrumentType::Sample) return number("Pitch    %+d st",inst.chip.sample.pitch);
  if (r==12 && touchFilter()) return number("Cutoff    %d Hz",int(touchFilter()->filterCutoffHz));
  if (r==13) {
    if (!c) return audition ? "Stop preview":"Preview";
    if (c==1) return touchFilter() ? (touchFilter()->filterEnabled ? "Filter on":"Filter off"):"";
    return inst.type==InstrumentType::Sample ? "Sample":"";
  }
  return "";
}

static void instrumentTap(int r,int c) {
  auto& p=chipnomadState->project;
  bool wasListening=audition;
  silence();
  if (!r) { switchLevel(Page::instruments,c); return; }
  if (r==1) { if (c!=1) scroll(c ? 7:-7); return; }
  if (r==2) { chooseType(); return; }
  if (r<=9) {
    cInstrument=instrumentTop+r-3;
    screenSetup(&screenInstrument,cInstrument);
    screenApplyPending();
    if (p.instruments[cInstrument].type==InstrumentType::none) chooseType();
    else listen();
    return;
  }
  if (r==13) {
    if (!c) { if (!wasListening) listen(); }
    else if (c==2) screenSetup(&screenSampleSettings,cInstrument);
    else if (auto* post=touchFilter()) {
      if (!post->filterCharacter) post->filterCharacter=1;
      post->filterEnabled=!post->filterEnabled;
      projectModified=1;
      appPublishProjectEdit();
    }
  }
  if (r==14) {
    if (!c) press(17);
    else if (c==1) { extraControls=false; detailed=currentScreen; currentScreen->fullRedraw(); }
    else transport(selected(30) ? 1:0);
  }
}
