#include "touch_volume_scale.h"
// One temporary chooser for all three native effect slots.
struct EffectEditor {
  int phrase=-1,row=0,column=0,group=-1,top=0,count=0;
  uint8_t instrument=EMPTY_VALUE_8;
  int entries[fxTotalCount]{};
  FXCell value{FX_ID_EMPTY,0};
  bool blank=false,cleared=false,numeric=false,replaceDigit=true;

  bool help=false;
  int helpRow=0;
  FXCell beforeHelp{FX_ID_EMPTY,0};
  bool negativeZero=false;
  static bool bipolar(FXId cmd) { return touch::fxValues::bipolar(cmd); }
  static int display(FXCell cell) { return touch::fxValues::display(cell); }
  bool groove() const { return touch::fxValues::groove(value.command); }
  bool stops() const { return touch::fxValues::stops(chipnomadState->project,value); }
  bool makeup(FXId cmd) const {
    return pSongTrack && touch::fxValues::makeup(chipnomadState->project,*pSongTrack,cmd);
  }
  bool pendingStop() const {
    if (!stops()) return false;
    if (phrase<0) return true;
    const auto& old=chipnomadState->project.phrases[phrase].rows[row].fx[column];
    return old.command!=value.command || display(old)!=display(value);
  }
  void setLimits() {
    touchFXLimits(instrument,value.command,low,high);
    if (bipolar(value.command)) { low=-128; high=127; }
    if (groove()) { low=0; high=PROJECT_MAX_GROOVES-1; }
  }
  bool send() const { return value.command==fxDSN || value.command==fxRSN; }
  const InstrumentSample* sample() const {
    if (instrument>=PROJECT_MAX_INSTRUMENTS) return nullptr;
    auto& inst=chipnomadState->project.instruments[instrument];
    return inst.type==InstrumentType::Sample ? &inst.chip.sample : nullptr;
  }
  bool sampleControl() const {
    return (value.command==fxSCF || value.command==fxSRS || value.command==fxSVL) && sample();
  }
  // Legacy Clean and Classic use a fourth-power resonance law. Give the
  // transition from gentle to strong emphasis the middle half of the drag.
  bool tapered() const {
    auto* s=sample();
    return value.command==fxSRS && s && !s->ambrResonance && (s->filterCharacter==1 || s->filterCharacter==2);
  }
  static int resonanceMap(int x,int a,int b,int c,int d) {
    if (x<=a) return (x*c+a/2)/a;
    if (x<=b) return c+((x-a)*(d-c)+(b-a)/2)/(b-a);
    return d+((x-b)*(255-d)+(255-b)/2)/(255-b);
  }
  bool perceptual() const { return chipnomadState->project.perceptualEffects; }
  float sendLevel() const { return sendGain::fromCell(value.value,perceptual()); }
  int sliderPosition() const {
    if (send()) return cleared ? 0 : int(std::lround(255*sendLevel()));
    if (tapered()) return resonanceMap(value.value,96,176,64,192);
    return scale(display(value)-low,high-low+1,255);
  }
  void moveSlider(int x,int width) {
    negativeZero=false;
    value.value=send() ? sendGain::fromSlider(scale(x,width,255),perceptual()) :
      tapered() ? resonanceMap(scale(x,width,255),64,192,96,176) :
      low+scale(x,width,high-low);
    replaceDigit=true;
  }
  const char* tip() const {
    if (makeup(value.command))
      return "Compressor makeup raises the output by up to 24 dB. Start at 0. If peaks clip, turn this down.";
    switch (value.command) {
      case fxSLI: return "Choose a slice instead of using note pitch. Enable slice mode and try 1 for the first slice.";
      case fxRNS: return "Play a random slice. Enable slicing and repeat the note to vary a loop.";
      case fxSST: case fxSTA: return "Move the sample start. Raise it gradually to skip the attack on this hit.";
      case fxSEN: return "Set the sample end. Lower it to shorten the tail. Keep it after the start.";
      case fxLST: return "Move the loop start earlier (-) or later (+). Enable a loop. Tap the sign to switch direction. A loop cannot start before the sample.";
      case fxOFF: return "Release the note after a number of ticks. Try 2 with a long release envelope.";
      case fxKIL: return "Cut the note completely after a number of ticks. Try 2 for a short stab.";
      case fxTIC: return "Control table speed in ticks. Try 1 for fast changes or 4 for slower movement.";
      case fxTHO: case fxTXH: return "Jump to a table row. Use 0 for the first row or 8 for the ninth.";
      case fxGRV: return "Set the rhythm of this track. Use Next used to skip empty grooves. Applying an empty groove stops this track.";
      case fxGGR: return "Set the rhythm of all tracks. Use Next used to skip empty grooves. Applying an empty groove stops all tracks.";
      case fxPRO: return "Set the chance of a step playing. Try 50 for occasional hits or 100 for every pass.";
      case fxREP: return "Repeat the previous effect with a signed change per row. Use 0 to stop repeating.";
      case fxRTO: return "Set the stopping value for REP. Put it after the repeat starts to limit the sweep.";
      case fxBEG: return "Start a transition from the previous effect in this column. Use BEG for the curve and END for the target.";
      case fxEND: return "Finish a transition. Enter the target value in the same column as BEG.";
      case fxPIT: return "Offset pitch in semitones. Try +7 for a fifth or -12 for an octave down.";
      case fxPBN: return "Bend pitch over time. Try +1 to rise or -1 to fall. The bend rate depends on the instrument.";
      case fxFIN: return "Fine tune a note. Try a small positive or negative offset for a detuned layer.";
      case fxPRD: return "Offset the chip tone period. Try a small change and listen for a tuning shift.";
      case fxVSL: return "Slide volume over time. Try -1 for a fade or +1 for a swell.";
      case fxSPT: return "Shift sample pitch. Try -12 for one octave down or +12 for one octave up.";
      case fxVOL: return "Change relative volume. Start at 0. Try -1 to soften the note or +1 to accent it.";
      case fxPAN: case fxTPN: return "Move the sound left or right. Use 0 for left, 128 for center and 255 for right.";
      case fxDSN: return "Add echoes to this hit. Drag to send more or less sound to Delay. The original stays audible. Type 0 to turn off the send.";
      case fxRSN: return "Add room to this hit. Drag to send more or less sound to Reverb. The original stays audible. Type 0 to turn off the send.";
      case fxDEL: return "Start this note later by a number of ticks. For echoes use DSN in Track FX.";
      case fxRET: return "Repeat the note. Try a short interval for a drum roll.";
      case fxSLP: return "Choose sample playback. Try 0 for forward, 1 for reverse or 2 for a loop.";
      case fxSCF: return "Move the filter edge. With Low pass, lower SCF for a darker sound. Try 128, then add SRS on this step to hear the edge more clearly.";
      case fxSRS: return "Emphasize sound near the cutoff without moving it. Set SCF to 128 on this step. Sweep SRS from 0 to 180. Compare AMBR and Legacy under Instr > Filter > Cutoff on Clean or Classic samples.";
      case fxSVL: return "Replace instrument level for this hit. 128 gives about half gain. The note volume still applies.";
      case fxSSP: return "Change sample speed. Use 51 for normal speed or 102 for double speed.";
      case fxTBL: case fxTBX: return "Start a table on this step. Choose the table number or 255 to turn it off.";
      default: break;
    }
    const char* name=touchFXName(instrument,value.command);
    const char* body=name ? strchr(name,'\n'):nullptr;
    static char guide[320];
    // Skip legacy hexadecimal range lines in the compact touch view.
    int n=0;
    while (body && *body && n<180) {
      ++body;
      int len=strcspn(body,"\n");
      if (len && strcspn(body,"0123456789")>=size_t(len))
        n+=snprintf(guide+n,sizeof(guide)-n,"%.*s ",std::min(len,110),body);
      body+=len;
    }
    snprintf(guide+n,sizeof(guide)-n,"Set %.*s on this step. Adjust within %d to %d and listen on the next pass.",
      int(std::min(size_t(26),strcspn(name?name:"","\n"))),name?name:"",low,high);
    return guide;
  }
  const char* helpLine(int r) const {
    if (!r) return numeric ? "< Back to value":"< Back to effects";
    if (r==1) return title(value.command);
    if (r==13) return numeric ? "Back to value":"Use this effect";
    if (r<2 || r>11) return "";
    static char line[32];
    auto p=tip();
    for (int i=2;i<=r;i++) {
      int n=std::min(28,int(strlen(p)));
      if (n==28 && p[n] && p[n]!=' ') {
        int split=n;
        while (split && p[split]!=' ') --split;
        if (split) n=split;
      }
      snprintf(line,sizeof(line),"%.*s",n,p);
      p+=n;
      while (*p==' ') ++p;
    }
    return line;
  }
  int low=0,high=255;
  void editValue(bool changed=false) {
    cleared=false;
    numeric=true;
    replaceDigit=true;
    negativeZero=false;
    setLimits();
    if (changed) apply();
    else if (!stops()) hearFX(phrase,row,instrument,value,true,true);
  }

