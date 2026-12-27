// Included in namespace touch. Own a contact until release, even if a hold
// changes the controls beneath it. Never send a pinch release as a cell tap.
static ProjectTapTempo beatTaps;
static int bpmDraft=-1;
static unsigned digitTime;

static int currentBpm() { return int(chipnomadState->project.tickRate*2.5f+.5f); }
static void setBpm(int value) {
  if (appSettings.clockSource!=ClockSource::internal || value<3 || value>500) return;
  if (!tempo::update(chipnomadState->project.tickRate,value*10)) return;
  projectModified=1;
  appPublishProjectEdit();
  touchInvalidate();
}
static void finishDigits() {
  if (bpmDraft>=3) setBpm(bpmDraft);
  else if (bpmDraft>=0) screenMessage(MESSAGE_TIME,"Use 3 - 500 BPM");
  bpmDraft=-1;
  touchInvalidate();
}
static void closeTempo() {
  finishDigits();
  tempoPage=Page::detail;
  tappingTempo=false;
}
static void openTempo(bool tapping) {
  if (appSettings.clockSource!=ClockSource::internal) {
    screenMessage(MESSAGE_TIME,"External clock");
    return;
  }
  tempoPage=page();
  tappingTempo=tapping;
  beatTaps.reset();
  bpmDraft=-1;
  touchInvalidate();
}
static const char* bpmText() {
  return bpmDraft>=0 ? number("%d BPM",bpmDraft):
    tempo::text(tempo::projectValue(chipnomadState->project.tickRate));
}
static const char* padText(int r,int c) {
  if (r==13) return c ? "Close":tappingTempo ? "Digits":"Tap tempo";
  if (tappingTempo) return r==11 ? "Tap to the beat":bpmText();
  return number("%d",chopDigit(r,c));
}
static void tempoKey(int r,int c,unsigned now) {
  if (r==13 && c) { closeTempo(); return; }
  if (r==13 && tappingTempo) {
    tappingTempo=false;
    beatTaps.reset();
  } else if (r==13 || tappingTempo) {
    bpmDraft=-1;
    tappingTempo=true;
    int bpm=beatTaps.tap(now);
    if (bpm) setBpm(bpm);
    else screenMessage(MESSAGE_TIME,"Tap again");
  } else {
    int value=std::max(0,bpmDraft)*10+chopDigit(r,c);
    digitTime=now;
    if (value>500) {
      bpmDraft=-1;
      screenMessage(MESSAGE_TIME,"Use 3 - 500 BPM");
    } else {
      bpmDraft=value;
      // Do not play the two prefixes of a three-digit tempo while typing.
      if (value>=100) finishDigits();
    }
  }
  touchInvalidate();
}

static WaveWindow availableWave(const InstrumentSample& s) {
  return chop.mode==ChopEditor::trim ? WaveWindow{0,s.frameCount}:regionOf(s);
}
static void showWave(const InstrumentSample& s,WaveWindow window) {
  touchSetWindow(window.within(availableWave(s)));
  if (chop.staged()) touchDraftMarkers(chop.pending,chop.selected);
}

struct DirectGesture {
  enum Kind { idle, wave, pinch, drain, tempo, key } kind=idle;
  Page view=Page::detail;
  int64_t first=0,second=0;
  int x=0,y=0,x2=0,y2=0,startX=0,startY=0,w=0,h=0,id=0,initialBpm=0;
  unsigned started=0;
  int owner=-1,marker=waveBody;
  bool moved=false,held=false,drafted=false,dirty=false,sliding=false;
  WaveArea area;
  WaveWindow window,next;
  InstrumentSample draft{};
  double midpoint=0,distance=0;
  bool validWave() const {
    return owner==cInstrument && page()==Page::sampler && !recording() &&
      draft.data==chipnomadState->project.instruments[owner].chip.sample.data;
  }
  bool onWave(int px,int py) const {
    Surface panel{w,h,Page::sampler};
    return px>=0 && px<w && py>=panel.y(4) && py<panel.y(waveBottom());
  }
  double gap() const { return std::max(1.,std::hypot(double(x-x2),double(y-y2))); }
  void redraw() {
    if (!dirty) return;
    dirty=false;
    if (!validWave()) return;
    if (kind==wave && marker!=waveBody) {
      touchDraftMarkers(draft,marker>0 ? marker:chop.selected);
    } else showWave(draft,next);
    touchInvalidate();
  }
  void rollback() {
    if (kind==wave && drafted && validWave()) {
      const auto& sound=chipnomadState->project.instruments[owner].chip.sample;
      chop.follow(chop.region(sound));
      if (chop.staged()) touchDraftMarkers(chop.pending,chop.selected);
      else touchChopRedraw(chop.active()?chop.selected:0);
    }
    dirty=drafted=false;
  }
};
static DirectGesture direct;
struct WaveTap {
  const int16_t* data=nullptr;
  int owner=-1,x=0,y=0,mark=waveBody;
  unsigned time=0;
};
static WaveTap previousWave;

