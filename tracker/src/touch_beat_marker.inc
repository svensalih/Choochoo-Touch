// Sample info owns the draft. A separate window avoids moving trim, chops
// or the zoom in Sample. All positions are absolute source frames.
struct BeatMarker {
  uint32_t frame=0,origin=0;
  WaveWindow view{},initial{};
  int fingers=0,w=0,h=0,x=0,x2=0,down=0;
  int64_t finger=0,second=0;
  unsigned lastSound=0;
  bool grip=false,moved=false,draining=false;
  double span=0,centre=0;

  void place(const InstrumentSample& s,uint32_t pos) {
    frame=std::clamp(pos,sampleFirst(s),sampleLast(s)-1);
    if (frame<view.first || frame>=view.last) {
      auto size=view.span();
      uint32_t from=std::max(sampleFirst(s),frame-std::min(frame,size/2));
      from=std::min(from,sampleLast(s)-size);
      view={from,from+size};
    }
  }
};
static BeatMarker beatMarker;

static uint32_t beatEnd(const InstrumentSample& s,uint32_t first,bool shortProbe=false) {
  const auto bpm=musicDraft.data.milliBpm;
  // With no tempo yet, let the user find the pickup by ear.
  uint32_t len=bpm ? uint32_t((uint64_t(60000)*s.sampleRate+bpm/2)/bpm):s.sampleRate/2;
  if (shortProbe) len=std::min(len,s.sampleRate/10);
  return first+std::min(len,sampleLast(s)-first);
}
static void hearFirstBeat(const InstrumentSample& s,uint32_t first,bool shortProbe=false) {
  auto region=s;
  region.trimFirst=first;
  region.trimLast=beatEnd(s,first,shortProbe);
  previewBeat(region);
}
CutGraphData beatMarkerGraph() {
  if (!beatMarkerOpen || musicPad || !sampleMusicCurrent()) return {};
  const auto& s=chipnomadState->project.instruments[musicSlot].chip.sample;
  const auto& a=beatMarker;
  CutGraphData g{s.data,s.channels,a.view.first,a.view.last,sampleFirst(s),sampleLast(s),
                 a.frame,beatEnd(s,a.frame)};
  g.beatOne=a.frame;
  const int position=editorPreviewFrame(s.data);
  if (position>=0) g.cursor=uint32_t(position);
  return g;
}

static void cancelBeatContact() {
  auto& a=beatMarker;
  if (a.fingers) {
    a.frame=a.origin;
    a.view=a.initial;
    a.fingers=0;
    touchInvalidate();
  }
  stopBeatPreview();
}

static bool beatMarkerContact(Contact event,int64_t finger,int x,int y,int w,int h,unsigned now) {
  auto& a=beatMarker;
  if (!beatMarkerOpen || musicPad || !sampleMusicCurrent()) return false;
  const auto& s=chipnomadState->project.instruments[musicSlot].chip.sample;
  const Surface panel{w,h,Page::sampleInfo};
  const auto rail=waveArea(w);
  const int left=rail.left,width=rail.width;
  const int top=panel.y(beatWaveTop),bottom=panel.y(beatWaveBottom);
  const auto whole=regionOf(s);
  if (a.fingers && (a.w!=w || a.h!=h)) { cancelBeatContact(); return true; }
  if (event==Contact::down) {
    if (!a.fingers) {
      if (y<top || y>=bottom || w<1) return false;
      a.w=w; a.h=h;
      a.fingers=1;
      a.finger=finger;
      a.down=a.x=x;
      a.initial=a.view;
      a.origin=a.frame;
      a.lastSound=now;
      const int mark=a.view.pixel(a.frame,width);
      a.grip=mark>=0 && a.frame<a.view.last && std::abs(x-left-mark)<=rail.grip;
      a.moved=a.draining=false;
    } else if (a.fingers==1 && finger!=a.finger && !a.draining) {
      // A pinch may begin after the first finger has already moved.
      a.frame=a.origin;
      a.view=a.initial;
      stopBeatPreview();
      a.fingers=2;
      a.second=finger;
      a.x2=x;
      a.centre=(a.x+x)*.5-left;
      a.span=std::max(4,std::abs(a.x-x));
      touchInvalidate();
    }
    return true;
  }
  if (!a.fingers) return false;
  if (finger!=a.finger && (a.fingers==1 || finger!=a.second)) return true;
  if (a.draining) {
    if (event==Contact::up) a.fingers=0;
    return true;
  }
  if (a.fingers==2 && event==Contact::up) {
    if (finger==a.finger) a.finger=a.second;
    a.fingers=1;
    a.draining=true;
    return true;
  }
  (finger==a.finger ? a.x:a.x2)=x;
  const int dx=x-a.down;
  const bool pinch=a.fingers==2;
  a.moved|=std::abs(dx)>std::max(2,w/120);
  if (pinch || (a.moved && !a.grip && a.initial.span()<whole.span())) {
    const double from=pinch ? a.centre:a.down-left;
    const double to=pinch ? (a.x+a.x2)*.5-left:x-left;
    const double zoom=pinch ? std::max(4,std::abs(a.x-a.x2))/a.span:1.;
    auto next=a.initial.transform(whole.last,width,from,to,zoom);
    a.view=next.within(whole);
    if (event==Contact::up) a.fingers=0;
    touchInvalidate();
    return true;
  }
  if (!a.moved && event!=Contact::up) return true;
  const auto previous=a.frame;
  if (a.moved && a.grip) {
    // Relative drag lets the finger stay inside the system gesture margin.
    const auto pos=int64_t(a.origin)+std::llround(double(dx)*a.initial.span()/width);
    a.frame=uint32_t(std::clamp<int64_t>(pos,a.initial.first,a.initial.last-1));
  } else if (!(a.grip && y<top+rail.grip)) {
    a.frame=a.view.frame(x-left,width);
  }
  if (event==Contact::up) {
    a.fingers=0;
    hearFirstBeat(s,a.frame);
  } else if (a.frame!=previous && now-a.lastSound>=130) {
    hearFirstBeat(s,a.frame,true);
    a.lastSound=now;
  }
  touchInvalidate();
  return true;
}
