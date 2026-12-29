#include "touch_panel.h"
#include <cassert>
int main() {
  for (int tick=-5;tick<=5;++tick) assert(touch::scale((tick+5)*36,361,10)-5==tick);
  using touch::Dock;
  using touch::Page;
  assert(touch::rowsToFold(640,0)==0);
  // Same dp sizes at multiple pixel densities. Both ends of every visible
  // row must hit their own logical IDs, including the first footer control.
  for (int density:{1,2,3}) for (int height:{640,710,760,800,915}) {
    int w=360*density,h=height*density;
    touch::waveMetrics.store((28*density<<16)|(48*density));
    touch::updateGridSize(h);
    assert(!touch::updateGridSize(h));
    assert(touch::closedRows(Page::phrase)==(height==640 ? 6:height==710 ? 7:height==760 ? 8:9));
    for (auto page:{Page::song,Page::chain,Page::phrase,Page::sampler,Page::slots})
      for (auto dock:{Dock::closed,Dock::selection,Dock::step,Dock::numeric,Dock::piano,
                      Dock::chops,Dock::chains,Dock::tracks,Dock::songRows,Dock::menu,Dock::stepEdit,Dock::stepPad}) {
        touch::Surface surface{w,h,page,dock};
        int visible=0;
        for (int r=0;r<surface.count;++r) {
          if (touch::folded(page,dock,r)) {
            assert(surface.y(r)==surface.y(r+1));
            continue;
          }
          ++visible;
          for (int c=0;c<surface.columnsAt(r);++c) {
            auto box=surface.bounds(r,c);
            assert(box.bottom>box.top);
            assert(surface.hit(box.left,box.top)==100+8*r+c);
            assert(surface.hit(box.right-1,box.bottom-1)==100+8*r+c);
          }
        }
        assert(visible==15-(touch::tracker(page) ? touch::foldedRows:0)+int(touch::compactSteps(page,dock)));
        if (page==Page::phrase && touch::editingSteps(dock)) assert(touch::visibleRows(page,dock)>=3);
        if (touch::tracker(page)) assert(surface.y(4)-surface.y(3)>=46*density);
      }
  }
  touch::waveMetrics.store(0);
  touch::updateGridSize(800);
  for (int r=3;r<=13;++r) {
    touch::InstrumentHold hold;
    hold.begin(Page::song,100+r*8,100);
    assert(!hold.fire(549) && hold.fire(550) && !hold.fire(551));
    hold.begin(Page::song,100+r*8,100);
    hold.motion(0,40,360);
    assert(!hold.fire(550));
    hold.begin(Page::song,100+r*8,100,Dock::menu);
    assert(!hold.fire(550));
  }
  for (int w:{320,360,600}) {
    touch::Surface surface{w,800,Page::song,Dock::songRows};
    assert(touch::visibleRows(Page::song,Dock::songRows)==8);
    for (int r=11;r<=13;++r) {
      assert(surface.columnsAt(r)==3);
      for (int c=0;c<3;++c) {
        auto box=surface.bounds(r,c);
        assert(surface.hit((box.left+box.right)/2,(box.top+box.bottom)/2)==100+8*r+c);
      }
    }
  }
  for (int c=0;c<=4;++c) {
    touch::InstrumentHold name;
    int id=100+2*8+c;
    name.begin(Page::song,id,0);
    assert(!name.fire(449));
    assert(name.fire(450)==(c!=0));
    name.begin(Page::song,id,0);
    name.motion(-50,0,500);
    assert(!name.fire(500));
    name.begin(Page::song,id,0,Dock::menu);
    assert(!name.fire(500));
  }
  for (auto dock:{Dock::closed,Dock::selection,Dock::numeric,Dock::piano,Dock::chops,Dock::menu}) {
    int rows=touch::visibleRows(Page::phrase,dock);
    const bool picker=dock==Dock::piano || dock==Dock::chops;
    assert(rows==((dock==Dock::closed || dock==Dock::selection || picker) ? 9:8));
    int first=picker ? 2:3;
    assert(touch::gridFirst(Page::phrase,dock)==first);
    assert(touch::phraseOffset(16,dock)==16-rows);
    assert(touch::phraseOffset(-1,dock)==0);
    for (int top=0;top<=16-rows;++top) {
      for (int r=first;r<first+rows;++r) {
        int step=touch::phraseStep(top,r,dock);
        assert(step==top+r-first && step<16);
        assert(touch::gridRow(Page::phrase,dock,r));
        assert(touch::startsBeat(step)==(step==0 || step==4 || step==8 || step==12));
        for (int other=0;other<16;++other)
          assert((touch::beatColor(step)==touch::beatColor(other))==(step/4==other/4));
      }
    }
  }
  for(int n=1;n<=8;n++) for(int track=0;track<n;track++) {
    assert(touch::adjacentSongTrack(track,n,0)==track);
    int left=touch::adjacentSongTrack(track,n,1);
    int right=touch::adjacentSongTrack(track,n,-1);
    assert(left==(n<=4 || track>=4 ? track:std::min(n-1,track+4)));
    assert(right==(track<4 ? track:track-4));
    for(int c=1;c<=4;c++) {
      int bank=track/4*4;
      assert(touch::songTrack(bank,c)==bank+c-1);
      assert(touch::songTrack(bank,c+4)==4-bank+c-1);
    }
  }
  assert(touch::scale(-1,320,127)==0 && touch::scale(320,320,127)==127);
  assert(touch::scale(50,101,100)==50);
  touch::TapPair pair{124,0,touch::Page::slots,100};
  assert(pair.matches(124,0,touch::Page::slots,369));
  assert(!pair.matches(124,0,touch::Page::slots,370));
  assert(!pair.matches(132,1,touch::Page::slots,201));
  assert(!pair.matches(124,0,touch::Page::instruments,201));
  touch::InstrumentHold hold;
  for (int r=3;r<=11;++r) {
    hold.begin(touch::Page::phrase,100+r*8+2,100);
    assert(!hold.fire(549) && hold.fire(550) && !hold.fire(999));
    hold.begin(touch::Page::phrase,100+r*8+2,1);
    hold.motion(1,40,360);
    assert(!hold.fire(900));
    hold.begin(touch::Page::phrase,100+r*8+1,1);
    assert(!hold.fire(900));
    hold.begin(touch::Page::song,100+r*8+2,1);
    assert(!hold.fire(900));
  }
  for(auto d:{Dock::numeric,Dock::piano,Dock::selection}) {
    hold.begin(Page::phrase,100+11*8+2,1,d);
    assert(!hold.fire(900));
  }
  pair.delivered=true;
  assert(pair.matches(124,0,touch::Page::slots,369)); // still eligible for double tap
  for (int n=1;n<=128;++n) {
    int index=0;
    for (int page=0;page*12<n;++page)
      for (int r=11;r<=12;++r) for(int c=0;c<touch::chopColumns(n);++c)
        assert(touch::chopIndex(page,r,c,n)==index++);
    assert(index>=n);
  }
  for (int i=0;i<10;++i) assert(touch::chopDigit(11+i/5,i%5)==(i+1)%10);
  touch::RowDrag drag;
  assert(!drag.motion(400,397,50,400));
  assert(drag.motion(400,382,50,400) && drag.change==0);
  assert(drag.motion(400,310,50,400) && drag.change==2);
  assert(drag.motion(400,406,50,400) && drag.change==-2);
  assert(drag.motion(400,400,50,400) && drag.active);
  assert(touch::scrollPixels==0);
  int seen=0;
  for (int r=11;r<=12;++r) for(int c=0;c<(r==11?5:7);++c) {
    int id=touch::pianoKey(r,c);
    assert(id>=5 && id<19 && id%5<4);
    seen |= 1<<((id/5-1)*4+id%5);
  }
  assert(seen==4095);
  for (touch::Layout l : {touch::Layout{320,568}, {360,800}, {720,1560}, {800,800}, {960,540}}) {
    for (bool resume:{false,true}) {
      touch::TitleLayout title{l.width,l.height,resume};
      assert(title.top()>0 && title.logoWidth()<l.width);
      assert(title.menu()+title.rowHeight()*title.choices()<=l.height-title.top());
      assert(title.hit(l.width/2,title.menu()-1)==99);
      assert(title.hit(l.width/2,title.menu())==(resume ? 10:12));
      for (int i=0;i<title.choices();++i) {
        int y=title.menu()+title.rowHeight()*i;
        assert(title.hit(0,y)==title.action(i));
        assert(title.hit(l.width-1,y+title.rowHeight()-1)==title.action(i));
      }
      assert(title.hit(l.width/2,title.menu()+title.rowHeight()*title.choices())==99);
    }
    touch::Surface instruments{l.width,l.height,Page::instruments};
    touch::rootShortcut=true;
    assert(instruments.columnsAt(2)==3);
    assert(instruments.hit(l.width/2,instruments.y(2))==117);
    touch::musicRow=true;
    assert(instruments.columnsAt(2)==4);
    touch::Surface waveInfo{l.width,l.height,Page::sampler};
    assert(waveInfo.columnsAt(2)==2);
    assert(waveInfo.hit(l.width*3/4,waveInfo.y(2))==117);
    touch::Surface info{l.width,l.height,Page::sampleInfo};
    for (bool marker:{false,true}) for (bool pad:{false,true}) {
      touch::beatMarkerOpen=marker;
      touch::musicPad=pad;
      if (marker && !pad) {
        assert(info.columnsAt(12)==1 && info.columnsAt(13)==2 && info.columnsAt(14)==2);
        assert(info.y(touch::beatWaveBottom)>info.y(touch::beatWaveTop)+l.height/2);
      }
      for (int r=0;r<15;++r) for(int c=0;c<info.columnsAt(r);++c) {
        auto box=info.bounds(r,c);
        assert(info.hit((box.left+box.right)/2,(box.top+box.bottom)/2)==100+8*r+c);
      }
    }
    touch::beatMarkerOpen=touch::musicPad=touch::musicRow=false;
    touch::rootShortcut=false;
    assert(instruments.columnsAt(2)==2);
    touch::soundGroup=touch::SoundGroup::root;
    touch::Surface root{l.width,l.height,Page::sound};
    for (int r=1;r<=14;r++) {
      int count=(r==7 || r==8) ? 6:r==10 ? 5:r==11 || r==14 ? 4:r==12 ? 2:1;
      assert(root.columnsAt(r)==count);
      for (int c=0;c<count;c++) {
        auto b=root.bounds(r,c);
        assert(root.hit((b.left+b.right)/2,(b.top+b.bottom)/2)==100+8*r+c);
      }
    }
    touch::soundGroup=touch::SoundGroup::basic;
    assert(instruments.columnsAt(14)==3 && touch::tempoCell(Page::instruments,14,2));
    touch::Surface single{l.width,l.height,Page::phrase,Dock::step};
    assert(single.columnsAt(13)==4);
    for (int count=0;count<=3;count++) {
      touch::effectColumns=count;
      touch::Surface grid{l.width,l.height,Page::phrase};
      assert(grid.columnsAt(2)==4+count);
      for (int r=3;r<=11;r++) for (int c=0;c<4+count;c++) {
        assert(grid.columnsAt(r)==4+count);
        assert(touch::scrollGrid(Page::phrase,Dock::closed,100+r*8+c)==(c>0));
        assert(touch::scrollGrid(Page::phrase,Dock::selection,100+r*8+c)==(c>0));
        auto b=grid.bounds(r,c);
        assert(grid.hit(b.right-1,b.bottom-1)==100+r*8+c);
      }
    }
    touch::Surface song{l.width,l.height,Page::song};
    assert(song.columnsAt(1)==3);
    assert(song.hit(l.width*3/4,song.y(1))==110);
    assert(song.hit(l.width*3/4-1,song.y(1))==109);
    for (int n:{4,8,16,32,64,128}) {
      touch::chopPickerCount=n;
      touch::Surface picker{l.width,l.height,Page::phrase,touch::Dock::chops};
      assert(picker.columnsAt(11)==picker.columnsAt(12));
      assert(picker.columnsAt(13)==4);
      assert(picker.hit(l.width/3,picker.y(13))==205);
    }
    assert(touch::transportKey(Page::sampler,2)==3);
    assert(touch::transportKey(Page::sampler,3)==4);
    assert(touch::transportKey(Page::mixer,2)==2);
    for (auto v:touch::tabPages) {
      touch::Surface controls{l.width,l.height,v};
      int row=touch::tempoFooter(v)?14:1;
      int col=controls.columnsAt(row)-1;
      assert(touch::tempoCell(v,row,col));
      touch::tempoPage=v;
      for (bool beats:{false,true}) {
        touch::tappingTempo=beats;
        assert(controls.columnsAt(11)==(beats?1:5));
        for (int r=11;r<=13;++r) for (int c=0;c<controls.columnsAt(r);++c) {
          auto box=controls.bounds(r,c);
          assert(controls.hit(box.left,box.top)==100+r*8+c);
        }
      }
      touch::tempoPage=Page::detail;
      touch::tappingTempo=false;
    }
    assert(song.columnsAt(12)==5);
    assert(touch::scrollGrid(Page::song,touch::Dock::closed,100+12*8+4));
    assert(song.columnsAt(13)==5);
    assert(touch::scrollGrid(Page::song,Dock::closed,100+13*8+2));
    assert(!touch::scrollGrid(Page::song,Dock::closed,100+14*8+2));
    assert(touch::scrollGrid(Page::song,Dock::closed,100+2*8+1));
    for(int i=0;i<8;i++) {
      int r=12+i/4,c=i%4;
      assert(touch::trackRow(Page::phrase,Dock::closed,r));
      assert(touch::trackAt(Page::phrase,r,c)==i);
      assert(!touch::scrollGrid(Page::phrase,Dock::closed,100+r*8+c));
      assert(!touch::trackRow(Page::phrase,Dock::selection,r));
    }
    touch::Surface selection{l.width,l.height,Page::phrase,Dock::selection};
    assert(selection.columnsAt(1)==3 && selection.columnsAt(11)==4+touch::effectColumns);
    touch::Surface menu{l.width,l.height,Page::phrase,Dock::menu};
    assert(menu.columnsAt(1)==2);
    assert(menu.hit(l.width-1,menu.y(1)+1)==109);
    assert(selection.hit(l.width-1,selection.y(1)+1)==110);
    touch::evolveMenu=true;
    touch::Surface evolve{l.width,l.height,Page::batch};
    using E=touch::EvolvePanel;
    auto& rows=touch::evolvePanel;
    rows={};
    for (int id:{E::Title,E::Velocity,E::Help,E::Order,E::Activity,E::Add,E::Duration,
                 E::Recovery,E::Progress,E::Switches,E::Apply,E::Transport}) rows.append(id);
    rows.detail=E::Velocity;
    assert(evolve.columnsAt(2)==2 && evolve.columnsAt(3)==2);
    assert(evolve.columnsAt(9)==2 && evolve.columnsAt(11)==3);
    assert(evolve.columnsAt(12)==0 && evolve.y(12)==evolve.y(15));
    for (int r=0;r<rows.size;r++) {
      for (int c=0;c<evolve.columnsAt(r);c++) {
        auto box=evolve.bounds(r,c);
        assert(evolve.hit(box.left,box.top)==100+r*8+c);
        assert(evolve.hit(box.right-1,box.bottom-1)==100+r*8+c);
      }
    }
    rows={};
    touch::evolveMenu=false;
    assert(selection.columnsAt(12)==3 && selection.columnsAt(13)==4);
    assert(selection.hit(l.width*5/8,selection.y(13))==100+13*8+2);
    assert(selection.hit(l.width-1,selection.y(13))==100+13*8+3);
    touch::Surface steps{l.width,l.height,Page::phrase,Dock::stepEdit};
    for (int r=touch::stepFirstRail;r<=12;++r) {
      auto rail=steps.bounds(r,1);
      assert(rail.left>0 && rail.right<l.width);
      assert(steps.hit(rail.left,rail.top)==100+8*r+1);
      assert(steps.hit(rail.right,rail.top)==100+8*r+2);
      assert(!touch::scrollGrid(Page::phrase,Dock::stepEdit,100+r*8+1));
    }
    assert(touch::scrollGrid(Page::chain,touch::Dock::closed,100+11*8+1));
    for (int i=0;i<8;i++) {
      int r=11+i/4,c=i%4;
      assert(touch::trackRow(Page::chain,touch::Dock::tracks,r));
      assert(touch::trackAt(Page::chain,r,c)==i);
      assert(!touch::scrollGrid(Page::chain,touch::Dock::tracks,100+r*8+c));
    }
    touch::Surface chain{l.width,l.height,Page::chain};
    assert(touch::closedRows(Page::chain)==12);
    assert(chain.columnsAt(1)==3 && !touch::gridRow(Page::chain,Dock::closed,1));
    for(int r=2;r<=13;r++) {
      assert(chain.columnsAt(r)==3);
      assert(touch::scrollGrid(Page::chain,touch::Dock::closed,100+r*8));
      assert(!touch::trackRow(Page::chain,touch::Dock::closed,r));
    }
    touch::RowDrag swipe;
    assert(swipe.lateralMotion(50,5,l.width));
    assert(swipe.direction(-l.width/3,10,l.width)==1);
    assert(swipe.direction(l.width/3,10,l.width)==-1);
    assert(!swipe.direction(9,1,l.width));
    touch::RowDrag vertical;
    assert(vertical.motion(100,50,40,l.width));
    assert(!vertical.lateralMotion(200,40,l.width));
    touch::scrollPixels=0;
    assert(touch::waveBottom()==14);
    touch::sampleActions=true;
    assert(touch::waveBottom()==13);
    touch::sampleActions=false;
    touch::returnToPhrase=true;
    touch::Surface fromPhrase{l.width,l.height,Page::sampler};
    assert(touch::waveBottom()==13 && fromPhrase.columnsAt(13)==1);
    touch::sampleActions=true;
    assert(touch::waveBottom()==12 && fromPhrase.columnsAt(12)==1 && fromPhrase.columnsAt(13)==3);
    touch::sampleActions=false;
    touch::returnToPhrase=false;
    touch::chopOpen=touch::trimOpen=true;
    assert(touch::waveBottom()==14);
    touch::chopOpen=touch::trimOpen=false;
    touch::Surface mainSample{l.width,l.height,Page::sampler};
    assert(mainSample.columnsAt(14)==3);
    assert(mainSample.hit(l.width/2,mainSample.y(14))==213);
    touch::chopOpen=true;
    assert(touch::waveBottom()==10);
    assert(mainSample.hit(0,mainSample.y(10))==180);
    assert(mainSample.hit(l.width-1,mainSample.y(10))==181);
    touch::chopHome=true;
    for (int c=0;c<3;c++)
      assert(mainSample.hit(l.width*(2*c+1)/6,mainSample.y(10))==180+c);
    touch::chopHome=false;
    touch::harmonyOpen=true;
    assert(touch::waveBottom()==13);
    touch::harmonyGrid=true;
    assert(touch::waveBottom()==12 && mainSample.columnsAt(12)==1);
    assert(mainSample.hit(l.width-1,mainSample.y(12))==196);
    assert(mainSample.hit(l.width-1,mainSample.y(13))==205);
    assert(mainSample.hit(l.width-1,mainSample.y(14))==213);
    touch::harmonyGrid=touch::harmonyOpen=false;
    touch::beatChopOpen=true;
    for (int r=10;r<=14;++r) {
      assert(mainSample.columnsAt(r)==2);
      assert(mainSample.hit(l.width-1,mainSample.y(r))==101+8*r);
    }
    touch::beatChopOpen=false;
    touch::manualOpen=true;
    assert(touch::waveBottom()==13 && mainSample.columnsAt(13)==3);
    touch::manualOpen=false;
    touch::processOpen=true;
    touch::Surface chops{l.width,l.height,Page::sampler};
    assert(chops.hit(0,chops.y(3))==124);
    assert(chops.hit(l.width-1,chops.y(3))==125);
    touch::processOpen=touch::chopOpen=false;
    touch::effectColumns=0;
    touch::trackFXOpen=true;
    touch::Surface effects{l.width,l.height,Page::mixer};
    for (int r=0;r<15;++r) {
      int count=r==0?6:r==1?5:r<=3?4:r==4 || r==13?2:r==14?3:1;
      assert(effects.columnsAt(r)==count);
      for (int c=0;c<count;++c) {
        auto box=effects.bounds(r,c);
        assert(effects.hit((box.left+box.right)/2,(box.top+box.bottom)/2)==100+8*r+c);
      }
    }
    touch::interactionOpen=true;
    for (int r=0;r<15;++r) {
      int count=r==0?6:r==1?5:r==3 || r==4?4:r==6 || r==14?2:1;
      assert(effects.columnsAt(r)==count);
      for (int c=0;c<count;++c) {
        auto box=effects.bounds(r,c);
        assert(effects.hit((box.left+box.right)/2,(box.top+box.bottom)/2)==100+8*r+c);
      }
    }
    touch::interactionOpen=false;
    touch::trackFXOpen=false;
    for (auto page : {Page::arrange, Page::batch, Page::song, Page::chain, Page::phrase, Page::sampler, Page::inputs,
                      Page::mixer, Page::types, Page::sources, Page::slots, Page::instruments, Page::sound, Page::fxPick, Page::fxList, Page::fxValue}) {
      for (auto dock:{touch::Dock::tracks,touch::Dock::selection,touch::Dock::closed,touch::Dock::numeric,touch::Dock::piano,touch::Dock::chops,touch::Dock::chopNumber,touch::Dock::menu,touch::Dock::step,touch::Dock::chains}) {
      touch::Surface grid{l.width,l.height,page,dock};
      if (page==Page::arrange) {
        assert(grid.columnsAt(2)==3 && grid.columnsAt(14)==3);
        for (int r=3;r<=12;++r) {
          assert(grid.columnsAt(r)==1);
          assert(grid.hit(l.width-1,grid.y(r))==100+8*r);
        }
      }
      if (page==Page::types || page==Page::instruments) {
        for (int r=3;r<=9;++r) {
          assert(grid.columnsAt(r)==1);
          assert(grid.hit(1,grid.y(r))==grid.hit(l.width-1,grid.y(r+1)-1));
        }
      }
      if (touch::hasTabs(page)) {
        assert(grid.columnsAt(0)==6);
        for (int i=0;i<6;++i) {
          auto b=grid.bounds(0,i);
          assert(b.left==l.width*(i%3)/3);
          assert(b.top==(i<3 ? grid.y(0):(grid.y(0)+grid.y(1))/2));
          assert(grid.hit((b.left+b.right)/2,(b.top+b.bottom)/2)==100+i);
        }
      }
      if (page==Page::chain && dock==touch::Dock::chains) {
        assert(grid.columnsAt(13)==2);
        assert(grid.hit(l.width*2/3-1,grid.y(13))==204);
        assert(grid.hit(l.width*2/3,grid.y(13))==205);
      }
      if (page==Page::phrase && dock==touch::Dock::closed)
        assert(grid.columnsAt(3+touch::closedRows(page))==4 && grid.columnsAt(4+touch::closedRows(page))==4);
      for (int y=grid.y(0);y<grid.y(15);++y) {
        int row=(grid.hit(0,y)-100)/8;
        assert(row>=0 && row<15 && grid.columnsAt(row)>0);
      }
      assert(grid.hit(0,grid.y(0)-1)==-1 && grid.hit(0,grid.y(grid.count))==-1);
      assert(grid.hit(-1,grid.y(1))==-1 && grid.hit(l.width,grid.y(1))==-1);
      for (int r=0; r<grid.count; ++r) {
        for (int c=0; c<grid.columnsAt(r); ++c) {
          auto b=grid.bounds(r,c);
          assert(grid.hit(b.left,b.top)==100+r*8+c);
          assert(grid.hit(b.right-1,b.bottom-1)==100+r*8+c);
        }
      }
      }
    }
    assert(l.hit(0,l.top()-1)==-1 && l.hit(0,l.bottom())==-1);
    assert(l.hit(-1,l.top())==-1 && l.hit(l.width,l.top())==-1);
    for (int r=0; r<touch::rows; ++r) {
      assert(l.y(r+1)>l.y(r));
      for (int c=0; c<touch::columns(r); ++c) {
        assert(l.hit(l.x(r,c),l.y(r))==r*5+c);
        assert(l.hit(l.x(r,c+1)-1,l.y(r+1)-1)==r*5+c);
      }
    }
  }
}