// Re-entering Sample invalidates history even when an allocator has
// recycled the previous PCM address for the same instrument slot.
void resetSampleTools() {
  if (audition) silence();
  chop.analysis.cancel();
  chop.history.clear();
  chop.singleChop=chop.repeat=false;
  chop.mode=ChopEditor::closed;
  chop.data=nullptr;
  previousWave={};
}

WaveHandles waveHandles(int width) {
  if (recording() || !chipnomadState) return {};
  const auto& g=direct;
  const auto& current=chipnomadState->project.instruments[cInstrument].chip.sample;
  if (!current.data || !current.frameCount) return {};
  bool dragging=g.kind==DirectGesture::wave && g.marker!=waveBody && g.drafted;
  const auto& sample=dragging ? g.draft:chop.region(current);
  auto window=touchWindow();
  auto pixel=[&](int mark) { return window.pixel(boundary(sample,mark),width); };
  return {pixel(waveStart),pixel(waveEnd),sample.loopMode ? pixel(waveLoop):-1,
          dragging ? pixel(g.marker):-1};
}

static const char* gestureReadout() {
  const auto& g=direct;
  if (g.kind==DirectGesture::pinch || (g.kind==DirectGesture::wave && g.moved && g.marker==waveBody)) {
    if (!g.next.span()) return "";
    static char zoom[48];
    snprintf(zoom,sizeof(zoom),"Zoom  %.1fx    %.0f ms",double(g.draft.frameCount)/g.next.span(),
             g.next.span()*1000./std::max(1u,g.draft.sampleRate));
    return zoom;
  }
  if (g.kind!=DirectGesture::wave || !g.drafted) return nullptr;
  static char position[40];
  auto frame=boundary(g.draft,g.marker);
  snprintf(position,sizeof(position),"%s   %.2f ms",g.marker>0 ? "Cut":g.marker==waveStart ? "Start":g.marker==waveLoop ? "Loop":"End",
           frame*1000./std::max(1u,g.draft.sampleRate));
  return position;
}

void directCancel() {
#ifdef ANDROID_BUILD
  stepPointer=-1;
  protectGesture={};
  if (beatMarkerOpen) cancelBeatContact();
#endif
  direct.rollback();
  direct.kind=DirectGesture::idle;
  previousWave={};
  tempoPage=Page::detail;
  bpmDraft=-1;
  tappingTempo=false;
}

static void waveTap(InstrumentSample& s,unsigned now) {
  auto& g=direct;
  if (chop.mode==ChopEditor::threshold || chop.draftCuts()) {
    chop.hear(chop.pending,g.window.frame(g.startX-g.area.left,g.area.width));
    return;
  }
  const int tolerance=std::max(12,g.w/24);
  if (previousWave.data==s.data && previousWave.owner==g.owner && previousWave.mark==g.marker &&
      g.started-previousWave.time<300u && abs(previousWave.x-g.startX)<tolerance &&
      abs(previousWave.y-g.startY)<tolerance) {
    previousWave={};
    if (g.marker>0 && g.marker<sampleSliceBoundCount(&s)) {
      chop.bind(s);
      chop.remember(s);
      materialize(s);
      chop.selected=sampleSliceDelete(&s,g.marker);
      chop.changed(s);
    } else showWave(s,availableWave(s));
    return;
  }
  previousWave={s.data,g.owner,g.startX,g.startY,g.marker,now};
  if (chop.mode==ChopEditor::trim) chop.preview(s,true);
  else if (!s.slice && !chop.active() && !chop.repeat && !sampleTrimmed(s)) listen();
  else chop.hear(s,g.window.frame(g.startX-g.area.left,g.area.width));
  touchInvalidate();
}

