// Included after touch_tracker.inc. A picker has one destination. Browsing,
// auditioning and opening another existing source never place a reference.
static bool openArrangement(Page from,int r,int c) {
  if (!gridRow(from,tools,r) || !((from==Page::song && c) || (from==Page::chain && c==1)))
    return false;
  auto& p=chipnomadState->project;
  bool phrase=from==Page::chain;
  int row=r-gridFirst(from,tools)+(phrase ? chainTop:songTop);
  int track=phrase ? *pSongTrack:songTrack(bank,c);
  int song=phrase ? *pSongRow:row;
  int bar=phrase ? row:0;
  // The legacy simplified append cell can already be labelled Paste.
  if (phrase && appendTarget(bar)) return false;
  if (!arrangement.open(p,phrase,song,track,bar)) return false;
  if (!phrase) {
    if (*pSongTrack!=track || *pSongRow!=song) *pChainRow=chainTop=chainField=0;
    touchSelectSong(song,track);
    restoreSound(track);
  } else {
    *pChainRow=bar;
    chainField=0;
  }
  tools=Dock::closed;
  silence();
  touchInvalidate();
  return true;
}

static const char* arrangementText(int r,int c) {
  const auto& a=arrangement;
  const auto& p=chipnomadState->project;
  static char text[80];
  if (r==1) {
    if (a.phrase && a.parent!=EMPTY_VALUE_16)
      snprintf(text,sizeof(text),"Phrases   Ch %d%s   Row %02d",a.parent,a.sharedParent?" shared":"",a.bar+1);
    else snprintf(text,sizeof(text),"%s   T%d   Row %02d",a.phrase?"Phrases":"Chains",a.track+1,a.song+1);
    return text;
  }
  if (a.choosingRest) {
    if (r==2) return "Rest length";
    if (r==14) return "Cancel";
    int n=restChoice(r,c);
    return n ? number(n==1 ? "%d bar":"%d bars",n):"";
  }
  if (r==2) {
    if (c==2 && a.canRest()) {
      if (!a.suggestedSteps) return "Rest...";
      if (!a.suggestedRest) return number("Rest %d steps",a.suggestedSteps);
      return number(a.suggestedRest==1 ? "Rest %d bar":"Rest %d bars",a.suggestedRest);
    }
    if (c==1) return "Number";
    if (a.original==EMPTY_VALUE_16) return c ? "":a.phrase ? "New phrase":"New chain";
    return number(c ? "Clear %d":"Edit %d",a.original);
  }
  if (r==13) {
    if (a.unplaced>=0) return number("Place %d here & edit",a.unplaced);
    return "Tap play   2x place   Hold edit";
  }
  if (r==14) return c==2 ? "Cancel":c ? "Stop":a.selected>=0 ? number("Name %d",a.selected):"";
  int id=a.idAt(r);
  if (id<0) return r==5 && !a.count ? (a.phrase?"No phrases yet":"No chains yet"):"";
  const auto& source=a.items[a.top+r-3].source;
  char where[16]="--";
  if (source.track>=0) snprintf(where,sizeof(where),"T%d",source.track+1);
  const char* label=a.name(p,id);
  int bars=a.phrase ? 1:Arrangement::bars(p,id);
  if (!*label) {
    // Prefer a named instrument to a generic label for old projects.
    for (int i=0;i<bars && !*label;++i) {
      int ph=a.phrase ? id:barValue(p,id,i);
      if (!a.phrase && !i && *p.phrases[ph].name) label=p.phrases[ph].name;
      if (*label) break;
      for (const auto& step:p.phrases[ph].rows)
        if (step.instrument<PROJECT_MAX_INSTRUMENTS && *p.instruments[step.instrument].name) {
          label=p.instruments[step.instrument].name;
          break;
        }
    }
  }
  if (!*label) label=a.phrase ? "Phrase":"Chain";
  char length[16];
  int steps=a.phrase ? p.phrases[id].steps():Arrangement::chainSteps(p,id);
  if (!a.phrase && steps%16==0) snprintf(length,sizeof(length),"%d %s",steps/16,steps==16 ? "bar":"bars");
  else snprintf(length,sizeof(length),"%d steps",steps);
  snprintf(text,sizeof(text),"%c%02d %-15.15s %s %s",id==a.original?'>':' ',id,label,where,length);
  return text;
}

static void editArrangementSource(Arrangement::Source source) {
  bool phrase=arrangement.phrase;
  closeArrangement();
  touchSelectSong(source.song,source.track);
  bank=source.track/4*4;
  songTop=std::clamp(songTop,std::max(0,source.song-closedRows(Page::song)+1),source.song);
  *pChainRow=source.bar;
  chainTop=std::max(0,source.bar-closedRows(Page::chain)+1);
  chainField=0;
  restoreSound(source.track);
  switchLevel(phrase ? Page::chain:Page::song,phrase ? 2:1);
}