  void close() {
    silence();
    blank=false;
    phrase=-1;
    touchInvalidate();
  }

  void apply(bool start=true,bool finish=true,bool allowStop=false) {
    // A drag can cross many empty slots. Only publish its final choice.
    if (groove()) {
      cleared=false;
      if (!finish || (stops() && !allowStop)) return;
    }
    FXCell cell=value;
    cell.value=uint8_t(std::clamp(display(cell),low,high));
    auto old=phrase<0 ? FXCell{FX_ID_EMPTY,0}:chipnomadState->project.phrases[phrase].rows[row].fx[column];
    if (groove() && old.command==cell.command && display(old)==display(cell))
      cell=old; // Previewing a legacy alias must not rewrite the saved byte.
    if (old.command!=cell.command || old.value!=cell.value) {
      if (!touchWriteFX(phrase,row,column,cell)) {
        value=old;
        screenMessage(MESSAGE_TIME_ERROR,"Cannot edit this step");
        close();
        return;
      }
      appPublishProjectEdit();
      phrase=touchPhraseIndex();
    }
    cleared=false;
    if (phrase>=0 && !stops()) hearFX(phrase,row,instrument,cell,start,finish);
  }

  void list(int category) {
    group=category;
    top=0;
    numeric=false;
    count=touchFXList(instrument,group,entries,fxTotalCount);
  }