static void checkDirectHold(unsigned now) {
  auto& g=direct;
  if (g.moved || g.held || now-g.started<450u) return;
  if (g.kind==DirectGesture::tempo) {
    g.held=true;
    if (page()==g.view) openTempo(true);
  } else if (g.kind==DirectGesture::wave && g.validWave()) {
    // Holding a handle before starting a drag must never create a second cut.
    if (g.marker!=waveBody || chop.staged()) return;
    g.held=true;
    previousWave={};
    auto& s=chipnomadState->project.instruments[g.owner].chip.sample;
    chop.bind(s);
    chop.cut(s,g.window.frame(g.startX-g.area.left,g.area.width));
  }
}

void directTick(unsigned now) {
  if (tempoPage!=Page::detail) {
    if (page()!=tempoPage || recording()) directCancel();
    else if (bpmDraft>=0 && now-digitTime>=850u) finishDigits();
  }
  checkDirectHold(now);
  direct.redraw();
  if (currentScreen==&screenSampleSettings && chipnomadState && !recording() &&
      page()==Page::sampler && chop.mode!=ChopEditor::trim) {
    auto& sound=chipnomadState->project.instruments[cInstrument].chip.sample;
    auto window=touchWindow(), region=regionOf(sound);
    if (sound.data && (window.first<region.first || window.last>region.last)) touchSetWindow(region);
  }
  // Refresh during the preview and once more to erase the final cursor.
  static int lastFrame=-1;
  int frame=-1;
  if ((currentScreen==&screenSampleSettings || beatMarkerOpen) && chipnomadState && audition && !recording())
    frame=editorPreviewFrame(chipnomadState->project.instruments[cInstrument].chip.sample.data);
  if (lastFrame!=frame) { lastFrame=frame; touchInvalidate(); }
}

