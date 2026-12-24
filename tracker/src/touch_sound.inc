#include "touch_volume_scale.h"
// The instrument list owns selection. This view only edits the selected slot.
static AgeDrag ageDrag;
static constexpr const char* ageNames[]={"Soft","Warm","Digital","Unstable"};
// Preserve the original file code 6 for eight bars.
static constexpr uint8_t stretchCodes[]={1,2,3,4,5,7,6};
static const char* const stretchNames[]={"1 beat","2 beats","1 bar","2 bars","4 bars","6 bars","8 bars"};
static int stretchIndex(uint8_t code) {
  for (int i=0;i<7;i++) if (stretchCodes[i]==code) return i;
  return 2;
}
static int soundSlot=-1, soundRow=3;

static void openSound() {
  soundSlot=cInstrument;
  ageTrack=-1; ageChop=0;
  ageDrag={};
  soundGroup=SoundGroup::basic;
  soundRow=3;
}

struct SoundValue {
  const char* label=nullptr;
  int value=0, low=0, high=255;
};

static SoundValue soundValue(int row) {
  auto& inst=chipnomadState->project.instruments[cInstrument];
  auto* post=touchFilter();
  if (soundGroup==SoundGroup::age && inst.type==InstrumentType::Sample) {
    const auto& age=inst.chip.sample.age;
    if (row==5) return {"Age",age.amount,0,100};
    if (row==6 && age.timed) return {"Duration",age.duration,0,8};
    if (row==6) return {"Recovery",age.recovery,0,9};
    if (row==7 && age.timed) return {"Recovery",age.back,0,9};
  } else if (soundGroup==SoundGroup::stretch && inst.type==InstrumentType::Sample) {
    auto& s=inst.chip.sample;
    if (row==3 && !s.stretchMode) return {"Speed",s.speedPercent,1,500};
    if (row==5 && s.stretchMode && !s.slice) return {"Length",stretchIndex(s.stretchMode),0,6};
  } else if (soundGroup==SoundGroup::envelope && post) {
    switch (row) {
      case 3: return {"Attack",post->attack};
      case 4: return {"Decay",post->decay};
      case 5: return {"Sustain",post->sustain};
      case 6: return {"Release",post->release};
      case 7: return {"Shape",post->envelopeShape};
    }
  } else if (soundGroup==SoundGroup::filter && post) {
    if (row==6 && post->filterCharacter>=5) return {"Color",post->filterColor};
    if (row==7) return {"Cutoff",post->filterCutoffHz,FILTER_CUTOFF_MIN_HZ,FILTER_CUTOFF_MAX_HZ};
    if (row==8) return {"Resonance",post->filterResonance};
  } else if (soundGroup==SoundGroup::basic) {
    if (row==3) return {"Volume",volumeShown(inst.volume),0,127};
    if (row==4) return {"Pan",inst.pan};
    if (inst.type==InstrumentType::Sample) {
      auto& s=inst.chip.sample;
      if (row==5) return {"Pitch",s.pitch,-48,48};
      if (row==6) return {"Fine tune",s.fineTune,-99,99};
      if (row==7) return {"Start",s.start,0,std::max(0,s.end-1)};
      if (row==8) return {"End",s.end,std::min(255,s.start+1),255};
    }
  }
  return {};
}