  void clear(bool stay) {
    FXCell cell{FX_ID_EMPTY,0};
    if (touchWriteFX(phrase,row,column,cell)) {
      appPublishProjectEdit();
      phrase=touchPhraseIndex();
      if (stay && phrase>=0) {
        silence();
        negativeZero=false;
        cleared=replaceDigit=true;
      } else close();
    } else screenMessage(MESSAGE_TIME_ERROR,"Cannot edit this step");
    touchInvalidate();
  }

  void open(int step,int lane,int taps) {
    help=false;
    phrase=touchPhraseIndex();
    blank=phrase<0;
    row=step;
    column=lane;
    tools=Dock::closed;
    touchSelectStep(row,0);
    stepField=0;
    value=blank ? FXCell{FX_ID_EMPTY,0}:chipnomadState->project.phrases[phrase].rows[row].fx[column];
    instrument=touchFXInstrument(row);
    if (instrument>=PROJECT_MAX_INSTRUMENTS) instrument=EMPTY_VALUE_8;
    if (taps==3) { clear(false); return; }
    list(-1);
    if (taps==2 && value.command<fxTotalCount) editValue();
    replaceDigit=true;
    touchInvalidate();
  }

  const char* title(FXId cmd) const {
    static char line[64];
    if (cmd>=fxTotalCount) return "---";
    const char* name=makeup(cmd) ? "Compressor makeup":touchFXName(instrument,cmd);
    int length=name?int(strcspn(name,"\r\n")):0;
    snprintf(line,sizeof(line),"%s  %.*s",fxNames[cmd].name,std::min(length,28),name?name:"");
    return line;
  }

