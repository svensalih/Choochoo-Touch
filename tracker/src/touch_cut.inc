// Sample Start detail. Row selection here only changes the reference waveform.
// All edits are in Batch and travel to the engine through normal Evolve preview.
struct CutEditor {
  int row=-1;
  double zoom=1,pan=0;
  char input[14]{};
  int fingers=0,handle=0,x=0,x2=0;
  int64_t first=0,second=0;
  double anchor=0,span=0,initialZoom=1;
  uint32_t origin=0;
};
static CutEditor cutEditor;
struct CutSource {
  const InstrumentSample* sample=nullptr;
  sampleMotion::Window base{},whole{};
  uint32_t count=0,index=0;
};
static CutSource cutSource(bool next=false,bool sliced=false) {
  auto& p=chipnomadState->project;
  const auto& ph=p.phrases[batchPhrase];
  const int n=ph.steps();
  for (int j=0;j<n;++j) {
    const int i=(std::max(0,cutEditor.row)+int(next)+j)%n;
    if (!batch.evolveStartRows.has(i)) continue;
    const auto& row=ph.rows[i];
    if (!evolveStartEligible(p,row)) continue;
    const auto& inst=p.instruments[row.instrument];
    const auto& s=inst.chip.sample;
    const uint32_t count=sampleDecodeSliceCount(s.slice);
    if ((sliced && !count) || (s.channels!=1 && s.channels!=2)) continue;
    const int transpose=barValue(p,p.song[batchSong][batchTrack],batchBar,true);
    const auto index=sampleMotion::originalIndex(s,inst,row,p.pitchTable.length,transpose);
    const auto base=sampleMotion::fromSample(s,count,index);
    const auto whole=sampleMotion::fromSample(s);
    if (!base.valid() || !whole.valid()) continue;
    if (i!=cutEditor.row) { cutEditor={}; cutEditor.row=i; }
    return {&s,base,whole,count,index};
  }
  return {};
}
static void layoutCut(EvolvePanel& panel) {
  using E=EvolvePanel;
  panel.cutHit=batch.startPlan.motion==2 && batch.startPlan.scope!=StartPattern::Current;
  const bool whole=batch.startPlan.scope==StartPattern::Whole;
  panel.cutUnits=whole ? (batch.startPlan.transient?4:3):batch.startPlan.scope==StartPattern::Current ? 2:1;
  panel.append(E::CutBack);
  panel.append(E::CutScope);
  if (whole) panel.append(E::CutType);
  while (panel.size<6) panel.append(E::CutGraph);
  if (panel.cutField) {
    for (int i=E::CutValue;i<=E::CutEnter;++i) panel.append(i);
    return;
  }
  panel.append(E::CutEdges);
  panel.append(E::CutUnit);
  if (batch.startPlan.transient) panel.append(E::CutSensitivity);
  for (int id:{E::CutMotion,E::CutMotion2,E::Start}) panel.append(id);
  if (!batch.startPlan.transient) panel.append(E::CutStatus);
  for (int id:{E::Switches,E::Apply,E::Transport}) panel.append(id);
}
static SampleCut cutHeard(const CutSource& src) {
  if (!src.sample || batch.evolveBypass) return {};
  const auto& status=chipnomadState->uiPlaybackStatus;
  const auto& reading=status.evolve[batchTrack];
  const auto& row=chipnomadState->project.phrases[batchPhrase].rows[cutEditor.row];
  SampleCut result{};
  if (batch.evolveFrozen && batch.startPlan.scope>=StartPattern::Chops)
    result=batch.heard[cutEditor.row];
  else if (evolveLive(status,batchTrack,batchPhrase) && reading.pattern==batch.evolveValues(true).range)
    result=reading.cuts[cutEditor.row];
  return sampleMotion::matches(*src.sample,row,result) ? result:SampleCut{};
}
static bool cutReady() {
  const auto& p=chipnomadState->project;
  const auto& ph=p.phrases[batchPhrase];
  for (int i=0;i<ph.steps();++i) if (batch.evolveStartRows.has(i)) {
    const auto id=ph.rows[i].instrument;
    if (id<PROJECT_MAX_INSTRUMENTS && p.instruments[id].type==InstrumentType::Sample &&
        sampleMotion::fromSample(p.instruments[id].chip.sample).valid() &&
        p.onsets[id].source!=sampleMotion::onsetSource(p.instruments[id].chip.sample)) return false;
  }
  return true;
}
static uint32_t cutBPM();
static int cutOnsets(const CutSource& src,uint32_t* markers) {
  const auto& p=chipnomadState->project;
  const auto& cfg=batch.startPlan;
  const auto& s=*src.sample;
  const auto id=p.phrases[batchPhrase].rows[cutEditor.row].instrument;
  const auto& bank=p.onsets[id];
  if (bank.source!=sampleMotion::onsetSource(s)) return -1;
  const auto area=sampleMotion::search(src.whole,cfg);
  const auto length=sampleMotion::duration(cfg.length,cfg.unit,cutBPM(),s.sampleRate,area.length());
  return int(sampleMotion::starts(bank,cfg,area,length,markers));
}
CutGraphData cutGraph() {
  const auto src=cutSource();
  if (!src.sample) return {};
  const auto& s=*src.sample;
  const auto& cfg=batch.startPlan;
  const bool local=cfg.scope==StartPattern::Current;
  auto area=local?src.base:src.whole;
  auto limits=area;
  if (local) {
    limits.first+=sampleMotion::currentFrame(cfg,cfg.low,area.length(),s.sampleRate);
    limits.last=area.first+sampleMotion::currentFrame(cfg,cfg.high,area.length(),s.sampleRate);
  } else if (cfg.scope==StartPattern::Chops) {
    if (!src.count || cfg.low>src.count) return {};
    limits.first=sampleMotion::fromSample(s,src.count,cfg.low-1).first;
    limits.last=sampleMotion::fromSample(s,src.count,std::min(src.count,cfg.high)-1).last;
  } else limits=sampleMotion::search(area,cfg);
  const auto heard=cutHeard(src);
  const auto len=std::max(1u,uint32_t(area.length()/cutEditor.zoom));
  const auto first=area.first+std::min(area.length()-len,uint32_t(cutEditor.pan*area.length()));
  CutGraphData graph{s.data,s.channels,first,first+len,limits.first,limits.last,heard.first,heard.last};
  if (cfg.scope==StartPattern::Chops)
    for (uint32_t i=1;i<src.count && i<128;++i)
      graph.boundaries[graph.count++]=sampleMotion::fromSample(s,src.count,i).first;
  if (cfg.transient) graph.count=std::max(0,cutOnsets(src,graph.boundaries));
  return graph;
}
static const char* cutFreezeLabel() {
  const auto& status=chipnomadState->uiPlaybackStatus;
  const auto& reading=status.evolve[batchTrack];
  const auto& p=chipnomadState->project;
  const auto& ph=p.phrases[batchPhrase];
  const bool live=evolveLive(status,batchTrack,batchPhrase) &&
      reading.pattern==batch.evolveValues(true).range;
  int count=0,total=0;
  for (int i=0;i<ph.steps();++i) {
    const auto& row=ph.rows[i];
    if (!batch.evolveStartRows.has(i) || !startSupports(p,row,batch.startPlan)) continue;
    ++total;
    if (live && reading.cuts[i].valid() && row.instrument<PROJECT_MAX_INSTRUMENTS &&
        sampleMotion::matches(p.instruments[row.instrument].chip.sample,row,reading.cuts[i])) ++count;
  }
  static char text[32];
  snprintf(text,sizeof(text),"Freeze %d/%d",count,total);
  return text;
}
static uint32_t cutBPM() {
  return uint32_t(std::max(1l,std::lround(25.*chipnomadState->project.tickRate)));
}
static double cutFactor(const CutSource& src,int field) {
  const auto& cfg=batch.startPlan;
  if (field==3) return cfg.unit?960.:1000.;
  if (cfg.scope==StartPattern::Current) return cfg.unit?100.:1000.;
  if (cfg.scope==StartPattern::Whole && src.sample) return 1000.*src.sample->sampleRate/src.whole.length();
  return 1.;
}
static const char* cutText(int id,int c) {
  using E=EvolvePanel;
  using P=StartPattern;
  static char buf[64];
  const auto& cfg=batch.startPlan;
  switch (id) {
    case E::CutType: return c?"Transient":"Free";
    case E::CutScope: return c==0?"Current":c==1?"All Chops":"Whole Sample";
    case E::CutMotion: return c==0?"Rotate":c==1?"Random":"Wander";
    case E::CutMotion2: return c==0?"Wave":c==1?"Together":cfg.eachHit?"Each hit":"Each cycle";
    case E::CutGraph: return "";
    case E::CutKeys1: case E::CutKeys2: case E::CutKeys3: return number("%d",3*(id-E::CutKeys1)+1+c);
    case E::CutKeys4: return c==0?".":c==1?"0":"Erase";
    case E::CutEnter: return c?"Set":"Cancel";
    case E::CutValue:
      snprintf(buf,sizeof(buf),"%s  %s_",evolvePanel.cutField==1?"From":evolvePanel.cutField==2?"To":"Length",cutEditor.input);
      return buf;
  }
  const auto src=cutSource();
  if (id==E::CutBack && !c) return "< Evolve";
  if (!src.sample) return id==E::CutStatus?"Check sample, FX or loop":"";
  const auto& s=*src.sample;
  const bool chops=cfg.scope==P::Chops;
  if (id==E::CutBack) {
    if (src.count) snprintf(buf,sizeof(buf),"Row %02d  Ch %u >",cutEditor.row+1,src.index+1);
    else snprintf(buf,sizeof(buf),"Row %02d >",cutEditor.row+1);
  } else if (id==E::CutSensitivity) {
    uint32_t markers[OnsetBank::capacity];
    const int n=cutOnsets(src,markers);
    if (n<0) return "Analysing sample...";
    if (!n) return number("Sensitivity %d%%  0 hits - Free",batch.sensitivity);
    snprintf(buf,sizeof(buf),"Sensitivity %d%%  %d hit%s",batch.sensitivity,n,n==1?"":"s");
  } else if (id==E::CutEdges) {
    const char* unit=chops?"":cfg.scope==P::Current && cfg.unit?"%":"ms";
    snprintf(buf,sizeof(buf),"%s %.*f%s",c?"To":"From",chops?0:2,(c?cfg.high:cfg.low)/cutFactor(src,c+1),unit);
  } else if (id==E::CutUnit) {
    if (chops) return number("Chops available  %d",src.count);
    if (cfg.scope==P::Current) return c?"% of chop":"ms";
    if (c==3) return "Natural";
    if (c) return c==1?"Beats":"ms";
    if (cfg.natural) return "Length";
    snprintf(buf,sizeof(buf),"Length %.3g",cfg.length/cutFactor(src,3));
  } else if (id==E::CutStatus) {
    if (batch.evolveBypass) return "Start bypassed";
    if (chops && cfg.low>src.count) return "Row outside chop range";
    const auto heard=cutHeard(src);
    const char* kind=batch.evolveFrozen?"Held":"Last";
    if (cfg.scope==P::Whole) {
      const auto a=sampleMotion::search(src.whole,cfg);
      if (!a.valid()) return "Widen range";
      if (!cfg.natural && sampleMotion::duration(cfg.length,cfg.unit,cutBPM(),s.sampleRate,a.length())>=a.length())
        return "One position - shorten";
    }
    if (!heard.valid()) return batch.evolveFrozen ? "No hit - original":"Play to hear this row";
    if (chops) snprintf(buf,sizeof(buf),"%s  Chop %u",kind,sampleMotion::sliceAt(s,heard.first)+1);
    else snprintf(buf,sizeof(buf),"%s  %.2f ms  +%.1f",kind,1000.*(double(heard.first)-src.whole.first)/s.sampleRate,
                  1000.*(heard.last-heard.first)/s.sampleRate);
  } else return "";
  return buf;
}
static bool cutFocus(int id,int c) {
  using E=EvolvePanel;
  const auto& cfg=batch.startPlan;
  return (id==E::CutType && c==int(cfg.transient!=0)) ||
    (id==E::CutScope && int(cfg.scope?cfg.scope:1)==c+1) ||
    (id==E::CutMotion && cfg.motion==c+1) || (id==E::CutMotion2 && c<2 && cfg.motion==c+4) ||
    (id==E::CutUnit && (cfg.scope==StartPattern::Whole ? c==(cfg.natural?3:cfg.unit?1:2):
      cfg.scope==StartPattern::Current && c==cfg.unit));
}
static void cutChanged() {
  batch.evolveBypass=false;
  rhythmDirty=true;
  touchInvalidate();
}
static void cutEdge(int side,uint32_t v) {
  auto& cfg=batch.startPlan;
  const bool whole=cfg.scope==StartPattern::Whole;
  if (side==1) cfg.low=std::clamp(v,uint32_t(cfg.scope==StartPattern::Chops),cfg.high-whole);
  else cfg.high=std::max(v,std::max(1u,cfg.low+whole));
  cutChanged();
}
static void cutTap(int id,int c) {
  using E=EvolvePanel;
  using P=StartPattern;
  auto& cfg=batch.startPlan;
  int& field=evolvePanel.cutField;
  if (id==E::CutBack) {
    field=0;
    if (c) cutSource(true,batch.startPlan.scope==P::Chops);
    else evolvePanel.cutOpen=false;
    return;
  }
  if (batch.evolveFrozen && (id!=E::CutScope || c+1!=cfg.scope)) {
    screenMessage(MESSAGE_TIME,"Unfreeze to edit");
    return;
  }
  if (id==E::CutScope && !evolvePanel.cutOpen) cutEditor={};
  auto src=cutSource(false,id==E::CutScope && c==1);
  if (!src.sample) {
    if (id==E::CutScope) screenMessage(MESSAGE_TIME,c==1?"Make chops first":"No playable sample");
    return;
  }
  if (id==E::CutScope) {
    evolvePanel.cutOpen=true;
    field=0;
    cutEditor.zoom=1;
    cutEditor.pan=0;
    if (cfg.scope==c+1) return;
    if (c==0) cfg={0,uint32_t(cfg.scope?10000:batch.evolveStartMs*1000),0,P::Current,5,100,0,0};
    if (c==1) cfg={1,src.count,0,P::Chops,2,100,0,1};
    if (c==2) cfg={0,1000000,480,P::Whole,2,100,1,1};
    batch.evolveStartMs=100;
  } else if (id==E::CutType) {
    field=0;
    if (c==int(cfg.transient!=0)) return;
    cfg.transient=c ? uint8_t(batch.sensitivity+1):0;
    cfg.natural=c;
  } else if (id==E::CutEdges || (id==E::CutUnit && !c && cfg.scope==P::Whole)) {
    field=id==E::CutEdges ? 1+c:3;
    cutEditor.input[0]=0;
    return;
  } else if (id>=E::CutKeys1 && id<=E::CutKeys4) {
    auto& t=cutEditor.input;
    auto n=strlen(t);
    if (id==E::CutKeys4 && c==2) { if (n) t[n-1]=0; }
    else if (n+1<sizeof(t)) {
      const char k=cutText(id,c)[0];
      if (k=='.' && (strchr(t,'.') || cfg.scope==P::Chops)) return;
      t[n]=k;
      t[n+1]=0;
    }
    return;
  } else if (id==E::CutEnter && field) {
    if (!c || !*cutEditor.input) { field=0; return; }
    const auto v=uint32_t(std::clamp(std::round(std::atof(cutEditor.input)*cutFactor(src,field)),0.,double(UINT32_MAX)));
    if (field==3) {
      cfg.natural=0;
      cfg.length=std::clamp(v,1u,cfg.unit?15360u:UINT32_MAX);
    }
    else {
      auto max=cfg.scope==P::Chops ? src.count:cfg.scope==P::Whole ? 1000000u:cfg.unit ? 10000u:UINT32_MAX;
      cutEdge(field,std::min(v,max));
    }
    field=0;
  } else if (id==E::CutUnit) {
    if (cfg.scope==P::Chops) return;
    if (c==3 && cfg.transient) { cfg.natural=1; cutChanged(); return; }
    const bool unit=c==1;
    if (unit==cfg.unit && !cfg.natural) return;
    if (cfg.natural) {
      cfg.natural=0;
      if (unit==cfg.unit) { cutChanged(); return; }
    }
    if (cfg.scope==P::Whole) {
      const double scale=double(cutBPM())/625000.;
      cfg.length=uint32_t(std::clamp(std::round(unit ? cfg.length*scale:cfg.length/scale),1.,unit?15360.:double(UINT32_MAX)));
    } else {
      const double scale=double(src.sample->sampleRate)/(100.*src.base.length());
      auto convert=[&](uint32_t v){return uint32_t(std::clamp(std::round(unit?v*scale:v/scale),0.,unit?10000.:double(UINT32_MAX)));};
      cfg.low=convert(cfg.low);
      cfg.high=std::max(1u,convert(cfg.high));
    }
    cfg.unit=unit;
  } else if (id==E::CutMotion || id==E::CutMotion2) {
    if (id==E::CutMotion2 && c==2) cfg.eachHit=!cfg.eachHit;
    else {
      cfg.motion=(id==E::CutMotion?1:4)+c;
      cfg.eachHit=cfg.motion==2 && cfg.scope!=P::Current;
    }
  } else return;
  cutChanged();
}