static const char* soundText(int r,int c) {
  auto& inst=chipnomadState->project.instruments[cInstrument];
  bool sample=inst.type==InstrumentType::Sample;
  auto* post=touchFilter();
  static char text[64];
  if (r==1) {
    snprintf(text,sizeof(text),"< Instr %02d   %.15s",cInstrument,
      inst.name[0]?inst.name:getInstrumentDefinition(inst.type)->uiName);
    return caption(text);
  }
  if (soundGroup==SoundGroup::replace) {
    if (r==3) return "Change WAV for all notes?";
    if (r==5) return "Choose WAV";
    if (r==6) return "Cancel";
    return "";
  }
  if (r==2) {
    if (soundGroup==SoundGroup::age && c) return c==1 ? "Hits":"Time";
    if (soundGroup!=SoundGroup::basic) return "< Basic";
    if (!sample) return "Instrument type";
    const char* path=inst.chip.sample.path;
    const char* slash=strrchr(path,'/');
    snprintf(text,sizeof(text),"WAV   %.23s",*path?(slash?slash+1:path):"Choose file");
    return caption(text);
  }
  if (r==10 && c==1) {
    if (!sample) return "";
    if (soundGroup==SoundGroup::stretch) return "- Stretch";
    auto& s=inst.chip.sample;
    if (s.stretchMode) return "+ Stretch Sync";
    return s.speedPercent==100?"+ Stretch":number("Stretch %d%%",s.speedPercent);
  }
  if (r==10) return !post?"":soundGroup==SoundGroup::envelope?"- Envelope":"+ Envelope";
  if (r==11 && c) {
    if (!sample) return "";
    const auto& a=inst.chip.sample.age;
    if (soundGroup==SoundGroup::age) return "- Age";
    if (!a.amount) return "+ Age";
    return a.bypass ? "Age  Off":number("Age  %d%%",a.amount);
  }
  if (r==11) return !post?"":soundGroup==SoundGroup::filter?"- Filter":
    post->filterEnabled?"+ Filter   On":"+ Filter   Off";
  if (r==12 && !(sample && soundGroup==SoundGroup::age && inst.chip.sample.age.timed))
    return number("Table   %02d  >",cInstrument);
  if (sample && soundGroup==SoundGroup::age) {
    const auto& a=inst.chip.sample.age;
    const int type=ageTypeAt(r,c);
    if (type>=0) {
      int level=inst.chip.sample.ageMix.level[type];
      if (level>0) snprintf(text,sizeof(text),"%s %d%%",ageNames[type],level);
      else snprintf(text,sizeof(text),"%s Off",ageNames[type]);
      return text;
    }
    if (r==5) return a.amount ? number("Age   %d %%",a.amount):"Age   Off";
    if (r==6 && a.timed) return !a.duration ? "Duration   1 Bar":number("Duration   %d Bars",1<<a.duration);
    if (r==6 || (r==7 && a.timed)) {
      const int power=a.timed ? int(a.back)-1:int(a.recovery);
      if (power<0 || power>8) return "Recovery   Off";
      snprintf(text,sizeof(text),"Recovery %d %s to %s",1<<power,power ? "Bars":"Bar",
               a.timed ? "0%":"half");
      return text;
    }
    if (r==7 || r==12) return !a.amount ? "Drag Age to start":a.bypass ? "Bypassed - hear Age":"Bypass";
    if (r==13) {
      if (!c) return inst.ageFreeze.active(inst.chip.sample) ? "Unfreeze":"Freeze";
      return c==1 ? "Reset":printing.valid() ? "Printing":"Print";
    }
    if (r==14 && c==1) return selected(30) ? "Stop":"Play";
    if (r<10) return "";
  }
  if (r==14) return !c?"Undo":c==1?(audition?"Stop":"Preview"):"More";
  if (r==13 && soundGroup==SoundGroup::basic && soundRow==3) return "";
  if (r==13) {
    auto field=soundValue(soundRow);
    if (!field.label) return "";
    if (c==1 && soundGroup==SoundGroup::stretch)
      return soundRow==5?stretchNames[field.value]:number("%d%%",field.value);
    return !c?"-":c==2?"+":number("%d",field.value);
  }
  if (sample && soundGroup==SoundGroup::stretch) {
    auto& s=inst.chip.sample;
    if (r==3) return s.stretchMode?"Speed   Auto":number("Speed   %d%%",s.speedPercent);
    if (r==4) return s.slice?"Sync unavailable on slices":s.stretchMode?"Sync   On":"Sync   Off";
    if (r==5 && s.stretchMode && !s.slice) {
      snprintf(text,sizeof(text),"Length   %s",stretchNames[stretchIndex(s.stretchMode)]);
      return text;
    }
    if (r==6) return s.slice || (!s.stretchMode && !s.speedPercent)?"Quality   Granular":
      s.stretchMode?"Quality   Clean (Sync)":s.speedAlgorithm?"Quality   Clean":"Quality   Granular";
    if (r==8 && !s.stretchMode && s.speedPercent!=100) return "Reset speed to 100%";
    return "";
  }
  if (soundGroup==SoundGroup::filter && post) {
    static const char* styles[]={"Off","Clean","Classic","Aggro","Acid","Roar","Snarl","Snarl"};
    static const char* modes[]={"Low pass","Band pass","High pass"};
    if (r==9 && soundRow==7 && sample && (post->filterCharacter==1 || post->filterCharacter==2))
      return inst.chip.sample.ambrResonance ? "Response   AMBR" : "Response   Legacy";
    if (r==9 && soundRow==8 && sample) {
      if (!post->filterEnabled || !post->filterCharacter) return "Filter off";
      if (post->filterCutoffHz>=15000) return "Try a lower cutoff";
      return number("Emphasis near %d Hz",int(post->filterCutoffHz));
    }
    if (r==3) return post->filterEnabled?"Filter   On":"Filter   Off";
    if (r==4) return styles[std::min(7,int(post->filterCharacter))];
    if (r==5) return modes[post->filterMode%3];
    if (r==6 && post->filterCharacter<5) return post->filterSlope24dB?"Slope   24 dB":"Slope   12 dB";
  }
  if (sample && soundGroup==SoundGroup::basic && r==9) {
    static const char* modes[]={"Loop    Off","Loop    Forward","Loop    Crossfade","Loop    Ping pong","Loop    Ping pong fade"};
    return modes[inst.chip.sample.loopMode%5];
  }
  auto field=soundValue(r);
  if (!field.label) return "";
  int n=field.value;
  snprintf(text,sizeof(text),"%s    %d",field.label,n);
  if (soundGroup==SoundGroup::basic) {
    if (r==4) snprintf(text,sizeof(text),"Pan    %s",n==128?"Center":number(n<128?"L %d":"R %d",abs(n-128)));
    if (r==5 || r==6) snprintf(text,sizeof(text),"%s    %+d %s",field.label,n,r==5?"st":"cent");
    if (r==7 || r==8) {
      auto frames=inst.chip.sample.frameCount;
      if (frames) {
        auto pos=r==7?sampleFirst(inst.chip.sample):sampleLast(inst.chip.sample);
        snprintf(text,sizeof(text),"%s    %.2f%%",field.label,100.0*pos/frames);
      }
    }
  } else if (soundGroup==SoundGroup::filter && r==7) return number("Cutoff    %d Hz",n);
  else if (soundGroup==SoundGroup::envelope && sample && r<=6) {
    if (r==5) snprintf(text,sizeof(text),"Sustain    %.1f%%",100.0*n/255);
    else snprintf(text,sizeof(text),"%s    %.2f ms",field.label,5000.0*n*n/(255*255));
  }
  return text;
}