  const char* text(int r,int c) const {
    if (help && r!=14) return helpLine(r);
    static char line[64];
    if (!r) {
      snprintf(line,sizeof(line),"< Phrase    Step %02d    FX %d",row+1,column+1);
      return line;
    }
    if (r==14) return !c?"Play":c==1?"Stop":"Phrase";
    if (!numeric) {
      if (r==1) return group<0?"Choose effect group":fxGroups[group].name;
      if (r>=2 && r<=11) {
        int i=top+r-2;
        if (i>=count) return "";
        if (group<0) return fxGroups[entries[i]].name;
        auto cmd=entries[i];
        if (!c) return fxNames[cmd].name;
        const char* name=makeup(cmd) ? "Compressor makeup":touchFXName(instrument,cmd);
        if (!name || !*name) return fxNames[cmd].name;
        snprintf(line,sizeof(line),"%.*s",int(strcspn(name,"\r\n")),name);
        return line;
      }
      if (r==12) return !c?(top?"Previous":""):(top+10<count?"Next":"");
      if (r==13) return group>=0?"< Groups":value.command<fxTotalCount?"Edit current value":"";
      return "";
    }
    if (r==1) {
      snprintf(line,sizeof(line),"%.25s  (i)",title(value.command));
      return line;
    }
    if (r==2 && groove() && !cleared) return number("Groove   %d",display(value));
    if (r==2 && negativeZero && !cleared) return "Value    -0";
    if (r==2 && cleared) return "Cleared - adjust to set";
    if (r==2 && value.command==fxSRS && sampleControl()) return number("Emphasis   %d / 255",value.value);
    if (r==2 && (send() || sampleControl())) return number("Value   %d / 255",value.value);
    if (r==2) return number(bipolar(value.command) ? "Value    %+d":"Value    %d",display(value));
    if (r==3) {
      if (groove()) {
        if (cleared) return "";
        if (!stops()) return value.command==fxGRV ? "Ready - this track":"Ready - all tracks";
        return value.command==fxGRV ? "Empty - stops track":"Empty - stops all tracks";
      }
      if (makeup(value.command)) {
        if (cleared) return "";
        snprintf(line,sizeof(line),"Makeup +%.1f dB%s",insertMap(insertCompressor,3,value.value),
                 value.value ? "  Clip risk":"");
        return line;
      }
      if (value.command==fxLST) return "Earlier - / Later +   +/-";
      if (send()) return cleared ? "" : number("Send   %d%%",int(std::lround(100*sendLevel())));
      if (sampleControl()) {
        if (cleared) return "";
        if (phrase>=0) for (int i=2;i>column;i--)
          if (chipnomadState->project.phrases[phrase].rows[row].fx[i].command==value.command)
            return number("Overridden by FX %d",i+1);
        if (value.command==fxSVL) return number("Level   %d / 127",volumeShown(value.value));
        const auto& s=*sample();
        if (!s.filterCharacter) return "Filter off - see Instr";
        int hz=s.filterCutoffHz;
        if (phrase>=0) for (auto f:chipnomadState->project.phrases[phrase].rows[row].fx)
          if (f.command==fxSCF) hz=int(filterCutoffFromControl(f.value));
        if (value.command==fxSCF) hz=int(filterCutoffFromControl(value.value));
        if (value.command==fxSRS)
          return number(hz>=15000 ? "%d Hz - try SCF 128" : "Near %d Hz",hz);
        return number("Cutoff   %d Hz",hz);
      }
      if (bipolar(value.command)) return value.command==fxSPT || value.command==fxPIT ?
        "Semitones   +/-":"Change sign   +/-";
      int n=value.value;
      switch (value.command) {
        case fxSLP: {
          static const char* modes[]={"Forward","Reverse","Loop","Ping pong","Loop fade","Ping pong fade"};
          return n<6?modes[n]:"";
        }
        case fxTBL: case fxTBX: return n==255?"Off":number("Table %d",n);
        case fxTHO: case fxTXH: return number("Table row %d",(n&15)+1);
        case fxTIC: case fxDEL: case fxOFF: case fxKIL: return number("%d ticks",n);
        case fxPAN: case fxTPN: return n==128?"Center":number(n<128?"Left %d":"Right %d",abs(n-128));
        case fxSSP: return number("Speed %d%%",n*500/255);
        default: return "";
      }
    }
    if (r==4) {
      if (send()) return "0%                100%";
      snprintf(line,sizeof(line),"%d                 %d",low,high);
      return line;
    }
    if (r>=5 && r<=8) {
      static const char* keys[]={"1","2","3","4","5","6","7","8","9","-","0","+"};
      return keys[(r-5)*3+c];
    }
    if (r==9) return "Backspace";
    if (r==10) return "Choose effect";
    if (r==11 && groove()) {
      int next=touch::fxValues::nextUsed(chipnomadState->project,value.value);
      return next>=0 ? number("Next used   %d",next):"";
    }
    if (r==12) return c ? (stops() && !cleared ? (pendingStop()?"Cancel":"Back"):"Preview"):"Clear FX";
    if (r==13 && !cleared && pendingStop())
      return value.command==fxGRV ? "Apply track stop":"Apply stop to all tracks";
    return "";
  }

