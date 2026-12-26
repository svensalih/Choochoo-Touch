// Alternate controls under the existing waveform. Never modify the source PCM.
struct ChopEditor {
  enum Mode { closed, home, trim, equal, threshold, lazy, manual, process, beatChop, harmonic } mode=closed;
  int owner=-1,selected=0,level=50;
  const int16_t* data=nullptr;
  MarkHistory history;
  InstrumentSample pending{};
  bool repeat=false, singleChop=false;
  OnsetList onsets;
  BeatChop beats;
  #include "touch_harmony.inc"
  bool draftCuts() const { return mode==beatChop || mode==harmonic; }
  void finishCuts(InstrumentSample& s,bool apply) {
    silence();
    singleChop=false;
    selected=0;
    if (!apply || pending.data!=s.data || sampleSliceBoundCount(&pending)<2) {
      mode=home;
      touchChopRedraw(0);
    } else {
      remember(s);
      s.slice=pending.slice;
      s.stretchMode=0;
      std::memcpy(s.sliceBounds,pending.sliceBounds,sizeof(s.sliceBounds));
      mode=closed;
      changed(s);
    }
  }
  bool choosingTool() const { return mode==home && active(); }
  bool staged() const { return mode==trim || mode==threshold || draftCuts(); }
  void setBeat(const InstrumentSample& s,int choice,bool smart) {
    silence();
    selected=0;
    singleChop=false;
    mode=beatChop;
    beats.build(s,pending,choice,smart);
    touchDraftMarkers(pending,0);
    touchInvalidate();
  }
  void startBeat(const InstrumentSample& s,const source::Result& info,bool smart) {
    beats.init(s,info);
    touchSetWindow(regionOf(s));
    setBeat(s,beats.suggestion,smart);
  }
  bool beatFocus(int r,int c) const {
    if (r==13) return c==int(beats.smart);
    return r>=10 && r<=12 && (r-10)*2+c==beats.division;
  }
  const char* beatText(int r,int c) const {
    static char line[52];
    if (r==2) {
      char bpm[24];
      snprintf(bpm,sizeof(bpm),"%s%.*f BPM",beats.estimate ? "~":"",
               beats.music.milliBpm%1000 ? 2:0,beats.music.milliBpm/1000.);
      if (!beats.valid()) snprintf(line,sizeof(line),"%s",bpm);
      else snprintf(line,sizeof(line),"%s  Chop %d/%d",bpm,selected+1,beats.count);
      return line;
    }
    if (r==3) {
      if (beats.count>BeatChop::limit) return "Over 128 - longer or trim";
      if (!beats.valid()) return "Too short - use smaller";
      if (beats.edited) return "Cuts adjusted";
      if (beats.smart) snprintf(line,sizeof(line),"%d cuts moved%s",beats.aligned,beats.pickup ? " + pickup":"");
      else if (beats.pickup) return "Chop 1 is the pickup";
      else if (beats.division==beats.suggestion)
        snprintf(line,sizeof(line),"Suggested  %s",BeatChop::labels[beats.suggestion]);
      else return "Tap to hear / Drag cuts";
      return line;
    }
    if (r>=10 && r<=12) return BeatChop::labels[(r-10)*2+c];
    if (r==13) return c ? "Smart Beat":"Beat";
    if (r==14) return c ? "Cancel":beats.valid() ? "Apply":"";
    return "";
  }
  void detect(const InstrumentSample& s,int value) {
    level=std::clamp(value,0,100);
    pending=s;
    selected=0;
    onsets.filter(pending,level);
    touchDraftMarkers(pending,0);
    touchInvalidate();
  }
  InstrumentSample part(const InstrumentSample& s) const {
    InstrumentSample cut=s;
    int count=sampleSliceBoundCount(&s);
    if (singleChop && selected>=0 && selected<count) {
      cut.trimFirst=boundary(s,selected);
      cut.trimLast=boundary(s,selected+1<count ? selected+1:waveEnd);
    }
    return cut;
  }
  const InstrumentSample& region(const InstrumentSample& s) const {
    return staged() && pending.data==s.data ? pending:s;
  }
  void follow(const InstrumentSample& s) const {
    if (audition) {
      auto cut=part(s);
      updateEditorRegion(&cut,repeat);
    }
  }
  void play(const InstrumentSample& s) {
    singleChop=false;
    const auto& current=region(s);
    if (!current.data || !current.frameCount) {
      screenMessage(MESSAGE_TIME,"Load or record a sample");
      return;
    }
    if (current.start>=current.end) { screenMessage(MESSAGE_TIME,"Set forward region first"); return; }
    silence();
    audition=playEditorRegion(&current,repeat);
    if (!audition) screenMessage(MESSAGE_TIME,"Cannot preview sample");
    touchInvalidate();
  }
  void toggleLoop(const InstrumentSample& s) {
    repeat=!repeat;
    const auto& value=region(s);
    if (singleChop && repeat && audition && editorPreviewFrame(s.data)>=0) {
      auto cut=part(value);
      silence();
      audition=playEditorRegion(&cut,true);
    } else follow(value);
    touchInvalidate();
  }
  void beginTrim(const InstrumentSample& s) {
    singleChop=false;
    pending=s;
    mode=trim;
    touchSetWindow({0,s.frameCount});
  }
  void finishTrim(InstrumentSample& s,bool apply) {
    mode=closed;
    if (apply && (sampleFirst(pending)!=sampleFirst(s) || sampleLast(pending)!=sampleLast(s))) {
      remember(s);
      ChopMarks marks;
      marks.take(pending);
      marks.restore(s);
      changed(s);
    }
    follow(s);
    touchSetWindow(regionOf(s));
  }
  void resetTrim(InstrumentSample& s) {
    remember(s);
    materialize(s);
    s.start=0; s.end=255; s.trimFirst=s.trimLast=0;
    if (s.slice) s.sliceBounds[0]=0;
    changed(s);
    touchSetWindow(regionOf(s));
  }
  bool snap=false;
  bool active() const { return mode!=closed && bound(); }
  bool bound() const {
    return data && owner==cInstrument && chipnomadState && !recording() &&
      chipnomadState->project.instruments[cInstrument].chip.sample.data==data;
  }
  bool compact() const { return mode==trim || mode==lazy || mode==manual; }
  void bind(const InstrumentSample& s) {
    if (bound()) return;
    owner=cInstrument; data=s.data;
    level=std::clamp(100-int(s.autoSensitivity),1,99);
    selected=0; history.clear();
  }
  void open(InstrumentSample& s,Mode tool=home) {
    bind(s);
    mode=tool;
  }
  void remember(const InstrumentSample& s) {
    ChopMarks marks; marks.take(s); history.push(marks);
  }
  void changed(InstrumentSample& s) {
    follow(s);
    selected=std::clamp(selected,0,std::max(0,int(sampleDecodeSliceCount(s.slice))-1));
    projectModified=1;
    appPublishProjectEdit();
    touchChopRedraw(selected);
    touchInvalidate();
  }
  const char* text(const InstrumentSample& s,int r,int c) const {
    if (mode==harmonic) return harmonyText(s,r,c);
    if (mode==home && r==10 && c==2) return "Harmony";
    if (mode==beatChop) return beatText(r,c);
    if (mode==threshold) {
      if (r==3) return number("Chops   %d",sampleSliceBoundCount(&pending));
      if (r==10) return number("Threshold    %d%%",level);
      if (r==11) return "Drag to adjust";
      if (r==12) return c ? "Cancel":"Apply";
      return "";
    }
    if (mode==trim && r>=10)
      return r==14 ? (c ? "Cancel":"Apply trim"):"";
    if (r==3) {
      if (mode==trim) {
        const auto& s=pending;
        static char line[52];
        double ms=1000.0/std::max(1u,s.sampleRate);
        snprintf(line,sizeof(line),"Trim  %.3f - %.3f ms",sampleFirst(s)*ms,
                 sampleLast(s)*ms);
        return line;
      }
      if (mode==equal) return "Equal Chop   /   Parts";
      if (mode==manual) return "Hold to cut / Drag to move";
      if (mode==lazy) return number("Live cut  /  %d chops",sampleDecodeSliceCount(s.slice));
      if (mode==home) return "Chop";
      if (mode==process) return c ? "Delete region":"Silence";
      return "";
    }
    if (r==14 && mode==process) return !c ? "Save / WAV":c==1 ? "Split stems":"Advanced";
    if (r==14) {
      if (!c) return snap ? "Zero on":"Zero off";
      if (c==1) return s.slice ? "Clear cuts":"";
      return sampleTrimmed(s) ? "Reset trim":"Full view";
    }
    if (r==13) {
      if (!c) return history.depth ? "Undo":"";
      if (c==1) return history.depth<history.limit ? "Redo":"";
      if (mode==closed) return sampleTrimmed(s) ? "Reset trim":"";
      return mode==home || mode==process ? "Done":"Back";
    }
    if (compact()) {
      if (mode==lazy && r==12) return c ? "Cut":"Play";
      return "";
    }
    if (r<10 || r>12) return "";
    int i=(r-10)*2+c;
    static const char* labels[][6]={
      {},{"Beat","Smart Beat","Equal","Threshold","Lazy","Manual"},
      {},
      {"4","8","16","32","64","128"},
      {},
      {},
      {},
      {"Crop","Normalize","Reverse","Fade in","Fade out","Preview"}
    };
    return labels[mode][i];
  }
  void preview(InstrumentSample& s,bool full=false) {
    if (full || mode==trim) { play(s); return; }
    silence();
    singleChop=s.slice!=0;
    if (singleChop && (repeat || mode==threshold || draftCuts())) {
      auto cut=part(s);
      audition=playEditorRegion(&cut,repeat);
      touchInvalidate();
      return;
    }
    auto& p=chipnomadState->project;
    Instrument patch=p.instruments[cInstrument];
    if (audioManager.preparePreviewInstrument(&p,cInstrument,&patch)) return;
    audition=true;
    PhraseRow row{};
    row.note=sampleRoot(p.pitchTable);
    row.volume=100;
    for (auto& fx:row.fx) fx={FX_ID_EMPTY,0};
    row.fx[0]={fxSLP,0};
    if (s.slice) row.fx[1]={fxSLI,uint8_t(selected+1)};
    previewEffectRow(&row,row.fx[0],true);
  }
  void cut(InstrumentSample& s,int frame) {
    if (frame<0) { screenMessage(MESSAGE_TIME,"Press Play first"); return; }
    ChopMarks before; before.take(s);
    materialize(s);
    if (snap && frame>0 && unsigned(frame)<s.frameCount)
      frame=snapCut(s,frame,1,s.frameCount-1);
    int idx=cutAt(s,frame,mode==lazy ? std::max(1u,s.sampleRate/50):1u);
    if (idx<0) { before.restore(s); screenMessage(MESSAGE_TIME,"Too close or 128 slices"); return; }
    history.push(before);
    selected=idx;
    changed(s);
  }
  void hear(InstrumentSample& s,uint32_t frame) {
    if (!s.slice) { preview(s,true); return; }
    selected=0;
    for (int i=1;i<sampleDecodeSliceCount(s.slice);++i)
      if (boundary(s,i)<=frame) selected=i;
    if (mode==threshold || draftCuts()) touchDraftMarkers(s,selected);
    else touchChopRedraw(selected);
    preview(s);
  }
  void tap(InstrumentSample& s,int r,int c) {
    if (mode==home && r==10 && c==2) { startHarmony(s); return; }
    if (mode==harmonic) { tapHarmony(s,r,c); return; }
    if (mode==beatChop) {
      if (r>=10 && r<=12) {
        int i=(r-10)*2+c;
        if (i!=beats.division) setBeat(s,i,beats.smart);
      } else if (r==13 && bool(c)!=beats.smart) setBeat(s,beats.division,c);
      else if (r==14 && (c || beats.valid())) {
        const bool valid=!c && pending.data==s.data && source::identity(s)==beats.music.source;
        finishCuts(s,valid);
        if (!c && !valid) screenMessage(MESSAGE_TIME,"Sample changed");
      }
      return;
    }
    if (mode==threshold) {
      if (r!=12) return;
      if (!c && sampleSliceBoundCount(&pending)<2) {
        screenMessage(MESSAGE_TIME,"Lower threshold"); return;
      }
      silence();
      if (!c) { remember(s); s=pending; mode=closed; changed(s); }
      else { mode=home; selected=0; touchChopRedraw(0); }
      return;
    }
    if (mode==trim) {
      if (r==14) finishTrim(s,!c);
      return;
    }
    if (r==14) {
      if (!c) snap=!snap;
      if (c==1 && s.slice) { silence(); remember(s); s.slice=0; selected=0; mode=home; changed(s); }
      if (c==2) {
        if (sampleTrimmed(s)) resetTrim(s);
        else touchSetWindow(regionOf(s));
      }
      return;
    }
    if (mode==process && (r==3 || (r>=10 && r<=12))) {
      int op=r==3 ? 6+c:(r-10)*2+c;
      if (op==5) { preview(s,true); return; }
      silence();
      InstrumentSample previous{};
      if (touchProcessWave(op,previous)) {
        history.push({},&previous);
        data=s.data;
        changed(s);
      }
      return;
    }
    if (r==13) {
      if (c==2) {
        if (mode==closed) resetTrim(s);
        else { silence(); mode=mode==home || mode==process ? closed:home; }
        return;
      }
      int index=c ? history.depth:history.depth-1;
      if (index>=0 && index<history.limit && history.audio[index].data) {
        silence();
        if (touchProcessWave(-1,history.audio[index])) {
          history.depth+=c ? 1:-1;
          data=s.data;
          changed(s);
          touchSetWindow(regionOf(s));
        }
        return;
      }
      auto before=regionOf(s);
      if (history.step(s,c==1)) {
        changed(s);
        auto after=regionOf(s);
        if (before.first!=after.first || before.last!=after.last) touchSetWindow(after);
      }
      return;
    }
    if (compact()) {
      if (mode==lazy && r==12) {
        int frame=audition && !singleChop ? previewSampleFrame():-1;
        if (c && frame>=0) cut(s,frame); else preview(s,true);
      }
      return;
    }
    if (r<10 || r>12) return;
    int i=(r-10)*2+c;
    if (mode==home) {
      if (i<2) {
        auto info=source::library.get(cInstrument,s);
        if (info.data.milliBpm) startBeat(s,info,i);
        else openSampleMusic(i);
        return;
      }
      silence();
      mode=Mode(i+1);
      if (mode==threshold) {
        if (!onsets.scan(s)) {
          mode=home;
          screenMessage(MESSAGE_TIME,"No hits or over 60 s");
        } else detect(s,level);
      }
      return;
    }
    if (mode==equal) {
      int n=4<<i;
      if (sampleLast(s)<sampleFirst(s)+n) {
        screenMessage(MESSAGE_TIME,"Region too short"); return;
      }
      remember(s); s.stretchMode=0; sampleSliceInitEven(&s,sliceModeEqual,n);
      mode=closed; selected=0; changed(s); return;
    }
  }
};
static ChopEditor chop;
