#include "touch_interaction.inc"

// Two existing insert slots per track. Only expose modules with a complete
// touch editor here. Never replace a different module just by visiting it.
struct TrackFXEditor {
  InteractionEditor interaction;
  int track=0, slot=0;
  bool removing=false;

  static bool supported(int m) { return m==insertSaturation || m==insertBitcrusher; }
  static int trackAt(int r,int c) { return (r-2)*4+c; }
  void open(int bank,int selected) {
    track=selected>=bank && selected<bank+4 ? selected:bank;
    if (track>=chipnomadState->project.tracksCount) track=0;
    slot=0;
    removing=false;
    trackFXOpen=true;
  }
  InsertConfig& config() const { return chipnomadState->project.trackInserts[track][slot]; }
  int slider(int r) const {
    if (interactionOpen) return interaction.slider(r);
    const auto& fx=config();
    if (r<6 || r>9 || !supported(fx.module)) return -1;
    return scale(fx.values[r-6],insertParameterMaximum(fx.module,r-6)+1,255);
  }
  bool focus(int r,int c) const {
    if (interactionOpen) return interaction.focus(r,c);
    if (r==2 || r==3) return trackAt(r,c)==track;
    if (r==4) return c==slot;
    return r==13 && c==0 && config().bypass;
  }
  const char* text(int r,int c) const {
    if (interactionOpen) return interaction.text(r,c);
    static char line[64];
    if (r==12) {
      const int source=chipnomadState->project.grooveSettings.interaction[track].source;
      if (!source) return "Interaction";
      snprintf(line,sizeof(line),"Interaction  T%d > T%d",source,track+1);
      return line;
    }
    if (r==2 || r==3) return trackLabel(trackAt(r,c));
    const auto& fx=config();
    if (r==4) {
      auto& item=chipnomadState->project.trackInserts[track][c];
      snprintf(line,sizeof(line),"%d %s%s",c+1,item.bypass?"- ":"",
               item.module ? insertDescriptor(item.module).name:"Empty");
      return line;
    }
    if (r==14) return c==0 ? (editHistoryCanUndo()?"Undo":""):
                       c==1 ? (editHistoryCanRedo()?"Redo":""):"Done";
    if (!fx.module) {
      if (r==5) return "Choose track effect";
      if (r==6) return "Saturation";
      if (r==7) return "Bitcrusher";
      return "";
    }
    if (!supported(fx.module)) return r==6 ? "Edit in Mixer > More":"";
    const bool crush=fx.module==insertBitcrusher;
    if (r==5) return fx.bypass ? "Bypassed" : "Drag to adjust";
    if (r>=6 && r<=9) {
      int i=r-6;
      float v=insertMap(fx.module,i,fx.values[i]);
      const auto& d=insertDescriptor(fx.module);
      if (crush && i<2) {
        char value[24];
        insertDescribe(value,sizeof(value),fx.module,i,fx.values[i]);
        snprintf(line,sizeof(line),"%s   %s",d.parameters[i].name,value);
      } else if (i==3) snprintf(line,sizeof(line),"Mix   %.1f%%",v*100);
      else if (i==(crush?2:1)) snprintf(line,sizeof(line),"Tone   %.0f Hz",v);
      else snprintf(line,sizeof(line),"%s   %+.1f dB",d.parameters[i].name,v);
      return line;
    }
    if (r==10) return crush ? "Fewer bits add grit":
      fx.values[2]>128 ? "Boost can clip" : "Drive adds harmonics";
    if (r==11) return crush ? "1x keeps the full rate":"Level sets wet volume";
    if (r==13) return c ? (removing?"Confirm remove":"Remove") : (fx.bypass?"Enable":"Bypass");
    return "";
  }

  static constexpr int selectModule=-1, toggleBypass=-2;
  void change(int parameter,int value) {
    auto& fx=config();
    EditHistoryScope edit("Track FX");
    if (!editHistoryCapture(EditObject::trackInsert,track*2+slot)) return;
    if (parameter==selectModule) selectTouchTrackInsert(&fx,value);
    else if (parameter==toggleBypass) fx.bypass=!fx.bypass;
    else insertEdit(&fx,parameter,value);
    projectModified=1;
    appPublishProjectEdit();
  }
  void tap(int r,int c) {
    if (interactionOpen) { interaction.tap(r,c); return; }
    const bool confirm=removing;
    removing=false;
    if (r==12) { interaction.open(track); return; }
    if (r==2 || r==3) {
      int t=trackAt(r,c);
      if (t<chipnomadState->project.tracksCount) track=t;
    } else if (r==4) slot=c;
    else if (r==14) {
      if (c==2) trackFXOpen=false;
      else if (c ? editHistoryRedo():editHistoryUndo()) appPublishProjectEdit();
    } else if (!config().module && (r==6 || r==7))
      change(selectModule,r==6 ? insertSaturation:insertBitcrusher);
    else if (r==13 && supported(config().module)) {
      if (!c) change(toggleBypass,0);
      else if (confirm) change(selectModule,insertOff);
      else removing=true;
    }
  }
  bool adjust(int r,int x,int width,bool finish) {
    if (interactionOpen) return interaction.adjust(r,x,width);
    if (slider(r)<0) return false;
    removing=false;
    int i=r-6;
    const int inset=trackFXInset(width);
    int value=scale(x-inset,width-2*inset,insertParameterMaximum(config().module,i));
    editHistoryGesture(!finish);
    if (value!=config().values[i]) change(i,value);
    if (finish) editHistoryGesture(false);
    return true;
  }
};