static void changeAgeType(int type,int level) {
  auto& inst=chipnomadState->project.instruments[cInstrument];
  if (inst.type!=InstrumentType::Sample || type<0 || type>=SampleAgeMix::Count) return;
  auto& current=inst.chip.sample.ageMix.level[type];
  // A tap toggles the remembered amount. Dragging to zero sets Off.
  int next=level<0 ? (current ? -current:100):std::min(level,100);
  if (next==current) return;
  EditHistoryScope edit("Age");
  if (!editHistoryCaptureModel(cInstrument)) return;
  current=int8_t(next);
  projectModified=1;
  appPublishProjectEdit();
  touchInvalidate();
}

static void changeSound(int r,int value) {
  auto& inst=chipnomadState->project.instruments[cInstrument];
  auto* post=touchFilter();
  auto field=soundValue(r);
  if (field.label) {
    value=std::clamp(value,field.low,field.high);
    if (value==field.value) return;
  }
  EditHistoryScope edit("Instrument");
  if (!editHistoryCaptureModel(cInstrument)) return;
  if (soundGroup==SoundGroup::age && inst.type==InstrumentType::Sample) {
    auto& a=inst.chip.sample.age;
    if (r==5) {
      a.amount=value;
      if (!value) inst.ageFreeze={};
      a.bypass=0;
    } else if (r==2) a.timed=value;
    else if (r==(a.timed ? 12:7) && a.amount) a.bypass=!a.bypass;
    else if (r==6 && a.timed) a.duration=value;
    else if (r==6) a.recovery=value;
    else if (r==7 && a.timed) a.back=value;
    else return;
  } else if (soundGroup==SoundGroup::basic) {
    if (r==3) inst.volume=volumeRaw(value);
    else if (r==4) inst.pan=value;
    else if (inst.type==InstrumentType::Sample) {
      auto& s=inst.chip.sample;
      if (r==5) s.pitch=value;
      if (r==6) s.fineTune=value;
      if (r==7 || r==8) s.trimFirst=s.trimLast=0;
      if (r==7) s.start=value;
      if (r==8) s.end=value;
      if (r==9) s.loopMode=(s.loopMode+1)%5;
      if ((r==7 || r==8) && (s.loopStart<s.start || s.loopStart>s.end)) s.loopStart=s.start;
    }
  } else if (soundGroup==SoundGroup::stretch && inst.type==InstrumentType::Sample) {
    auto& s=inst.chip.sample;
    if (r==3 && !s.stretchMode) s.speedPercent=value;
    else if (r==4 && !s.slice) {
      s.stretchMode=s.stretchMode?0:3;
      soundRow=s.stretchMode?5:3;
    } else if (r==5 && s.stretchMode && !s.slice) s.stretchMode=stretchCodes[value];
    else if (r==6 && !s.stretchMode && !s.slice && s.speedPercent) s.speedAlgorithm=!s.speedAlgorithm;
    else return;
  } else if (post && soundGroup==SoundGroup::envelope && r>=3 && r<=7) {
    uint8_t* fields[]={&post->attack,&post->decay,&post->sustain,&post->release,&post->envelopeShape};
    *fields[r-3]=value;
  } else if (post && soundGroup==SoundGroup::filter) {
    switch (r) {
      case 3:
        if (!post->filterCharacter) post->filterCharacter=1;
        post->filterEnabled=!post->filterEnabled;
        break;
      case 4:
        post->filterCharacter=post->filterCharacter%6+1;
        post->filterEnabled=1;
        soundRow=7;
        break;
      case 5: post->filterMode=(post->filterMode+1)%3; break;
      case 6:
        if (post->filterCharacter>=5) post->filterColor=value;
        else post->filterSlope24dB=!post->filterSlope24dB;
        break;
      case 7: post->filterCutoffHz=value; break;
      case 8: post->filterResonance=value; break;
      case 9: inst.chip.sample.ambrResonance=!inst.chip.sample.ambrResonance; break;
    }
  }
  previewDirty=audition;
  projectModified=1;
  appPublishProjectEdit();
  touchInvalidate();
}

