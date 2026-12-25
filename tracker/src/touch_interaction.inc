// Track setting, independent of both insert slots. Keep editing and audition
// local until Apply. The audio thread owns both playback histories.
struct InteractionEditor {
  int track=0;
  InteractionLink draft{};
  bool bypass=false;
  int level=0, decision=0;

  bool allowed(int source) const {
    auto& p=chipnomadState->project;
    return p.grooveSettings.canInteract(track,source,p.tracksCount);
  }
  static int sourceAt(int r,int c) { return (r-3)*4+c+1; }
  void audition() const {
    chipnomadInteractionPreview(chipnomadState,track,draft,bypass);
  }
  void open(int t) {
    track=t;
    draft=chipnomadState->project.grooveSettings.interaction[t];
    if (!draft.source) draft={0,60,3,0};
    level=decision=0;
    bypass=false;
    interactionOpen=true;
    audition();
  }
  void cancel() {
    if (interactionOpen) chipnomadInteractionPreview(chipnomadState,-1,{});
    interactionOpen=false;
  }
  void apply() {
    auto& stored=chipnomadState->project.grooveSettings.interaction[track];
    const InteractionLink link=draft.source ? draft:InteractionLink{};
    if (link==stored) { cancel(); return; }
    if (link.source && !allowed(link.source)) return;
    EditHistoryScope edit("Interaction");
    if (!editHistoryCapture(EditObject::groove)) return;
    stored=link;
    projectModified=1;
    chipnomadInteractionPreview(chipnomadState,track,link,false,true);
    appPublishProjectEdit();
    interactionOpen=false;
  }
  bool poll() {
    const auto* status=chipnomadGetPlaybackStatus(chipnomadState);
    const int value=status->interactionLevel[track];
    const int next=status->interactionDecision[track];
    if (value==level && next==decision) return false;
    level=value;
    decision=next;
    return true;
  }
  bool focus(int r,int c) const {
    if (r==3 || r==4) return sourceAt(r,c)==draft.source;
    if (r==6 && draft.source) return c==draft.activity;
    return (r==5 && !draft.source) || (r==12 && bypass);
  }
  const char* text(int r,int c) const {
    static char line[64];
    if (r==2) {
      snprintf(line,sizeof(line),"Source for T%d",track+1);
      return line;
    }
    if (r==3 || r==4) {
      const int source=sourceAt(r,c);
      return allowed(source) ? trackLabel(source-1):"-";
    }
    if (r==5) return "Source Off";
    if (r==14) return c ? "Apply":"Cancel";
    if (!draft.source) {
      auto& p=chipnomadState->project;
      for (int i=0;i<p.tracksCount;++i) {
        if (p.grooveSettings.interaction[i].source==track+1) {
          if (r==7) {
            snprintf(line,sizeof(line),"T%d already drives T%d",track+1,i+1);
            return line;
          }
          return r==8 ? "Unlink there first":"";
        }
      }
      if (r==7) return "Choose a source above";
      if (r==9) return "Use another track";
      if (r==10) return "to shape these hits";
      return "";
    }
    if (r==6) return c ? "Activity":"Velocity";
    if (r==7) snprintf(line,sizeof(line),draft.activity ? "Thinning  %d%%":"Max reduction  %d%%",draft.amount);
    else if (r==8) {
      static const char* time[]={"0.25 beat","0.5 beat","1 beat","2 beats","4 beats"};
      snprintf(line,sizeof(line),"Recovery  %s",time[draft.recovery]);
    } else if (r==9) snprintf(line,sizeof(line),"T%d > T%d",draft.source,track+1);
    else if (r==10 && draft.activity) {
      if (decision==InteractionLink::rest) return "Last hit  Rest";
      if (decision==InteractionLink::played || decision==InteractionLink::needTwo)
        return "Last hit  Played";
      return "Last hit  --";
    }
    else if (r==10 && level) snprintf(line,sizeof(line),"Last hit  %d%%",level-1);
    else if (r==10) return "Last hit  --";
    else if (r==11 && draft.activity)
      return decision==InteractionLink::needTwo ? "Need 2 hits":"Weak hits rest first";
    else if (r==11) return "One-shots and chops";
    else if (r==12) return bypass ? "Bypassed":"Bypass";
    else return "";
    return line;
  }
  void tap(int r,int c) {
    if (r==14) { if (c) apply(); else cancel(); return; }
    if (r==12 && draft.source) bypass=!bypass;
    else if (r==6 && draft.source) {
      draft.activity=uint8_t(c);
      bypass=false;
    } else if (r==5 || r==3 || r==4) {
      const int next=r==5 ? 0:sourceAt(r,c);
      if (next && !allowed(next)) return;
      if (draft.source!=next) level=decision=0;
      draft.source=uint8_t(next);
      bypass=false;
    } else return;
    audition();
  }
  int slider(int r) const {
    if (!draft.source) return -1;
    if (r==7) return scale(draft.amount,101,255);
    if (r==8) return scale(draft.recovery,5,255);
    return -1;
  }
  bool adjust(int r,int x,int width) {
    if (slider(r)<0) return false;
    const int inset=trackFXInset(width);
    const int value=scale(x-inset,width-2*inset,r==7 ? 100:4);
    if (r==7) draft.amount=uint8_t(value);
    else draft.recovery=uint8_t(value);
    bypass=false;
    audition();
    return true;
  }
};
