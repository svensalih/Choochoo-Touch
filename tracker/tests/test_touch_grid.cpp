#include "doctest.h"
#include "touch_panel.h"
#include "touch_context.h"
#include <cstring>
#include "touch_batch.h"

// Use the actual Android contact handler with a synthetic frame clock.
// Keep the host tests independent of the SDL window and audio thread.
namespace touch {
static Page view;
static struct { int top=0; int maxTop() const { return 12; } } arrangement;
static Dock tools;
static Batch batch;
static int phrase,songTop,chainTop,stepTop,swipe;
Page page() { return view; }
Dock dock() { return tools; }
static int touchPhraseIndex() { return phrase; }
static void touchInvalidate() {}
void dragSong(int distance,int) { songSlide=distance; }
void swipeTracks(Page,int direction) { swipe=direction; }
void scroll(int delta) {
  if (tools!=Dock::selection) tools=Dock::closed;
  if (view==Page::arrange) arrangement.top=std::clamp(arrangement.top+delta,0,arrangement.maxTop());
  if (view==Page::phrase) stepTop=phraseOffset(stepTop+delta,tools);
  if (view==Page::chain) chainTop=std::clamp(chainTop+delta,0,16-closedRows(view));
  if (view==Page::song) songTop=std::clamp(songTop+delta,0,PROJECT_MAX_LENGTH-closedRows(view));
}
static int timingRow=-1,timingDelta=0;
static bool committed=false;
static bool swipeStep(int row,int dx,int,bool release) {
  timingRow=row; timingDelta=dx; committed=release; return true;
}
static void cancelSwipe() { timingRow=-1; committed=false; }
#include "touch_grid.inc"

struct GridFixture {
  int w=360,h=800;
  GridFixture() {
    view=Page::phrase;
    tools=Dock::closed;
    phrase=4;
    batch.mask=0;
    stepTop=chainTop=songTop=swipe=effectColumns=0;
  }
  ~GridFixture() { cancelGrid(); effectColumns=foldedRows=0; }
  int start(int r,int c) {
    auto cell=Surface{w,h,view,tools}.bounds(r,c);
    int y=(cell.bottom+cell.top)/2;
    REQUIRE(beginGrid(100+8*r+c,cell.left+5,y,w,h));
    return y;
  }
  bool move(int y,unsigned now=20,bool release=false,int dx=0) {
    return moveGrid(gridContact.x+dx,y,w,h,now,release);
  }
  void hold(unsigned from,unsigned ms) {
    for (unsigned t=from+20;t<=from+ms;t+=20) tickGrid(t);
  }
  int edge(int row) { return Surface{w,h,view,tools}.y(row); }
};

TEST_CASE("Phrase context labels share notes until detached and never interrupt playback") {
  PhraseContext header;
  auto t=PhraseContext::Clock::time_point{};
  auto text=[&](int ph,bool shared,bool idle) {
    return header.label("T1 Kick",11,ph,0,shared,idle,t);
  };
  CHECK(!strcmp(text(10,true,false),"T1 Kick  Ch 11  Ph 10*  Sample 00"));
  CHECK(strstr(text(10,true,true),"Make unique in Chain"));
  t+=std::chrono::seconds(5);
  CHECK(header.expire(t));
  CHECK(!strchr(text(10,true,true),'\n'));
  CHECK(!strcmp(text(11,false,true),"T1 Kick  Ch 11  Ph 11  Sample 00"));
  header.cleared(11,true,t);
  CHECK(strstr(text(11,false,true),"FX kept"));
  CHECK(!strchr(text(10,true,true),'\n'));
  header.cleared(10,false,t);
  CHECK(strstr(text(10,true,true),"Note cleared"));
  CHECK(!strchr(text(10,true,false),'\n'));
  CHECK(!strcmp(header.label("T8",80,80,-1,false,true,t),"T8  Ch 80  Ph 80"));
}

TEST_CASE_FIXTURE(GridFixture,"Short phone selection and scrolling reach the final step without hitting tracks") {
  w=320; h=640;
  foldedRows=rowsToFold(h,48);
  REQUIRE(closedRows(view)==6);
  int bottom=gridEnd(view,tools);
  CHECK(edge(bottom)==edge(12));
  start(3,0);
  REQUIRE(move(edge(bottom),10));
  hold(10,1400);
  CHECK(stepTop==10);
  CHECK(batch.mask==0xffff);
  CHECK(move(edge(bottom),1450,true));
  tools=Dock::closed;
  CHECK(phraseStep(stepTop,bottom-1,tools)==15);
  for (auto v:{Page::phrase,Page::chain,Page::song}) {
    view=v;
    int y=start(4,1);
    CHECK(move(y-12000,1500,true));
    int limit=v==Page::song ? PROJECT_MAX_LENGTH:16;
    int top=v==Page::phrase ? stepTop:v==Page::chain ? chainTop:songTop;
    CHECK(top+closedRows(v)==limit);
  }
}

TEST_CASE_FIXTURE(GridFixture,"Grid edges extend a selection in either direction until release") {
  start(5,0);
  REQUIRE(move(edge(12),10));
  CHECK(batch.mask==0x1fc);
  hold(10,800);
  CHECK(stepTop==7);
  CHECK(batch.mask==0xfffc);
  CHECK(move(edge(12),830,true));
  CHECK(tools==Dock::selection);
  start(7,0);
  REQUIRE(move(edge(3),900));
  hold(900,800);
  CHECK(stepTop==0);
  CHECK(batch.mask==0xffff);
  move(edge(3),1710,true);
  hold(1710,600);
  CHECK(stepTop==0);
  CHECK(batch.mask==0xffff);
}
TEST_CASE_FIXTURE(GridFixture,"Grid marking preserves sparse choices and slows away from the edge") {
  tools=Dock::selection;
  batch.mask=0x8001;
  start(6,0);
  int band=(edge(4)-edge(3))*3/4;
  move(edge(12)-band+2,10);
  hold(10,300);
  CHECK(stepTop==0);
  move(edge(12)+10,310);
  hold(310,300);
  CHECK(stepTop>=3);
  CHECK((batch.mask&0x8007)==0x8001);
  int top=stepTop;
  move(edge(7),610);
  hold(610,600);
  CHECK(stepTop==top);
  move(edge(7),1220,true);
  CHECK((batch.mask&0x8001)==0x8001);
  auto mask=batch.mask;
  auto y=start(4,1);
  CHECK(move(y+100,1250,true));
  CHECK(stepTop<top);
  CHECK(batch.mask==mask);
}
TEST_CASE_FIXTURE(GridFixture,"Grid scrolling can reverse at a bound and never becomes a tap again") {
  for (int c=1;c<=6;++c) {
    effectColumns=3;
    stepTop=0;
    int y=start(6,c);
    CHECK(move(y+250));
    CHECK(scrollPixels==0);
    CHECK(move(y+190));
    CHECK(stepTop==1);
    CHECK(move(y-400));
    CHECK(stepTop==7);
    CHECK(scrollPixels==0);
    CHECK(move(y-340));
    CHECK(stepTop==6);
    CHECK(move(y,40,true));
    CHECK(scrollPixels==0);
    CHECK(batch.mask==0);
    CHECK(tools==Dock::closed);
  }
}
TEST_CASE_FIXTURE(GridFixture,"Grid taps remain possible after cancellation, short swipes and context changes") {
  int y=start(4,1);
  CHECK_FALSE(move(y+2,20,true));
  y=start(5,1);
  CHECK(move(y,40,true,25));
  y=start(7,1);
  CHECK(move(y-100,60,true));
  CHECK(stepTop==2);
  start(4,0);
  move(edge(12),80);
  cancelGrid();
  hold(80,400);
  CHECK(stepTop==2);
  y=start(3,0);
  CHECK_FALSE(move(y,510,true));
  y=start(6,2);
  ++phrase;
  CHECK(move(y,550,true));
  y=start(4,1);
  ++w;
  CHECK(move(y,580,true));
}
TEST_CASE_FIXTURE(GridFixture,"Grid selection uses absolute steps from an open editor and no stale mask") {
  tools=Dock::piano;
  stepTop=7;
  batch.mask=1;
  start(10,0);
  move(edge(3),0);
  CHECK(stepTop==7);
  CHECK(batch.mask==0xff80);
  hold(0,800);
  CHECK(stepTop==0);
  CHECK(batch.mask==0xffff);
}
TEST_CASE_FIXTURE(GridFixture,"Grid extra first row is interactive in both pickers and Chain") {
  for (auto picker:{Dock::piano,Dock::chops}) {
    tools=picker;
    stepTop=4;
    int y=start(2,0);
    CHECK(gridContact.anchor==4);
    CHECK(move(y+140,20,true));
    CHECK((batch.mask&(1u<<4))!=0);
  }
  view=Page::chain;
  tools=Dock::closed;
  int y=start(2,1);
  CHECK_FALSE(move(y,30,true));
  y=start(2,1);
  CHECK(move(y-400,40,true));
  CHECK(chainTop==4);
}
TEST_CASE_FIXTURE(GridFixture,"Grid horizontal gestures in Song and Chain remain separate from selection") {
  for (auto v:{Page::song,Page::chain}) {
    view=v;
    swipe=0;
    int y=start(5,1);
    CHECK(move(y,10,false,-100));
    CHECK(move(y+50,40,true,-180));
    CHECK(swipe==1);
    CHECK(songSlide==0);
    y=start(6,0);
    CHECK(move(y-100,60,true));
    CHECK((v==Page::song ? songTop:chainTop)==2);
    CHECK(batch.mask==0);
  }
}

TEST_CASE_FIXTURE(GridFixture,"Arrange list scroll never taps, swipes tracks or moves the Song cursor") {
  view=Page::arrange;
  arrangement.top=0;
  int y=start(12,0);
  CHECK(move(y-350,20,true));
  CHECK(arrangement.top>0);
  CHECK(songTop==0);
  CHECK(chainTop==0);
  y=start(5,0);
  CHECK(move(y,30,true,175));
  CHECK(swipe==0);
  CHECK(batch.mask==0);
  y=start(3,0);
  CHECK_FALSE(move(y,40,true));
  CHECK_FALSE(beginGrid(100+2*8,0,edge(2),w,h));
}
}

