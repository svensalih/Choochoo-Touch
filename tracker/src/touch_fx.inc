// One temporary chooser for all three native effect slots.
struct EffectEditor {
  int phrase=-1,row=0,column=0,group=-1,top=0,count=0;
  uint8_t instrument=EMPTY_VALUE_8;
  int entries[fxTotalCount]{};
  FXCell value{FX_ID_EMPTY,0};
  bool cleared=false,numeric=false,replaceDigit=true;

  int low=0,high=255;
  void editValue(bool changed=false) {
    cleared=false;
    numeric=true;
    replaceDigit=true;
    touchFXLimits(instrument,value.command,low,high);
    if (changed) apply();
    else hearFX(phrase,row,instrument,value,true,true);
  }

  void close() {
    silence();
    phrase=-1;
    touchInvalidate();
  }

  void apply(bool start=true,bool finish=true) {
    FXCell cell=value;
    cell.value=std::clamp(int(cell.value),low,high);
    auto old=chipnomadState->project.phrases[phrase].rows[row].fx[column];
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
    if (phrase>=0) hearFX(phrase,row,instrument,cell,start,finish);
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
        cleared=replaceDigit=true;
      } else close();
    } else screenMessage(MESSAGE_TIME_ERROR,"Cannot edit this step");
    touchInvalidate();
  }

  void open(int step,int lane,int taps) {
    phrase=touchPhraseIndex();
    if (phrase<0) return;
    row=step;
    column=lane;
    tools=Dock::closed;
    touchSelectStep(row,0);
    stepField=0;
    value=chipnomadState->project.phrases[phrase].rows[row].fx[column];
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
    const char* name=touchFXName(instrument,cmd);
    int length=name?int(strcspn(name,"\r\n")):0;
    snprintf(line,sizeof(line),"%s  %.*s",fxNames[cmd].name,std::min(length,28),name?name:"");
    return line;
  }

  const char* text(int r,int c) const {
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
        return group<0?fxGroups[entries[i]].name:title(entries[i]);
      }
      if (r==12) return !c?(top?"Previous":""):(top+10<count?"Next":"");
      if (r==13) return group>=0?"< Groups":value.command<fxTotalCount?"Edit current value":"";
      return "";
    }
    if (r==1) return title(value.command);
    if (r==2 && cleared) return "Cleared - adjust to set";
    if (r==2) return number("Value    %d",value.value);
    if (r==3) {
      int n=value.value;
      switch (value.command) {
        case fxSLP: {
          static const char* modes[]={"Forward","Reverse","Loop","Ping pong","Loop fade","Ping pong fade"};
          return n<6?modes[n]:"";
        }
        case fxSPT: return number("%+d semitones",int(int8_t(n)));
        case fxTBL: case fxTBX: return n==255?"Off":number("Table %d",n);
        case fxTHO: case fxTXH: return number("Table row %d",(n&15)+1);
        case fxTIC: case fxDEL: case fxOFF: case fxKIL: return number("%d ticks",n);
        case fxPAN: case fxTPN: return n==128?"Center":number(n<128?"Left %d":"Right %d",abs(n-128));
        case fxSSP: return number("Speed %d%%",n*500/255);
        default: return "";
      }
    }
    if (r==4) {
      snprintf(line,sizeof(line),"%d                 %d",low,high);
      return line;
    }
    if (r>=5 && r<=8) {
      static const char* keys[]={"1","2","3","4","5","6","7","8","9","-","0","+"};
      return keys[(r-5)*3+c];
    }
    if (r==9) return "Backspace";
    if (r==10) return "Choose effect";
    if (r==12) return c?"Preview":"Clear FX";
    return "";
  }

  void tap(int r,int c) {
    if (!r || (r==14 && c==2)) { close(); return; }
    if (r==14) { transport(c); return; }
    if (!numeric) {
      if (r>=2 && r<=11 && top+r-2<count) {
        int item=entries[top+r-2];
        if (group<0) { list(item); return; }
        bool changed=value.command!=item;
        if (changed) {
          value={FX_ID_EMPTY,0};
          if (item==fxPAN || item==fxTPN) value.value=128;
          if (item==fxSVL || item==fxSCF) value.value=255;
          if (item==fxSSP) value.value=51;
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
    if (r>=5 && r<=8) {
      int key=(r-5)*3+c;
      if (key==9 || key==11) {
        value.value=std::clamp(int(value.value)+(key==9?-1:1),low,high);
        replaceDigit=true;
      } else {
        int next=(replaceDigit?0:10*value.value)+(key==10?0:key+1);
        if (next<=high) value.value=next;
        else screenMessage(MESSAGE_TIME,"Maximum %d",high);
        replaceDigit=false;
      }
    } else if (r==9) { value.value/=10; replaceDigit=false; }
    else if (r==10) { list(-1); return; }
    else if (r==12 && !c) { clear(true); return; }
    else if (cleared && (r==2 || r==12)) {
      hearFX(phrase,row,instrument,{FX_ID_EMPTY,0},true,true);
      return;
    }
    else if (r!=2 && r!=12) { close(); return; }
    apply();
  }
};
static EffectEditor fxEditor;
