// Alternate controls under the existing waveform. Never modify the source PCM.
struct ChopEditor {
  enum Mode { closed, home, trim, equal, threshold, lazy, manual, process } mode=closed;
  int owner=-1,selected=0,level=50,depth=0;
  const int16_t* data=nullptr;
  ChopMarks undo[64];
  bool moving=false,processed=false,reverted=false;
  bool active() const {
    return mode!=closed && owner==cInstrument && chipnomadState && !recording() &&
      chipnomadState->project.instruments[cInstrument].chip.sample.data==data;
  }
  void open(InstrumentSample& s) {
    mode=home; owner=cInstrument; data=s.data;
    level=std::clamp(100-int(s.autoSensitivity),1,99);
    selected=depth=0; moving=processed=reverted=false;
  }
  void push(const ChopMarks& marks) {
    if (depth==64) { memmove(undo,undo+1,63*sizeof(ChopMarks)); --depth; }
    undo[depth++]=marks;
  }
  void remember(const InstrumentSample& s) {
    ChopMarks marks; marks.take(s); push(marks);
  }
  void changed(InstrumentSample& s) {
    selected=std::clamp(selected,0,std::max(0,int(sampleDecodeSliceCount(s.slice))-1));
    projectModified=1;
    appPublishProjectEdit();
    touchChopRedraw(selected);
    touchInvalidate();
  }
  const char* text(const InstrumentSample& s,int r,int c) const {
    if (r==3) {
      if (mode==trim) {
        static char line[52];
        double ms=1000.0/std::max(1u,s.sampleRate);
        snprintf(line,sizeof(line),"Trim  %.0f - %.0f ms",sampleMarkerToStartFrame(s.frameCount,s.start)*ms,
                 sampleMarkerToEndFrame(s.frameCount,s.end)*ms);
        return line;
      }
      if (mode==threshold) return number("Threshold  %d / 99",level);
      if (mode==equal) return "Equal Chop   /   Parts";
      if (mode==manual) return moving ? "Tap to move selected cut":number("Slice %d  /  Tap wave to cut",selected+1);
      if (mode==lazy) return number("Tap to cut now  /  %d chops",sampleDecodeSliceCount(s.slice));
      if (mode==home) return c?"Split stems":"Edit audio";
      if (mode==process) return "Trimmed region / New WAV";
      return "Trim / Chop";
    }
    if (r==13) {
      static const char* footer[]={"Undo","Clear cuts","Stop","Done"};
      if (!c && !depth && processed) return reverted ? "Redo edit":"Undo edit";
      if (c==1 && !s.slice) return "";
      if (c==3 && mode!=home) return "Back";
      return footer[c];
    }
    if (r<10 || r>12) return "";
    int i=(r-10)*2+c;
    static const char* labels[][6]={
      {},{"Trim","Preview","Equal","Threshold","Lazy","Manual"},
      {"Start -","Start +","End -","End +","Reset","Preview"},
      {"4","8","16","32","64","128"},
      {"Lower","Higher","-10","+10","Detect","Preview"},
      {"Play","Cut","Previous","Next","Delete cut","Preview"},
      {"Previous","Next","Move cut","Delete cut","Add cut","Preview"},
      {"Crop","Normalize","Reverse","Fade in","Fade out","Preview"}
    };
    if ((mode==home && i==1) || (mode!=equal && i==5)) {
      if (!s.slice || mode==home || mode==process || mode==trim) return "Hear region";
      return number("Hear chop %d",selected+1);
    }
    return labels[mode][i];
  }
  void preview(InstrumentSample& s,bool full=false) {
    silence();
    auto& p=chipnomadState->project;
    Instrument patch=p.instruments[cInstrument];
    if (full) { patch.chip.sample.slice=0; patch.chip.sample.stretchMode=0; }
    if (audioManager.preparePreviewInstrument(&p,cInstrument,&patch)) return;
    audition=true;
    PhraseRow row{};
    row.note=sampleRoot(p.pitchTable);
    row.volume=100;
    for (auto& fx:row.fx) fx={FX_ID_EMPTY,0};
    row.fx[0]={fxSLP,0};
    if (!full && s.slice) row.fx[1]={fxSLI,uint8_t(selected+1)};
    previewEffectRow(&row,row.fx[0],true);
  }
  void cut(InstrumentSample& s,int frame) {
    if (frame<0) { screenMessage(MESSAGE_TIME,"Press Play first"); return; }
    ChopMarks before; before.take(s);
    int idx=cutAt(s,frame,mode==lazy ? std::max(1u,s.sampleRate/50):1u);
    if (idx<0) { before.restore(s); screenMessage(MESSAGE_TIME,"Too close or 128 slices"); return; }
    push(before);
    selected=idx;
    changed(s);
  }
  void wave(InstrumentSample& s,int x,int w) {
    int frame=touchWaveFrame(x,w);
    if (mode==manual) {
      if (!moving) { cut(s,frame); return; }
      moving=false;
      if (!selected || selected>=PROJECT_SAMPLE_MAX_SLICES) return;
      remember(s);
      if (sampleSliceNudge(&s,selected,frame-int(s.sliceBounds[selected]))<0) --depth;
      changed(s);
      return;
    }
    if (mode==lazy) { cut(s,previewSampleFrame()); return; }
    if (!s.slice) { preview(s,true); return; }
    selected=0;
    for (int i=1;i<sampleDecodeSliceCount(s.slice);++i)
      if (sampleSliceStartFrame(&s,i,s.start,s.end)<=frame) selected=i;
    touchChopRedraw(selected);
    preview(s);
  }
  void tap(InstrumentSample& s,int r,int c) {
    if ((mode==process && r>=10 && r<=12) || (r==13 && c==0 && !depth && processed)) {
      int op=r==13 ? -1:(r-10)*2+c;
      if (op==5) { preview(s,true); return; }
      silence();
      if (touchProcessWave(op)) {
        depth=0; processed=true; reverted=op<0 && !reverted; data=s.data;
        changed(s);
      }
      return;
    }
    if (r==13) {
      if (c==2) { silence(); return; }
      if (c==3) { silence(); moving=false; mode=mode==home ? closed:home; return; }
      if (c==0) {
        if (!depth) { screenMessage(MESSAGE_TIME,"Nothing to undo"); return; }
        undo[--depth].restore(s);
        if ((mode==manual || mode==lazy) && sampleDecodeSliceMode(s.slice)!=sliceModeLazy)
          mode=home;
        if (mode==trim && s.slice) mode=home;
      } else { silence(); remember(s); s.slice=0; selected=0; mode=home; }
      moving=false; changed(s); return;
    }
    if (r<10 || r>12) return;
    int i=(r-10)*2+c;
    if (mode==home) {
      if (i==1) { preview(s,true); return; }
      silence();
      if (i==0 && s.slice) { screenMessage(MESSAGE_TIME,"Clear cuts before trim"); return; }
      mode=i==0 ? trim:Mode(i+1);
      if (mode==manual || mode==lazy) {
        int count=sampleDecodeSliceCount(s.slice);
        if (count>PROJECT_SAMPLE_MAX_SLICES) {
          mode=home;
          screenMessage(MESSAGE_TIME,"Turn 128 Off to edit cuts");
          return;
        }
        if (sampleDecodeSliceMode(s.slice)!=sliceModeLazy) {
          remember(s);
          if (!count || (!s.sliceBounds[0] && !s.sliceBounds[1]))
            sampleSliceInitEven(&s,sliceModeLazy,std::max(1,count));
          else s.slice=sampleEncodeSlice(sliceModeLazy,count);
          s.stretchMode=0;
          changed(s);
        }
        if (mode==lazy) preview(s,true);
      }
      return;
    }
    if (mode==equal) {
      int n=4<<i;
      if (sampleMarkerToEndFrame(s.frameCount,s.end)<sampleMarkerToStartFrame(s.frameCount,s.start)+n) {
        screenMessage(MESSAGE_TIME,"Region too short"); return;
      }
      remember(s); s.stretchMode=0; sampleSliceInitEven(&s,sliceModeEqual,n);
      mode=home; selected=0; changed(s); return;
    }
    if (i==5) { preview(s); return; }
    if (mode==threshold) {
      if (i<4) { static const int change[]={-1,1,-10,10}; level=std::clamp(level+change[i],1,99); return; }
      remember(s);
      if (!thresholdChop(s,level)) { --depth; screenMessage(MESSAGE_TIME,"No hits or over 60 s"); return; }
      mode=home; selected=0; changed(s); return;
    }
    if (mode==trim) {
      remember(s);
      if (i==4) { s.start=0; s.end=255; }
      else if (i<2) s.start=std::clamp(int(s.start)+(i?1:-1),0,int(s.end)-1);
      else s.end=std::clamp(int(s.end)+(i==3?1:-1),int(s.start)+1,255);
      if (s.loopStart<s.start || s.loopStart>s.end) s.loopStart=s.start;
      changed(s); return;
    }
    if (mode==lazy && i<2) {
      if (i) cut(s,previewSampleFrame()); else preview(s,true);
      return;
    }
    if (mode==manual && (i==2 || i==4)) {
      moving=i==2 && selected>0;
      if (i==2 && !selected) screenMessage(MESSAGE_TIME,"Select a later slice");
      return;
    }
    if (i==(mode==lazy ? 4:3)) {
      if (selected>0) { remember(s); selected=sampleSliceDelete(&s,selected); changed(s); }
      return;
    }
    selected=std::clamp(selected+(i%2?1:-1),0,std::max(0,int(sampleDecodeSliceCount(s.slice))-1));
    touchChopRedraw(selected);
    preview(s);
  }
};
static ChopEditor chop;