  void tap(int r,int c) {
    if (help && r!=14) {
      help=false;
      if (numeric) return;
      value=beforeHelp;
      if (r!=13) return;
      // Use the same selection path as tapping the full name.
      r=helpRow;
      c=1;
    }
    if (numeric && r==1) { help=true; return; }
    if (!r || (r==14 && c==2)) { close(); return; }
    if (r==14) { transport(c); return; }
    if (!numeric) {
      if (r>=2 && r<=11 && top+r-2<count) {
        int item=entries[top+r-2];
        if (group<0) { list(item); return; }
        if (!c) {
          beforeHelp=value;
          helpRow=r;
          help=true;
          value={FXId(item),0};
          setLimits();
          return;
        }
        bool changed=value.command!=item;
        if (changed) {
          value={FX_ID_EMPTY,0};
          if (item==fxPAN || item==fxTPN) value.value=128;
          if (item==fxSVL || item==fxSCF) value.value=255;
          if (auto* s=sample()) {
            if (item==fxSVL) value.value=chipnomadState->project.instruments[instrument].volume;
            if (item==fxSCF) value.value=s->filterEnabled ? filterControlFromCutoff(s->filterCutoffHz) : 128;
            if (item==fxSRS) value.value=s->filterResonance;
          }
          if (item==fxSSP) value.value=51;
          if (item==fxDSN || item==fxRSN) value.value=sendGain::fromSlider(128,perceptual());
        }
        selectInstrumentFX(&value,FXId(item),instrument);
        if (value.command==item) editValue(changed);
        replaceDigit=true;
      } else if (r==12) top=std::clamp(top+(c?10:-10),0,std::max(0,count-1));
      else if (r==13) {
        if (group>=0) list(-1);
        else if (value.command<fxTotalCount) editValue();
      }
      return;
    }
    if (r==13 && !cleared && pendingStop()) { apply(true,true,true); return; }
    if (r==12 && c && stops() && !cleared) { close(); return; }
    if (r==11 && groove()) {
      int next=touch::fxValues::nextUsed(chipnomadState->project,value.value);
      if (next<0) return;
      value.value=next;
      replaceDigit=true;
    } else if (r>=5 && r<=8) {
      int key=(r-5)*3+c;
      if (key==9 || key==11) {
        negativeZero=false;
        value.value=std::clamp(display(value)+(key==9?-1:1),low,high);
        replaceDigit=true;
      } else {
        int next=(replaceDigit?0:10*abs(display(value)))+(key==10?0:key+1);
        if (display(value)<0 || negativeZero) next=-next;
        if (next<low || next>high) {
          screenMessage(MESSAGE_TIME,next<low?"Minimum %d":"Maximum %d",next<low?low:high);
          replaceDigit=true;
          return;
        }
        value.value=uint8_t(next);
        if (next) negativeZero=false;
        replaceDigit=false;
      }
    } else if (r==3 && bipolar(value.command)) {
      if (value.command==fxLST && !value.value) {
        negativeZero=!negativeZero;
        replaceDigit=true;
        return;
      }
      if (display(value)==-128) { screenMessage(MESSAGE_TIME,"Maximum 127"); return; }
      value.value=uint8_t(-display(value));
      replaceDigit=true;
    } else if (r==9) {
      negativeZero=value.command==fxLST && display(value)<0 && display(value)>-10;
      value.value=display(value)/10;
      replaceDigit=false;
    }
    else if (r==10) { list(-1); return; }
    else if (r==12 && !c) { clear(true); return; }
    else if (cleared && (r==2 || ((send() || sampleControl()) && r==3) || r==12)) {
      hearFX(phrase,row,instrument,{FX_ID_EMPTY,0},true,true);
      return;
    }
    else if (r==3 && (groove() || makeup(value.command))) return;
    else if (r!=2 && !((send() || sampleControl()) && r==3) && r!=12) { close(); return; }
    apply();
  }
};
static EffectEditor fxEditor;