static void placeArrangement(int id,bool create=false,bool edit=false) {
  auto& a=arrangement;
  auto& p=chipnomadState->project;
  if (!a.matches(p,*pSongRow,*pSongTrack,*pChainRow)) { closeArrangement(); return; }
  if (!create && id==a.original) { closeArrangement(); return; }
  bool ok=false;
  if (a.phrase) {
    ok=id==EMPTY_VALUE_16 && !create ? writeBar(p,a.parent,a.bar,false,id):
       a.placePhrase(p,id,create);
  } else {
    ok=create ? openCell(&p,a.song,a.track).created:touchAssignSong(a.song,a.track,id);
    if (ok) *pChainRow=chainTop=chainField=0;
  }
  if (!ok) {
    screenMessage(MESSAGE_TIME_ERROR,"No free chain or phrase");
    return;
  }
  projectModified=1;
  appPublishProjectEdit();
  if (edit) editArrangementSource({a.song,a.track,a.bar});
  else closeArrangement();
  currentScreen->fullRedraw();
}

static void arrangementGesture(int row,int taps) {
  auto& a=arrangement;
  const auto& p=chipnomadState->project;
  int id=a.idAt(row);
  if (id<0 || !a.matches(p,*pSongRow,*pSongTrack,*pChainRow)) return;
  auto source=a.items[a.top+row-3].source;
  a.selected=id;
  a.unplaced=-1;
  if (taps==2) placeArrangement(id);
  else if (taps==3) {
    if (source.song>=0) editArrangementSource(source);
    else { stopArrangement(); a.unplaced=id; }
  } else if (!a.phrase && !Arrangement::bars(p,id)) {
    stopArrangement();
    screenMessage(MESSAGE_TIME,"No first phrase");
  } else {
    int transpose=a.phrase && a.parent!=EMPTY_VALUE_16 ? barValue(p,a.parent,a.bar,true):0;
    a.listening=chipnomadAuditionReference(chipnomadState,a.track,a.phrase,id,transpose);
  }
  touchInvalidate();
}

static void chooseRest(int n) {
  auto& a=arrangement;
  auto& p=chipnomadState->project;
  if (!a.canRest() || !a.matches(p,*pSongRow,*pSongTrack,*pChainRow)) return;
  stopArrangement();
  if (!n) {
    a.choosingRest=true;
    touchInvalidate();
    return;
  }
  if (!a.placeRestSteps(p,n)) {
    screenMessage(MESSAGE_TIME_ERROR,"No free chain or phrases");
    return;
  }
  *pChainRow=chainTop=chainField=0;
  projectModified=1;
  appPublishProjectEdit();
  closeArrangement();
  currentScreen->fullRedraw();
}

static void arrangementTap(int r,int c) {
  auto& a=arrangement;
  if (a.choosingRest) {
    if (r==14) closeArrangement();
    else if (int n=restChoice(r,c)) chooseRest(n*16);
  } else if (r==2) {
    if (c==1) {
      stopArrangement();
      androidStorage(a.phrase ? 12:11,a.original==EMPTY_VALUE_16 ? "":number("%d",a.original));
    } else if (c==2 && a.canRest()) chooseRest(a.suggestedSteps);
    else if (c==2) placeArrangement(EMPTY_VALUE_16);
    else if (a.original==EMPTY_VALUE_16) placeArrangement(0,true);
    else editArrangementSource({a.song,a.track,a.bar});
  } else if (r==14) {
    if (c==2) closeArrangement();
    else if (c==1) { chipnomadQueuePlaybackStop(chipnomadState); a.listening=false; }
    else if (a.selected>=0) {
      stopArrangement();
      androidStorage(a.phrase ? 10:9,a.name(chipnomadState->project,a.selected));
    }
  } else if (r==13 && a.unplaced>=0) placeArrangement(a.unplaced,false,true);
  else if (a.idAt(r)>=0) arrangementGesture(r,1);
  touchInvalidate();
}

static void arrangementDialog(int action,const std::string& value) {
  auto& a=arrangement;
  auto& p=chipnomadState->project;
  const int expected=action>=11 ? (a.phrase ? 12:11):(a.phrase ? 10:9);
  if (!a.matches(p,*pSongRow,*pSongTrack,*pChainRow) || action!=expected) return;
  if (action>=11) {
    if (value.empty() || value.size()>4 || value.find_first_not_of("0123456789")!=std::string::npos) return;
    int id=std::atoi(value.c_str());
    if (id<a.limit()) placeArrangement(id);
  } else if (value!=a.name(p,a.selected)) {
    if (a.rename(p,a.selected,value.c_str())) projectModified=1;
    else screenMessage(MESSAGE_TIME_ERROR,"Cannot rename");
  }
  touchInvalidate();
}
