// One owner from finger-down to release. Only Phrase has a multiselect
// operation. Lock the initial axis before handing an existing note to Timing.
struct GridContact {
  Page view=Page::detail;
  Dock initial=Dock::closed;
  RowDrag drag;
  int width=0,height=0,x=0,y=0,origin=0,anchor=-1,phrase=-1;
  int pointerY=0,edge=0;
  unsigned last=0;
  float fraction=0;
  StepMask prior;
  bool marking=false,moved=false;
  int note=-1;
  bool shifting=false,scrolling=false;

  bool valid() const {
    return view!=Page::detail && page()==view &&
           (view!=Page::phrase || touchPhraseIndex()==phrase);
  }
  void extend() {
    Surface panel{width,height,view,Dock::selection};
    int row=gridFirst(view,Dock::selection);
    while (row+1<gridEnd(view,Dock::selection) && pointerY>=panel.y(row+1)) ++row;
    const auto previous=batch.mask;
    batch.range(anchor,std::min(activeSteps-1,phraseStep(stepTop,row,Dock::selection)));
    batch.mask|=prior;
    if (batch.mask!=previous) touchInvalidate();
  }
  void mark(int py,unsigned now) {
    if (!marking) {
      marking=true;
      tools=Dock::selection;
      stepTop=phraseOffset(stepTop,tools);
      touchInvalidate();
    }
    pointerY=py;
    extend();
    const Surface panel{width,height,view,tools};
    const int top=panel.y(gridFirst(view,tools)),bottom=panel.y(gridEnd(view,tools));
    const int band=std::max(1,(panel.y(4)-top)*3/4);
    // Signed penetration into the edge band, including off-grid movement.
    const int next=std::clamp(py<top+band ? py-top-band:std::max(0,py-bottom+band),-band,band);
    if (!next || !edge || (next<0)!=(edge<0)) { last=now; fraction=0; }
    edge=next;
  }
  void tick(unsigned now) {
    if (!marking || !edge || !valid() || tools!=Dock::selection) return;
    unsigned elapsed=std::min(now-last,100u);
    last=now;
    const Surface panel{width,height,view,tools};
    const int band=std::max(1,(panel.y(4)-panel.y(3))*3/4);
    // Advance on elapsed time, even while the finger stays still.
    const float depth=float(std::abs(edge))/band;
    fraction+=elapsed*.001f*(2.f+10.f*depth*depth);
    int rows=int(fraction);
    if (!rows) return;
    fraction-=rows;
    int top=phraseOffset(stepTop+(edge<0 ? -rows:rows),tools);
    if (top!=stepTop) {
      stepTop=top;
      extend();
      touchInvalidate();
    }
  }
  bool update(int px,int py,unsigned now,bool release) {
    const int dx=px-x,dy=py-y;
    const int slop=std::max(6,width/50);
    if (!moved && (std::abs(dx)>slop || std::abs(dy)>slop)) {
      moved=true;
    }
    if (moved && note>=0 && !shifting && !scrolling) {
      // Consume small sideways motion without committing to an axis. A
      // curved scroll often begins with a short horizontal movement.
      if (std::abs(dx)<=2*std::abs(dy)) scrolling=true;
      else if (std::abs(dx)>=std::max(12,width/18)) shifting=true;
      else return true;
    }
    if (shifting) {
      swipeStep(note,dx,width,release);
      if (release) shifting=false;
      return true;
    }
    if (!moved) return false;
    if (anchor>=0) {
      if (marking || std::abs(dy)>slop) mark(py,now);
      return true;
    }
    if ((view==Page::chain || view==Page::song) && initial==Dock::closed &&
        drag.lateralMotion(dx,dy,width)) {
      if (release) swipeTracks(view,drag.direction(dx,dy,width));
      else if (view==Page::song) dragSong(dx,width);
      return true;
    }
    const Surface panel{width,height,view,tools};
    const int size=std::max(1,panel.y(4)-panel.y(3));
    if (!drag.motion(origin,py,size,width)) return true;
    int& top=view==Page::arrange ? arrangement.top:view==Page::phrase ? stepTop:
             view==Page::chain ? chainTop:songTop;
    const int before=top;
    if (drag.change) scroll(drag.change);
    const int limit=view==Page::arrange ? arrangement.maxTop():std::max(0,(view==Page::song ? PROJECT_MAX_LENGTH:view==Page::phrase ? activeSteps:16)-visibleRows(view,tools));
    // Discard overshoot at either end. Reversing should scroll immediately
    // without first dragging back through rows that do not exist.
    if (top-before!=drag.change || (!top && scrollPixels>0) || (top==limit && scrollPixels<0)) {
      origin=py;
      scrollPixels=drag.anchor=0;
    }
    touchInvalidate();
    return true;
  }
};
static GridContact gridContact;

void cancelGrid() {
  if (gridContact.shifting) cancelSwipe();
  gridContact={};
  if (scrollPixels || songSlide) touchInvalidate();
  scrollPixels=songSlide=0;
}

static bool rhythmDragging;
bool beginGrid(int id,int x,int y,int width,int height) {
  rhythmDragging=false;
  cancelGrid();
  Page view=page();
  if (id<100 || width<=0 || height<=0) return false;
  int row=(id-100)/8;
  const bool numbers=view==Page::phrase && gridRow(view,tools,row) && (id-100)%8==0;
  if (!numbers && !scrollGrid(view,dock(),id)) return false;
  auto& g=gridContact;
  g.view=view;
  g.initial=tools;
  g.width=width; g.height=height;
  g.x=x; g.origin=g.y=y;
  if (view==Page::phrase) g.phrase=touchPhraseIndex();
  if (view==Page::phrase && tools==Dock::closed && (id-100)%8==1 &&
      phraseStep(stepTop,row,tools)<activeSteps) g.note=phraseStep(stepTop,row,tools);
  if (numbers && !editingSteps(tools) && phraseStep(stepTop,row,tools)<activeSteps) {
    g.anchor=phraseStep(stepTop,row,tools);
    if (tools==Dock::selection) g.prior=batch.mask;
  }
  return true;
}

bool moveGrid(int x,int y,int width,int height,unsigned now,bool release) {
  auto& g=gridContact;
  if (!g.valid() || width!=g.width || height!=g.height) {
    cancelGrid();
    return true;
  }
  bool consumed=g.update(x,y,now,release);
  if (release) cancelGrid();
  return consumed;
}

void tickGrid(unsigned now) { gridContact.tick(now); }
