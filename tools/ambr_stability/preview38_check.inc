// Preview 38a. Replays production step and pointer handlers with a simulated
// screen, then measures real audio and project I/O. Run only via run.sh in
// its temporary directory. Numeric impulses, no user files or audio device.
#include "touch_panel.h"
#include "touch_batch.h"
#include "touch_song.h"
#include "touch_evolve_view.h"
#include "touch_step_editor.h"
#include "phrase_print.h"

namespace touch::study38 {
using S=StepEditor;
using E=EvolveSettings;
struct Signal {
  std::unique_ptr<ChipNomadState,decltype(&chipnomadDestroy)> s{chipnomadCreate(),chipnomadDestroy};
  Project& p=s->project;
  Phrase& ph=p.phrases[0];
  Signal() {
    projectInitTouchSong(&p);
    p.tickRate=32;
    for (auto& row:p.song) for (auto& cell:row) cell=EMPTY_VALUE_16;
    p.song[0][0]=0;
    chainClear(&p.chains[0]);
    p.chains[0].rows[0].phrase=0;
    phraseClear(&ph);
    p.trackVolume[0]=100;
    auto& inst=p.instruments[0];
    getInstrumentFunctions(InstrumentType::Sample).init(&inst);
    inst.volume=160;
    auto& a=inst.chip.sample;
    a.channels=1; a.sampleRate=8000; a.frameCount=32;
    a.attack=a.decay=a.release=0; a.sustain=255; a.speedPercent=100;
    a.data=static_cast<int16_t*>(std::malloc(a.frameCount*sizeof(int16_t)));
    require(a.data,"signal");
    std::fill_n(a.data,a.frameCount,4096);
    auto& row=ph.rows[6];
    row.note=48; row.instrument=0; row.volume=100;
  }
  void start() {
    chipnomadInitChips(s.get(),8000,nullptr);
    require(chipnomadQueuePlaybackStartSong(s.get(),0,0,1),"transport");
  }
  std::vector<int> play(int frames,int block) {
    std::vector<int> at;
    float out[512];
    require(block>0 && block<=256,"buffer");
    for (int i=0;i<frames;i+=block) {
      const int n=std::min(block,frames-i);
      require(chipnomadRender(s.get(),out,n)==n,"render");
      for (int j=0;j<n;++j)
        if (out[2*j]>.00125f && (at.empty() || i+j-at.back()>96)) at.push_back(i+j);
    }
    return at;
  }
};

static void printRange() {
  for (int sign:{-1,1}) for (int beat:{4,5,6}) {
    Signal x;
    auto& e=x.ph.evolve;
    e.select(6,true);
    e.timing=beat; e.timingBeats=1; e.timingMode=E::Together;
    e.timingDirection=sign<0 ? E::Ahead:E::Behind;
    e.duration=e.recovery=0;
    x.start();
    auto& capture=*chipnomadPhrasePrint(x.s.get());
    require(capture.request(0,0,0,8),"print");
    x.play(825*250,117);
    auto& saved=x.p.phrases[1];
    require(capture.read(saved) && saved.steps()==128 && !saved.evolve.enabled(),"8 bars");
    x.p.chains[0].rows[1].phrase=1;
    const int row=118;
    const int before=S::offset(saved.rows[row],x.p.tickRate);
    S ed;
    ed.begin(x.p,1,0,0,StepMask::single(row),0,false);
    require(ed.fine,"printed step");
    ed.origin=ed.value(S::Timing,x.p.tickRate);
    ed.swipe(x.p,sign*36,360);
    const int after=ed.value(S::Timing,x.p.tickRate);
    ed.swipe(x.p,0,360);
    const int back=ed.value(S::Timing,x.p.tickRate);
    ed.key=S::Timing;
    std::snprintf(ed.input,sizeof ed.input,"%.3f",before*.001);
    const bool accepted=ed.accept(x.p);
    std::printf("print row=119 beat_index=%d stored_us=%d swipe_us=%d back_us=%d reenter_ok=%d\n",
      beat,before,after,back,int(accepted));
    require(back==before && accepted && !ed.changed(x.p),"exact return and re-entry");
    require(after==sign*std::min(750000,std::abs(before)+25000),"print range");
    ed.close();
    require(before==S::offset(saved.rows[row],x.p.tickRate),"cancel changed source");
    require(projectSave(&x.p,"review38.cct")==0,"save");
    Signal loaded;
    require(projectLoad(&loaded.p,"review38.cct")==0,"reopen");
    const auto& copy=loaded.p.phrases[1];
    require(copy.steps()==128 && !copy.evolve.enabled(),"reloaded Print");
    for (int r=0;r<128;++r)
      require(S::offset(copy.rows[r],loaded.p.tickRate)==S::offset(saved.rows[r],x.p.tickRate),"reload timing");
  }
  std::puts("Print save/reload 6 x 128 offsets match");
}

static void groove() {
  for (int block:{117,250}) for (int speed:{6,5,7}) {
    auto attack=[&](int kind) {
      Signal x;
      x.p.grooves[0].speed[0]=speed;
      x.p.grooves[0].speed[1]=EMPTY_VALUE_8;
      S ed;
      ed.begin(x.p,0,0,0,StepMask::single(6),0,false);
      require(ed.fine==(speed==6) && ed.ticks==(speed!=6),"groove editor capability");
      if (kind==2) {
        ed.ticks=true;
        ed.set(x.p,S::Timing,2);
      } else if (ed.fine) ed.set(x.p,S::Timing,kind*62500);
      else {
        // Simulate an existing project saved before the groove changed.
        ed.draft.rows[6].dynamics.micros=kind*62500;
        ed.draft.rows[6].dynamics.wideTiming=kind!=0;
      }
      x.ph=ed.draft;
      x.start();
      auto a=x.play(16*speed*250,block);
      require(a.size()==1,"isolated attack count");
      return a.front();
    };
    int dry=attack(0),early=attack(-1),late=attack(1),ticks=attack(2);
    std::printf("groove ticks=%d block=%d base_frame=%d minus62.5ms=%d plus62.5ms=%d plus2ticks=%d\n",
      speed,block,dry,early-dry,late-dry,ticks-dry);
    if (speed!=6) require(early==dry && late==dry && ticks-dry==500,"ticks only");
    if (speed==6) require(early-dry==-500 && late-dry==500 && ticks-dry==500,"normal groove");
  }
}

static void sharedClock() {
  // Independent speed commands before entering a shared phrase.
  Signal x;
  x.p.song[0][1]=1;
  chainClear(&x.p.chains[1]);
  for (int i=0;i<2;++i) {
    auto& chain=x.p.chains[i];
    chain.rows[0].phrase=1+i;
    chain.rows[1].phrase=0;
    phraseClear(&x.p.phrases[1+i]);
    x.p.phrases[1+i].length=1;
  }
  x.p.phrases[2].rows[0].fx[0]={fxSPD,uint8_t(x.p.signedTrackSpeed ? 1:10)};
  x.start();
  x.play(4000,117);
  const auto* status=chipnomadGetPlaybackStatus(x.s.get());
  const auto& a=status->tracks[0];
  const auto& b=status->tracks[1];
  std::printf("shared phrase tracks: chain rows=%d,%d speed=%d,%d fine=%d,%d\n",
    a.chainRow,b.chainRow,a.speedRatio,b.speedRatio,S::fineClock(x.p,&a),S::fineClock(x.p,&b));
  require(a.chainRow==1 && b.chainRow==1 && S::fineClock(x.p,&a) &&
          S::differentSpeed(x.p,&b) && !S::fineClock(x.p,&b),"shared track timing");
}

// Only the window, transport UI and the write boundary are simulated.
// Actual history and canonical isolation use test_touch_phrase_cursor.
namespace screen {
static int screenPhrase,track,song,bar,focus,stepField,stepTop,songTop,chainTop,changes,refresh;
static int *currentScreen=&screenPhrase,*pSongTrack=&track,*pSongRow=&song,*pChainRow=&bar;
static ChipNomadState* chipnomadState;
static Dock tools;
static Batch batch;
static bool batchOpen;
static S steps;
static EvolveMarks evolveMarks;
static struct { int top=0; int maxTop() const { return 0; } } arrangement;
static Page page() { return Page::phrase; }
static Dock dock() { return tools; }
static int touchPhraseIndex() { return 0; }
static int touchPhraseRow() { return focus; }
static uint64_t editHistoryRevision() { return changes; }
static void touchSelectStep(int row,int) { focus=row; }
static void touchInvalidate() {}
static void appPublishProjectEdit() { ++refresh; }
static void dragSong(int,int) {}
static auto swipeTracks=[](Page,int) {};
static void scroll(int delta) { stepTop=phraseOffset(stepTop+delta,tools); }
static constexpr int MESSAGE_TIME=0,MESSAGE_TIME_ERROR=1;
static void screenMessage(int,const char*) {}
static const char* number(const char* fmt,int n) {
  static char text[64]; std::snprintf(text,sizeof text,fmt,n); return text;
}
static bool touchCommitSteps(int id,const Phrase& preview) {
  ++changes;
  chipnomadState->project.phrases[id]=preview;
  return true;
}
#include "touch_step_editor.inc"
#include "touch_grid.inc"

static void dragStudy() {
  Signal x;
  chipnomadState=x.s.get();
  x.ph.length=128;
  activeSteps=128;
  const int index=6;
  auto& r=x.ph.rows[index];
  int vertical=0;
  for (int w:{320,360,720,1080}) {
    const int h=w*2;
    for (int scenario=0;scenario<5;++scenario) {
      r.timing=0; r.dynamics={};
      stepTop=3;
      tools=Dock::closed;
      const Surface grid{w,h,page(),tools};
      auto b=grid.bounds(6,1);
      const int px=(b.right+b.left)/2,py=(b.bottom+b.top)/2;
      const int count=changes;
      require(beginGrid(100+6*8+1,px,py,w,h),"start pointer");
      if (scenario==0) moveGrid(px,py-h/8,w,h,100,false);
      if (scenario==1) moveGrid(px+w/30,py-h/20,w,h,110,false);
      if (scenario==2) moveGrid(px+w/5,py,w,h,120,false);
      if (scenario==3) moveGrid(px+w/30,py,w,h,130,false);
      if (scenario==4) moveGrid(px+w/5,py,w,h,140,false);
      if (scenario==2) cancelGrid();
      else if (scenario==4) moveGrid(px+w/5,py,w,h,200,true);
      else moveGrid(px+w/12,py-h/3,w,h,200,true);
      const int delta=S::offset(r,x.p.tickRate);
      if (scenario<2) { require(changes==count && stepTop>3,"vertical"); ++vertical; }
      if (scenario==2) require(!steps.active() && changes==count,"cancel swipe");
      if (scenario==3) require(changes==count && stepTop>3 && delta==0,"curved scroll");
      if (scenario==3) std::printf("bend width=%d first_dx=%d final_dy=%d scroll=%d writes=%d offset_us=%d\n",
        w,w/30,-h/3,stepTop-3,changes-count,delta);
      if (scenario==4) require(changes==count+1 && std::abs(delta-50000)<=100,"deliberate swipe");
    }
  }
  std::printf("vertical/diagonal controls=%d no edits; cancelled swipes=4; intentional=4\n",vertical);
  r.timing=0;
  r.dynamics={}; r.dynamics.micros=125000; r.dynamics.wideTiming=1;
  require(beginSteps(StepMask::single(index),false),"panel");
  std::printf("units original=%s ",stepCell(9,2));
  Surface layout{360,800,page(),tools};
  for (auto event:{Contact::down,Contact::up}) stepContact(event,1,16,layout.y(9)+2,360,800,550);
  require(std::strcmp(stepCell(9,2),"+4 ticks")==0 && !steps.changed(x.p),"tick total");
  std::printf("ticks=%s actual_us=%d ",stepCell(9,2),noteShift(index));
  stepTap(13,0);
  std::printf("cancel_us=%d\n",noteShift(index));
  x.ph.rows[7]=r;
  x.ph.rows[7].dynamics.micros=-62500;
  StepMask pair=StepMask::single(6);
  pair|=StepMask::single(7);
  require(beginSteps(pair,true),"mixed");
  std::printf("mixed before=%s ",stepCell(9,2));
  for (auto event:{Contact::down,Contact::up}) stepContact(event,1,16,layout.y(9)+2,360,800,1200);
  require(std::strcmp(stepCell(9,2),"Mixed ticks")==0 && !steps.changed(x.p),"mixed ticks");
  std::printf("ticks=%s ",stepCell(9,2));
  stepTap(9,2);
  stepTap(12,1);
  stepTap(13,1);
  std::printf("after_Set_0_us=%d,%d ",noteShift(6),noteShift(7));
  stepTap(13,0);
  std::printf("cancel_us=%d,%d\n",noteShift(6),noteShift(7));
  require(noteShift(6)==125000 && noteShift(7)==-62500,"cancel mixed");
  int old=refresh;
  for (int i=0;i<10;++i) {
    require(beginSteps(StepMask::single(index),false),"panel");
    stepTap(13,1);
  }
  require(refresh==old,"no project update on read-only exit");
  std::printf("tools_no_edits=10 refresh_requests=%d\n",refresh-old);
  chipnomadState=nullptr;
  activeSteps=16;
}
}
static void closeHits() {
  // At 8 kHz and 80 BPM each step is 1,500 frames and each tick is 250.
  for (int block:{117,250}) for (int first:{150000,165000}) {
    Signal x;
    x.ph.rows[7]=x.ph.rows[6];
    S ed;
    ed.begin(x.p,0,0,0,StepMask::single(6),0,false);
    ed.set(x.p,S::Timing,first);
    ed.select(x.p,StepMask::single(7),0);
    ed.set(x.p,S::Timing,-10000);
    x.ph=ed.draft;
    x.start();
    auto at=x.play(24000,block);
    std::printf("pair block=%d intended=%d,10420 count=%zu actual=",block,9000+first/125,at.size());
    for (auto v:at) std::printf(" %d",v);
    std::puts("");
  }
  for (bool done:{false,true}) for (int time:{8000,9500}) {
    Signal x;
    x.start();
    x.play(1000,117);
    S ed;
    ed.begin(x.p,0,0,0,StepMask::single(6),0,false);
    ed.set(x.p,S::Timing,125000);
    require(chipnomadQueueRhythmPreview(x.s.get(),0,ed.draft,x.p.grooveSettings),"late");
    auto at=x.play(time-1000,117);
    require(at.empty(),"early sound");
    ed.published(x.p);
    require(ed.previewSent,"accepted draft");
    if (done) x.ph=ed.draft;
    ed.close();
    require(chipnomadQueueProjectRefresh(x.s.get()),"committed state");
    at=x.play(36000-time,117);
    std::printf("%s_frame=%d original=9000,33000 heard=",done ? "done":"cancel",time);
    for (auto v:at) std::printf(" %d",v+time);
    std::puts("");
    require(at.size()==2 && at.front()+time==(done || time>9000 ? 10000:9000) &&
            at.back()+time==(done ? 34000:33000),"first hit and next loop");
  }
}

static void untouched() {
  Fixture a(48000,123,Live,Edge::None,true,true), b(48000,123,Live,Edge::None,true,true);
  combined25(a); combined25(b);
  int unequal=0,status=0,refreshes=0;
  double delta=0;
  float x[512],y[512];
  Stats stats;
  constexpr int blocks=3750;
  for (int i=0;i<blocks;++i) {
    if (i%94==47) {
      require(chipnomadQueueProjectRefresh(b.s.get()),"tools exit");
      ++refreshes;
    }
    a.render(x,256); b.render(y,256);
    for (int k=0;k<512;++k) {
      unequal+=x[k]!=y[k];
      delta=std::max(delta,std::abs(double(x[k])-y[k]));
    }
    stats.check(y,256);
    if (i%94==93) {
      stats.inspect(b);
      const auto& l=*chipnomadGetPlaybackStatus(a.s.get());
      const auto& r=*chipnomadGetPlaybackStatus(b.s.get());
      for (int t=0;t<8;++t)
        status+=l.evolve[t].ticks!=r.evolve[t].ticks ||
          l.lastAge[t].percent!=r.lastAge[t].percent ||
          l.tracks[t].drift.offset!=r.tracks[t].drift.offset;
    }
  }
  require(stats.ages==255 && stats.evolves==255,"tracks exercised");
  require(!unequal && !status,"no-op refresh control");
  std::printf("control forced refreshes=%d changed_pcm=%d/%d max_delta=%g status_differences=%d\n",
    refreshes,unequal,blocks*512,delta,status);
}

struct Distribution {
  std::vector<double> samples;
  int over=0;
  void add(double us,double budget) {
    samples.push_back(us);
    over+=us>budget;
  }
  void report(const char* label) {
    if (samples.empty()) return;
    std::sort(samples.begin(),samples.end());
    const size_t last=samples.size()-1;
    std::printf(" %s n=%zu us p50=%.1f p95=%.1f p99=%.1f max=%.1f over=%d\n",label,
      samples.size(),samples[last/2],samples[last*95/100],samples[last*99/100],samples.back(),over);
  }
};

static void cost(int block,int seconds,bool dense) {
  constexpr int hz=48000;
  Fixture f(hz,123,Live,dense ? Edge::Dense:Edge::None,true,true);
  combined25(f);
  auto& ph=f.p.phrases[3];
  require(ph.steps()==128,"long phrase");
  StepMask mask{};
  for (int i=0;i<128;++i) mask|=StepMask::single(i);
  S ed;
  ed.begin(f.p,3,3,0,mask,0,true);
  require(ed.count[S::Timing]==128 && ed.fine,"timing selection");
  const int count=hz*seconds/block;
  const double budget=block*1e6/hz;
  float out[1024]{};
  Distribution mix[3],ui[3],wall;
  for (auto& m:mix) { m.samples.resize(count); m.samples.clear(); }
  for (auto& m:ui) { m.samples.resize(count); m.samples.clear(); }
  wall.samples.resize(count); wall.samples.clear();
  Stats stats;
  double total=0;
  int pending=0,previous=-1,blocked=0;
  const int warm=hz*4/block;
  long start=0,peak=0;
  // Alternate a second of dragging and a second without edits. Revert
  // the draft once a second during the transition back to normal playback.
  for (int i=-warm;i<count;++i) {
    if (i==0) { start=peak=rssKiB(); allocations=frees=0; }
    int frame=(i+warm)*block;
    const int event=frame/(hz/60);
    if (event!=previous && event) {
      const bool moving=(event/60)%2;
      if (moving || event%60==0) {
        const int type=moving ? 1:2;
        const double a=now(CLOCK_THREAD_CPUTIME_ID);
        int accepted;
        if (moving) {
          ed.set(f.p,S::Timing,((event%60)-30)*1000);
          accepted=chipnomadQueueRhythmPreview(f.s.get(),3,ed.draft,f.p.grooveSettings);
        } else {
          accepted=chipnomadQueueProjectRefresh(f.s.get());
        }
        const double us=now(CLOCK_THREAD_CPUTIME_ID)-a;
        if (accepted) pending=type;
        else ++blocked;
        if (i>=0) ui[type].add(us,16666.67);
      }
    }
    previous=event;
    const auto tick=f.s->linkPhaseTicks;
    const double a=now(CLOCK_THREAD_CPUTIME_ID);
    const double b=now(CLOCK_MONOTONIC);
    f.render(out,block);
    const double elapsed=now(CLOCK_MONOTONIC)-b;
    const double work=now(CLOCK_THREAD_CPUTIME_ID)-a;
    int type=0;
    if (tick!=f.s->linkPhaseTicks) { type=pending; pending=0; }
    if (i<0) continue;
    wall.add(elapsed,budget);
    mix[type].add(work,budget);
    total+=work;
    stats.check(out,block);
    if (i%187==0) { stats.inspect(f); peak=std::max(peak,rssKiB()); }
  }
  std::printf("stress block=%d sec=%d dense=%d budget_us=%.2f render_CPU_pct_one_core=%.3f queue_rejected=%d\n",
    block,seconds,int(dense),budget,total*100/(count*budget),blocked);
  std::printf(" rss_KiB_start/peak/end=%ld/%ld/%ld alloc/free=%ld/%ld peak=%.5f age/evolve/memory_mask=%02x/%02x/%02x\n",
    start,peak,rssKiB(),allocations,frees,stats.peak,stats.ages,stats.evolves,stats.remembered);
  mix[0].report("cpu_other"); mix[1].report("cpu_phrase"); mix[2].report("cpu_project");
  ui[1].report("producer_phrase"); ui[2].report("producer_project"); wall.report("elapsed_all");
  require(!blocked && !allocations && !frees,"queue or audio allocation");
  require(!ph.rows[0].dynamics.micros && !ph.rows[127].dynamics.micros,"editor draft leak");
}
static void run() {
  std::printf("sizes phrase=%zu row=%zu StepEditor=%zu\n",sizeof(Phrase),sizeof(PhraseRow),sizeof(S));
  printRange();
  groove();
  sharedClock();
  screen::dragStudy();
  closeHits();
  untouched();
  cost(256,120,false);
  cost(128,60,true);
  cost(512,60,true);
}
}