// Drag either grip. Away from the grips, pinch around the midpoint or pan.
// Deltas are relative to the original boundary, so grabbing off-centre
// doesn't move the marker on finger-down.
static bool cutContact(Contact event,int64_t finger,int x,int y,int w,int h) {
  auto& g=cutEditor;
  const Surface view{w,h,Page::batch,Dock::closed};
  const auto rail=waveArea(w);
  const int top=view.y(evolvePanel.rowFor(EvolvePanel::CutGraph));
  if (event==Contact::down && !g.fingers && (y<top || y>=view.y(6))) return false;
  auto fraction=[&](int pixel){return std::clamp(double(pixel-rail.left)/rail.width,0.,1.);};
  if (event==Contact::down) {
    if (!g.fingers) {
      const auto a=cutGraph();
      if (!a.pcm || a.first>=a.last) return true;
      auto dist=[&](uint32_t frame){return std::abs(x-rail.left-rail.width*(double(frame)-a.first)/(a.last-a.first));};
      const double l=dist(a.left),r=dist(a.right);
      g.handle=std::min(l,r)>rail.grip?0:std::abs(l-r)<rail.grip/2 ? (y<(top+view.y(6))/2?1:2):l<r?1:2;
      g.origin=g.handle==1?a.left:a.right;
      g.x=x;
      g.first=finger;
      g.anchor=g.pan+fraction(x)/g.zoom;
      g.fingers=1;
    } else if (g.fingers==1) {
      g.second=finger;
      g.x2=x;
      g.fingers=2;
      g.handle=0;
      g.span=std::max(4,std::abs(x-g.x));
      g.initialZoom=g.zoom;
      g.anchor=g.pan+fraction((x+g.x)/2)/g.zoom;
    }
    return true;
  }
  if (!g.fingers) return false;
  if (finger!=g.first && (g.fingers==1 || finger!=g.second)) return true;
  if (event==Contact::up) {
    if (--g.fingers) {
      if (finger==g.first) { g.first=g.second; g.x=g.x2; }
      g.anchor=g.pan+fraction(g.x)/g.zoom;
    }
    return true;
  }
  if (g.fingers==2 || !g.handle) {
    (finger==g.first?g.x:g.x2)=x;
    if (g.fingers==2) g.zoom=std::clamp(g.initialZoom*std::abs(g.x-g.x2)/g.span,1.,512.);
    g.pan=std::clamp(g.anchor-fraction(g.fingers==2?(g.x+g.x2)/2:g.x)/g.zoom,0.,1.-1./g.zoom);
    touchInvalidate();
  } else if (!batch.evolveFrozen && !evolvePanel.cutField) {
    const auto src=cutSource();
    if (!src.sample) return true;
    const auto scope=batch.startPlan.scope;
    auto area=scope==StartPattern::Current ? src.base:src.whole;
    const auto frame=uint32_t(std::clamp(std::round(double(g.origin)+double(x-g.x)*area.length()/g.zoom/rail.width),
                                          double(area.first),double(area.last)));
    if (scope==StartPattern::Chops) {
      if (src.count) cutEdge(g.handle,1+sampleMotion::sliceAt(*src.sample,frame-(g.handle==2 && frame>area.first)));
    } else if (scope==StartPattern::Whole || batch.startPlan.unit) {
      cutEdge(g.handle,sampleMotion::scale(frame-area.first,scope==StartPattern::Whole?1000000:10000,area.length()));
    } else {
      cutEdge(g.handle,uint32_t(std::min(double(UINT32_MAX),std::round(1.e6*(frame-area.first)/src.sample->sampleRate))));
    }
  }
  return true;
}