bool directContact(Contact event,int64_t finger,int x,int y,int w,int h,unsigned now) {
#ifdef ANDROID_BUILD
  if (stepContact(event,finger,x,y,w,h,now)) return true;
  if (editingSteps(tools)) return false;
  if (evolveMenu && (evolvePanel.protectOpen || evolvePanel.stepsOpen) && page()==Page::batch &&
      protectContact(event,finger,x,y,w,h)) return true;
  if (beatMarkerOpen && !musicPad && page()==Page::sampleInfo &&
      beatMarkerContact(event,finger,x,y,w,h,now)) return true;
  if (evolveMenu && evolvePanel.cutOpen && page()==Page::batch &&
      cutContact(event,finger,x,y,w,h)) return true;
#endif
  using G=DirectGesture;
  auto& g=direct;
  if (event==Contact::down && g.kind==G::idle) {
    if (w<1 || h<1) return false;
    auto v=page();
    if (!hasTabs(v) || recording()) { previousWave={}; return false; }
    const int id=Surface{w,h,v,tools}.hit(x,y);
    int r=(id-100)/8,c=(id-100)%8;
    if (tempoPad(v,r)) g.kind=G::key;
    else if (tempoCell(v,r,c)) {
      g.kind=G::tempo;
      g.initialBpm=bpmDraft>=3 ? bpmDraft:currentBpm();
    } else {
      if (tempoPage!=Page::detail) {
        closeTempo();
        // Keep the tabs and transport responsive even with digits showing.
        if (r==0 || (r==1 && !tempoFooter(v)) || (r==14 && tempoFooter(v))) return false;
        return true;
      }
      g.w=w; g.h=h;
      if (v!=Page::sampler || !g.onWave(x,y)) { previousWave={}; return false; }
      const auto& s=chipnomadState->project.instruments[cInstrument].chip.sample;
      if (!s.data || !s.frameCount) return true;
      if (s.start>=s.end) { screenMessage(MESSAGE_TIME,"Set forward region first"); return true; }
      g.kind=G::wave;
      g.owner=cInstrument;
      g.draft=chop.region(s);
      g.window=g.next=touchWindow();
      g.area=waveArea(w);
      const Surface panel{w,h,v};
      const int grip=std::min(g.area.grip,(panel.y(waveBottom())-panel.y(4))/3);
      g.marker=hitMarker(g.draft,g.window,x-g.area.left,g.area.width,g.area.grip,
                         y>=panel.y(waveBottom())-grip,y<panel.y(4)+grip);
      if (chop.mode==ChopEditor::threshold ||
          (chop.draftCuts() && g.marker<=0)) g.marker=waveBody;
      if (chop.mode==ChopEditor::trim && (g.marker>0 || g.marker==waveLoop)) g.marker=waveBody;
    }
    if (g.kind!=G::wave) previousWave={};
    g.view=v; g.first=finger; g.started=now; g.id=id;
    g.x=g.startX=x; g.y=g.startY=y; g.w=w; g.h=h;
    g.moved=g.held=g.drafted=g.dirty=g.sliding=false;
    return true;
  }
  if (g.kind==G::idle) return false;
  if (g.w!=w || g.h!=h || page()!=g.view || recording()) { directCancel(); return true; }
  if (event==Contact::down) {
    if (g.kind==G::wave && finger!=g.first && !g.held && g.onWave(x,y) && g.validWave()) {
      if (g.marker==waveBody) g.redraw();
      g.rollback();
      g.kind=G::pinch;
      g.second=finger; g.x2=x; g.y2=y;
      g.window=g.next=touchWindow();
      g.midpoint=(g.x+x)*.5;
      g.distance=g.gap();
      previousWave={};
    }
    return true;
  }
  if (g.kind==G::pinch) {
    if (finger==g.first) { g.x=x; g.y=y; }
    else if (finger==g.second) { g.x2=x; g.y2=y; }
    else return true;
    if (event==Contact::up) {
      g.redraw();
      g.first=finger==g.first ? g.second:g.first;
      g.kind=G::drain;
      touchInvalidate();
    } else {
      g.next=g.window.transform(g.draft.frameCount,g.area.width,g.midpoint-g.area.left,
                                (g.x+g.x2)*.5-g.area.left,g.gap()/g.distance);
      g.dirty=true;
    }
    return true;
  }
  if (finger!=g.first) return true;
  g.x=x; g.y=y;
  const int slop=std::max(6,w/55);
  const int dx=x-g.startX,dy=y-g.startY;
  if (abs(dx)>slop || abs(dy)>slop) g.moved=true;
  const bool release=event==Contact::up;
  if (release) checkDirectHold(now);
  if (g.kind==G::wave && !g.held && g.validWave()) {
    auto& s=chipnomadState->project.instruments[g.owner].chip.sample;
    if (!g.moved) {
      if (release) waveTap(s,now);
    } else {
      previousWave={};
      if (g.marker==waveBody) {
        g.next=g.window.transform(s.frameCount,g.area.width,g.startX-g.area.left,x-g.area.left,1.);
        g.dirty=true;
        if (release) g.redraw();
      } else {
        const auto& base=chop.region(s);
        g.draft=base;
        const double delta=double(dx)*g.window.span()/g.area.width;
        auto target=uint32_t(std::clamp(std::round(boundary(base,g.marker)+delta),0.,double(s.frameCount)));
        const bool changed=moveMarker(g.draft,g.marker,target,chop.snap);
        if (g.marker==waveStart || g.marker==waveEnd) { chop.singleChop=false; chop.follow(g.draft); }
        if (release) {
          if (changed && chop.draftCuts()) {
            chop.pending=g.draft;
            if (chop.mode==ChopEditor::harmonic) chop.rememberHarmonyDrag();
            else chop.beats.edited=true;
            if (!chop.singleChop) chop.selected=g.marker;
            chop.follow(chop.pending);
            touchDraftMarkers(chop.pending,chop.selected);
          } else if (changed && (g.marker==waveStart || g.marker==waveEnd)) {
            chop.bind(s);
            if (chop.mode!=ChopEditor::trim) chop.beginTrim(s);
            chop.pending=g.draft;
            touchDraftMarkers(chop.pending,chop.selected);
          } else if (changed) {
            chop.bind(s);
            chop.remember(s);
            ChopMarks after;
            after.take(g.draft);
            after.restore(s);
            if (g.marker>0) chop.selected=g.marker;
            chop.changed(s);
          } else g.rollback();
          g.dirty=g.drafted=false;
        } else g.dirty=g.drafted=true;
      }
    }
  } else if (g.kind==G::tempo && !g.held) {
    if (g.moved && (abs(dy)>slop || g.sliding)) {
      g.sliding=true;
      if (tempoPage!=Page::detail) closeTempo();
      if (appSettings.clockSource!=ClockSource::internal) screenMessage(MESSAGE_TIME,"External clock");
      else setBpm(std::clamp(g.initialBpm-dy/std::max(2,h/200),3,500));
    } else if (release && !g.moved) {
      if (tempoPage==g.view) closeTempo(); else openTempo(false);
    }
  } else if (g.kind==G::key && release && Surface{w,h,g.view,tools}.hit(x,y)==g.id)
    tempoKey((g.id-100)/8,(g.id-100)%8,g.started);
  if (release) { g.kind=G::idle; touchInvalidate(); }
  return true;
}