namespace touch {
TEST_CASE_FIXTURE(GridFixture,"Phrase length extends an edge selection through step 128") {
  activeSteps=128;
  start(3,0);
  CHECK(move(edge(12),10));
  hold(10,12500);
  CHECK(batch.count()==128);
  CHECK(batch.mask.has(127));
  CHECK(move(edge(12),12520,true));
  CHECK(phraseOffset(127,tools)+visibleRows(Page::phrase,tools)==128);
  activeSteps=1;
  CHECK(phraseOffset(5,tools)==0);
  activeSteps=16;
}
}

namespace touch {
TEST_CASE_FIXTURE(GridFixture,"Step Editor protects curved scrolls and short sideways slips") {
  timingRow=-1;
  committed=false;
  for (int width:{320,360,720,1080}) for (int sign:{-1,1}) {
    w=width; h=w*2;
    stepTop=0;
    int y=start(6,1);
    CHECK(move(y,5,false,sign*w/30));
    CHECK(timingRow==-1);
    CHECK(move(y-h/3,10,true,sign*w/12));
    CHECK(stepTop>0);
    CHECK(timingRow==-1);
    y=start(5,1);
    CHECK(move(y,20,true,sign*w/30));
    CHECK_FALSE(committed);
    y=start(5,1);
    CHECK(move(y,30,false,sign*w/30));
    CHECK(move(y,40,false,sign*w/6));
    CHECK(timingRow>=0);
    cancelGrid();
  }
}

TEST_CASE_FIXTURE(GridFixture,"Step Editor locks horizontal note swipes and cancels interrupted gestures") {
  activeSteps=128;
  stepTop=119;
  int y=start(11,1);
  CHECK_FALSE(move(y+1,4,false,2));
  CHECK(move(y+2,12,false,-60));
  CHECK(timingRow==127);
  CHECK_FALSE(committed);
  CHECK(move(y+70,20,true,-82));
  CHECK(timingDelta==-82);
  CHECK(committed);
  y=start(6,1);
  CHECK(move(y,22,false,35));
  cancelGrid();
  CHECK(timingRow==-1);
  CHECK_FALSE(committed);
  y=start(6,1);
  CHECK(move(y+30,30,false,18));
  CHECK(move(y+50,40,true,140));
  CHECK(timingRow==-1);
  CHECK(stepTop<119);
  y=start(5,2);
  CHECK(move(y,60,true,100));
  CHECK(timingRow==-1);
  activeSteps=16;
}
}
