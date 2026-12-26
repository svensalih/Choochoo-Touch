#include "touch_volume_scale.h"
// The same full-width text rows are used for empty and occupied slots.
static const char* typeText(const SelectionItem* item) {
  if (!item) return "";
  if (item->label) return caption(item->label);
  return caption(getInstrumentDefinition(InstrumentType(item->value))->uiName);
}

static bool deleting,referenced;
void chooseType() {
  deleting=false;
  silence();
  detailed=nullptr;
  touchRefreshTypes();
  pickerSlot=cInstrument;
  category=-1;
  pendingType=-1;
  typeTop=0;
  touchInvalidate();
}

static void confirmDelete() {
  if (chipnomadState->project.instruments[cInstrument].type==InstrumentType::none) return;
  chooseType();
  referenced=touchSoundReferenced(cInstrument);
  deleting=true;
}

static const char* typeRow(int r) {
  if (deleting) {
    auto& sound=chipnomadState->project.instruments[pickerSlot];
    if (r==1) return number("Delete instrument %02d?",pickerSlot);
    if (r==2) return caption(sound.name[0] ? sound.name:getInstrumentDefinition(sound.type)->uiName);
    if (r==4) return referenced ? "Used by a phrase or layer":"Clear this project slot?";
    if (r==5) return "Notes keep the slot number";
    if (r==6) return "Original file stays on disk";
    if (r==8) return "Cancel";
    if (r==10) return "Delete instrument";
    return "";
  }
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
  if (deleting) {
    if (r!=8 && r!=10) return;
    bool erase=r==10 && pickerSlot==cInstrument;
    deleting=false;
    pickerSlot=-1;
    if (erase) {
      touchSelectType(int(InstrumentType::none));
      screenApplyPending();
    }
    return;
  }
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
  if (r==1) {
    if (!c) return instrumentTop ? "<":"";
    if (c==2) return instrumentTop+7<PROJECT_MAX_INSTRUMENTS ? ">":"";
    if (instrumentReturn.row>=0) return number("2x to step %02d",instrumentReturn.row+1);
    snprintf(line,sizeof(line),"Instruments %02d - %02d",instrumentTop,instrumentTop+6);
    return line;
  }
  if (r==2) {
    if (c==1 && inst.type==InstrumentType::Sample) {
      const auto key=inst.chip.sample.rootMidi;
      if (!key) return "Root Note";
      snprintf(line,sizeof(line),"Root %s%d",root::name(key),int(key)/12-1);
      return line;
    }
    if (musicRow && c==2) return sampleMusicLabel(true);
    if (c) return inst.type==InstrumentType::none ? "":"Delete";
    snprintf(line,sizeof(line),"%02d  %.12s",cInstrument,
      inst.type==InstrumentType::none ? "Type":getInstrumentDefinition(inst.type)->uiName);
    return caption(line);
  }
  if (r<=9) {
    int index=instrumentTop+r-3;
    auto& slot=p.instruments[index];
    const char* name=slot.type==InstrumentType::none ? "Load sound":
      slot.name[0] ? slot.name:getInstrumentDefinition(slot.type)->uiName;
    snprintf(line,sizeof(line),"%c %02d    %.24s",index==cInstrument ? '>':' ',index,name);
    return caption(line);
  }
  if (r==14) return !c ? (inst.type==InstrumentType::none?"":"Sound"):selected(30) ? "Stop":"Play";
  if (inst.type==InstrumentType::none) return r==10 ? "Empty   Hold REC  2x Type":"";
  if (r==10) return number("Volume    %d",volumeShown(inst.volume));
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
  if (r==14 && !c) { openSound(); return; }
  if (r==13 && c==1) previewDirty=audition;
  bool wasListening=audition;
  if (r!=13 || c!=1) silence();
  if (r==1) { if (c!=1) scroll(c ? 7:-7); return; }
  if (r==2) {
    if (c==1 && p.instruments[cInstrument].type==InstrumentType::Sample) openRoot();
    else if (musicRow && c==2) openSampleMusic();
    else if (c) confirmDelete();
    else chooseType();
    return;
  }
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
  if (r==14) transport(selected(30) ? 1:0);
}