static void soundTap(int r,int c) {
  if (soundGroup==SoundGroup::filter && r==9) {
    auto& inst=chipnomadState->project.instruments[cInstrument];
    if (soundRow==7 && inst.type==InstrumentType::Sample &&
        (inst.chip.sample.filterCharacter==1 || inst.chip.sample.filterCharacter==2))
      changeSound(9,0);
    return;
  }
  if (r==1) { silence(); soundSlot=-1; return; }
  if (soundGroup==SoundGroup::replace) {
    soundGroup=SoundGroup::basic;
    if (r==5) importSlot(cInstrument);
    return;
  }
  if (soundGroup==SoundGroup::stretch && r>=3 && r<=9) {
    if (r==5 && soundValue(5).label) changeSound(5,(soundValue(5).value+1)%7);
    else if (r==4 || r==6) changeSound(r,0);
    else if (r==8) changeSound(3,100);
    return;
  }
  if (r==11 && c) {
    if (chipnomadState->project.instruments[cInstrument].type!=InstrumentType::Sample) return;
    if (audition) silence();
    soundGroup=soundGroup==SoundGroup::age ? SoundGroup::basic:SoundGroup::age;
    ageDrag={};
    soundRow=soundGroup==SoundGroup::age ? 5:3;
    touchInvalidate();
    return;
  }
  if (soundGroup==SoundGroup::age) {
    const auto& a=chipnomadState->project.instruments[cInstrument].chip.sample.age;
    if (r==2 && c) {
      if (a.timed!=c-1) changeSound(2,c-1);
      return;
    }
    if (r==12 && a.timed) { if (a.amount) changeSound(r,0); return; }
    if (r==14 && c==1) { transport(selected(30) ? 1:0); return; }
    if (r==13) { ageAction(c); return; }
    if (r==8 || r==9) { ageSelect(r-8); return; }
    if (r>=3 && r<=9) {
      const int type=ageTypeAt(r,c);
      if (type>=0) changeAgeType(type,-1);
      else if (r==7 && !a.timed && a.amount)
        changeSound(r,0);
      return;
    }
  }
  if (r==2 || r==10 || r==11) {
    if (r==2 && soundGroup==SoundGroup::basic) {
      silence();
      if (chipnomadState->project.instruments[cInstrument].type==InstrumentType::Sample)
        soundGroup=SoundGroup::replace;
      else { soundSlot=-1; chooseType(); }
      return;
    }
    auto next=r==10?(c?SoundGroup::stretch:SoundGroup::envelope):r==11?SoundGroup::filter:SoundGroup::basic;
    soundGroup=next==soundGroup?SoundGroup::basic:next;
    soundRow=soundGroup==SoundGroup::filter?7:soundGroup==SoundGroup::stretch && soundValue(5).label?5:3;
  } else if (r==12) { silence(); soundSlot=-1; press(18); }
  else if (r==13) {
    auto field=soundValue(soundRow);
    if (field.label && c!=1) changeSound(soundRow,field.value+(c==2?1:-1));
  } else if (r==14) {
    if (!c) { silence(); press(11); }
    else if (c==1) { if (audition) silence(); else listen(); }
    else { silence(); soundSlot=-1; extraControls=false; detailed=currentScreen; currentScreen->fullRedraw(); }
  } else if (soundValue(r).label) soundRow=r;
  else changeSound(r,0);
}
