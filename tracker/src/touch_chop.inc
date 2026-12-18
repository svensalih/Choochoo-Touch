// Alternate controls under the existing waveform. Never modify the source PCM.
struct ChopEditor {
  enum Mode { closed, home, trim, equal, threshold, lazy, manual, process } mode=closed;
  int owner=-1,selected=0,level=50;
  const int16_t* data=nullptr;
  MarkHistory history;
  InstrumentSample pending{};
  bool repeat=false;
  const InstrumentSample& region(const InstrumentSample& s) const {
    return mode==trim && pending.data==s.data ? pending:s;
  }
  void follow(const InstrumentSample& s) const {
    if (audition) updateEditorRegion(&s,repeat);
  }
  void play(const InstrumentSample& s) {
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
    follow(region(s));
    touchInvalidate();
  }
  void beginTrim(const InstrumentSample& s) {
    pending=s;
    mode=trim;
    touchSetWindow({0,s.frameCount});
  }
  void finishTrim(InstrumentSample& s,bool apply) {
    mode=closed;
    if (apply && (pending.start!=s.start || pending.end!=s.end)) {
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
    s.start=0; s.end=255;
    if (s.slice) s.sliceBounds[0]=0;
    changed(s);
    touchSetWindow(regionOf(s));
  }
  bool snap=false,processed=false,reverted=false;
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
    selected=0; history.clear(); processed=reverted=false;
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
    if (mode==trim && r>=10)
      return r==14 ? (c ? "Cancel":"Apply trim"):"";
    if (r==3) {
      if (mode==trim) {
        const auto& s=pending;
        static char line[52];
        double ms=1000.0/std::max(1u,s.sampleRate);
        snprintf(line,sizeof(line),"Trim  %.0f - %.0f ms",sampleMarkerToStartFrame(s.frameCount,s.start)*ms,
                 sampleMarkerToEndFrame(s.frameCount,s.end)*ms);
        return line;
      }
      if (mode==threshold) return number("Threshold  %d / 99",level);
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
      return s.start || s.end!=255 ? "Reset trim":"Full view";
    }
    if (r==13) {
      if (!c) return history.depth ? "Undo":processed && !reverted ? "Undo edit":"";
      if (c==1) return history.depth<history.limit ? "Redo":processed && reverted ? "Redo edit":"";
      if (mode==closed) return s.start || s.end!=255 ? "Reset trim":"";
      return mode==home || mode==process ? "Done":"Back";
    }
    if (compact()) {
      if (mode==lazy && r==12) return c ? "Cut":"Play";
      return "";
    }
    if (r<10 || r>12) return "";
    int i=(r-10)*2+c;
    static const char* labels[][6]={
      {},{"","","Equal","Threshold","Lazy","Manual"},
      {},
      {"4","8","16","32","64","128"},
      {"Lower","Higher","-10","+10","Detect","Preview"},
      {},
      {},
      {"Crop","Normalize","Reverse","Fade in","Fade out","Preview"}
    };
    if (mode==threshold && i==5) {
      if (!s.slice) return "";
      return number("Hear chop %d",selected+1);
    }
    return labels[mode][i];
  }
  void preview(InstrumentSample& s,bool full=false) {
    if (full || mode==trim) { play(s); return; }
    silence();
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
    touchChopRedraw(selected);
    preview(s);
  }
  void tap(InstrumentSample& s,int r,int c) {
    if (mode==trim) {
      if (r==14) finishTrim(s,!c);
      return;
    }
    if (r==14) {
      if (!c) snap=!snap;
      if (c==1 && s.slice) { silence(); remember(s); s.slice=0; selected=0; mode=home; changed(s); }
      if (c==2) {
        if (s.start || s.end!=255) resetTrim(s);
        else touchSetWindow(regionOf(s));
      }
      return;
    }
    if ((mode==process && (r==3 || (r>=10 && r<=12))) ||
        (r==13 && processed && ((!c && !history.depth && !reverted) ||
          (c==1 && history.depth==history.limit && reverted)))) {
      int op=r==13 ? -1:r==3 ? 6+c:(r-10)*2+c;
      if (op==5) { preview(s,true); return; }
      silence();
      if (touchProcessWave(op)) {
        history.clear(); processed=true; reverted=op<0 && !reverted; data=s.data;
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
        if (c) cut(s,previewSampleFrame()); else preview(s,true);
      }
      return;
    }
    if (r<10 || r>12) return;
    int i=(r-10)*2+c;
    if (mode==home) {
      if (i<2) return;
      silence();
      mode=Mode(i+1);
      if (mode==lazy) preview(s,true);
      return;
    }
    if (mode==equal) {
      int n=4<<i;
      if (sampleMarkerToEndFrame(s.frameCount,s.end)<sampleMarkerToStartFrame(s.frameCount,s.start)+n) {
        screenMessage(MESSAGE_TIME,"Region too short"); return;
      }
      remember(s); s.stretchMode=0; sampleSliceInitEven(&s,sliceModeEqual,n);
      mode=closed; selected=0; changed(s); return;
    }
    if (i==5) { preview(s); return; }
    if (mode==threshold) {
      if (i<4) { static const int change[]={-1,1,-10,10}; level=std::clamp(level+change[i],1,99); return; }
      ChopMarks before; before.take(s);
      if (!thresholdChop(s,level)) { screenMessage(MESSAGE_TIME,"No hits or over 60 s"); return; }
      history.push(before);
      mode=closed; selected=0; changed(s); return;
    }
  }
};
static ChopEditor chop;
