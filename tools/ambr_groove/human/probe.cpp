// Feasibility study, not part of the application. Use only a scratch directory.
// Retain the study model as an independent reference for Preview 50.
#include "chipnomad_lib.h"
#include "project_utils.h"
#include "touch_batch.h"
#include <cassert>
#include <cstdio>
#include <memory>
#include <vector>

using namespace touch;
using Accent=PatternAccent;
enum Motion { Dry, Current, Uniform, Centered, Selected };

// PatternAccent::Result::kept only describes would-be soft hits. Strong or
// Flat hits can also feed a following note without its own volume.
static StepMask keepLevel(const RhythmSuggestions& plan) {
  const auto& a=plan.accent;
  auto hits=plan.added();
  bool protect=a.protectEnd;
  StepMask keep;
  for (int i=15;i>=0;--i) {
    if (hits.has(i)) {
      if (protect || (a.variableEnd && a.protectEnd)) keep|=StepMask::single(i);
      protect=false;
    } else if (a.inherits&(1u<<i)) protect=true;
    else if (a.reset&(1u<<i)) protect=false;
  }
  return keep;
}

// Candidate: draw by physical step, independently for time and level.
// The same proposal always starts from the original, including any chosen swing.
static bool vary(Phrase& out,const RhythmSuggestions& plan,const Batch& rnd,
                 int amount,bool soft,bool centered) {
  if (!amount) return true;
  auto targets=soft ? plan.softHits():plan.added();
  if (!targets || plan.blocked() || plan.groove.status!=PatternGroove::Ready) return false;
  const auto keep=keepLevel(plan);
  const auto levels=plan.levels();
  int base=plan.sounds[plan.sound].level;
  const int mid=(base+levels.low)/2;
  for (int i=0;i<16;++i) if(targets.has(i)) {
    auto draw=[&](int lane,int scale) {
      auto a=rnd.between(i,lane,-1000,1000);
      auto b=centered ? rnd.between(i,lane+1,-1000,1000):a;
      return int(std::lround((a+b)*scale/2000.));
    };
    auto& row=out.rows[i];
    row.dynamics.micros+=draw(0,120*amount);
    row.dynamics.wideTiming=row.dynamics.micros!=0;
    if (keep.has(i)) continue;
    int lo=1,hi=PHRASE_VOLUME_MAX;
    if (levels.soft) {
      if (levels.soft&(1u<<i)) hi=mid;
      else lo=mid+1;
    }
    const int span=row.volume*16*amount/10000;
    row.setLevel(std::clamp(int(row.volume)+draw(3,span),lo,hi));
  }
  return true;
}

struct Rig {
  std::unique_ptr<ChipNomadState,decltype(&chipnomadDestroy)> chip{chipnomadCreate(),chipnomadDestroy};
  Project& p=chip->project;
  Phrase& original=p.phrases[0];
  RhythmSuggestions plan;
  Batch rnd;
  int hz,bar;
  Rig(int bpm=80,int rate=48000):hz(rate),bar(240*hz/bpm) {
    projectInitTouchSong(&p);p.tickRate=.4f*bpm;
    for (auto& row:p.song) for (auto& id:row) id=EMPTY_VALUE_16;
    p.song[0][0]=0;chainClear(&p.chains[0]);p.chains[0].rows[0].phrase=0;
    phraseClear(&original);p.trackVolume[0]=100;
    auto& inst=p.instruments[0];
    getInstrumentFunctions(InstrumentType::Sample).init(&inst);inst.volume=160;
    auto& a=inst.chip.sample;
    a.channels=1;a.sampleRate=hz;a.frameCount=32;
    a.attack=a.decay=a.release=0;a.sustain=255;
    a.data=static_cast<int16_t*>(malloc(32*sizeof(int16_t)));
    assert(a.data);std::fill_n(a.data,32,4096);
    writeNote(original.rows[0],48,0);original.rows[0].volume=100;
    rnd.seed=50;
    pattern();
  }
  void pattern(int hits=8,PatternGroove::Mode mode=PatternGroove::Straight,int mask=0xffff) {
    plan.begin(p,original,mask,0,0,true);plan.style=plan.Euclidean;plan.hits=hits;
    plan.accent.scan(p,0,0,0,0);plan.accent.mode=Accent::Beat;
    auto& g=plan.groove;
    g.scan(p,original,0);g.mode=mode;g.status=plan.clockStatus(p,nullptr);
    plan.rebuild();
  }
  Phrase draft(Motion m,int amount=50,bool soft=true) const {
    Phrase out=original;
    assert(plan.apply(out.rows,16));
    if (m==Current || m==Selected) {
      // Existing Humanize after Apply. Seed fixed solely for comparison.
      Batch b=rnd;b.op=BatchOp::humanize;b.range(0,15);
      if(m==Selected) b.mask=plan.softHits();
      b.apply(out.rows,p.pitchTable.length,16);
    } else if (m!=Dry) assert(vary(out,plan,rnd,amount,soft,m==Centered));
    if (m==Centered) {
      // Use the production implementation on the exact same inputs.
      auto editor=plan;
      editor.human.open(soft);
      editor.human.amount=amount;
      editor.human.take=rnd.seed-50u;
      editor.checkTails();
      auto actual=original;
      if (editor.groove.collision) {
        assert(!editor.apply(actual.rows,16));
        assert(!memcmp(actual.rows,original.rows,sizeof(actual.rows)));
      } else {
        assert(editor.apply(actual.rows,16));
        assert(!memcmp(actual.rows,out.rows,sizeof(actual.rows)));
        return actual;
      }
    }
    return out;
  }
  void start() {
    chipnomadInitChips(chip.get(),hz,nullptr);
    assert(chipnomadQueuePlaybackStartSong(chip.get(),0,0,1));
  }
  struct Audio { std::vector<int> on;std::vector<float> peaks; };
  Audio render(int frames,int block) {
    Audio result;float samples[512];
    for(int k=0;k<frames;k+=block) {
      int n=std::min(block,frames-k);
      assert(chipnomadRender(chip.get(),samples,n)==n);
      for(int j=0;j<n;++j) {
        const auto v=samples[2*j];
        if (v<=.00125f) continue;
        if (result.on.empty() || k+j-result.on.back()>hz/80) {
          result.on.push_back(k+j);result.peaks.push_back(v);
        } else result.peaks.back()=std::max(v,result.peaks.back());
      }
    }
    return result;
  }
};

static void compare() {
  Rig x;
  assert(x.plan.added()==StepMask(0x5554) && x.plan.softHits()==StepMask(0x4444));
  for (auto m:{Dry,Current,Uniform,Centered,Selected}) {
    const auto ph=x.draft(m);
    printf("Example %d (us/level):",int(m));
    for(int i=0;i<16;i+=2) {
      auto& r=ph.rows[i];printf(" %+d/%d",StepEditor::offset(r,x.p.tickRate),r.volume);
    }
    puts("");
  }
  // Also measure the actual three-choice entry path.
  auto straight=x.draft(Dry);
  Batch legacy;legacy.op=BatchOp::humanize;legacy.range(0,15);
  HumanChoices choices;choices.suggest(legacy);
  int own=0,all=0;
  for(int k=0;k<3;++k) {
    choices.choose(legacy,k);
    auto test=choices.preview(straight,x.p.pitchTable.length);
    for(int i=0;i<16;i+=4) if (test.rows[i].timing || test.rows[i].volume!=straight.rows[i].volume) {
      own+=i==0;++all;
    }
  }
  printf("Humanize all rows, first three suggestions: original hit changed %d/3, pulse hits changed %d/12.\n",own,all);
  for(auto m:{Current,Uniform,Centered,Selected}) {
    double t2=0,v2=0;
    int edge=0,zero=0,count=0,changes=0,oneSide=0;
    for(x.rnd.seed=1;x.rnd.seed<=4096;++x.rnd.seed) {
      auto ph=x.draft(m);int pos=0,neg=0;
      changes+=ph.rows[0].timing!=0 || ph.rows[0].volume!=100 || ph.rows[0].dynamics.micros!=0;
      for(int i=2;i<16;i+=4) {
        auto& row=ph.rows[i];
        double t=StepEditor::offset(row,x.p.tickRate)/1000.,v=int(row.volume)-50;
        t2+=t*t;v2+=v*v;edge+=std::abs(t)>4.5;zero+=t==0;++count;
        neg+=t<0;pos+=t>0;
        if (m==Uniform || m==Centered) {assert(std::abs(t)<=6);assert(std::abs(v)<=4);}
      }
      oneSide+=pos==4 || neg==4;
    }
    printf("Model %d: timing RMS %.3f ms, level RMS %.3f, above 4.5 ms %d/%d, on grid %d, four same side %d/4096, 01 changed %d/4096.\n",
        int(m),std::sqrt(t2/count),std::sqrt(v2/count),edge,count,zero,oneSide,changes);
  }
}

// Measure attack times and actual peaks on both passes of each loop.
static void player() {
  int trials=0,maxFrames=0;
  double maxGainError=0;
  for(int bpm:{80,120,160}) for(int hz:{44100,48000})
    for(auto g:{PatternGroove::Straight,PatternGroove::Swing8,PatternGroove::Swing16,PatternGroove::Late,PatternGroove::Early})
      for(bool soft:{false,true}) {
        std::vector<int> reference;
        for(int block:{117,256}) {
          Rig x(bpm,hz);x.pattern(16,g);
          x.original=x.draft(Centered,100,soft);
          auto test=x.original;
          x.start();
          auto a=x.render(3*x.bar,block);
          assert(a.on.size()==48);
          if(block==117)reference=a.on;
          else assert(a.on==reference);
          for(int i=0;i<16;++i) {
            auto& row=test.rows[i];
            int sw=swingTicks(row.swing,i,6);
            int expected=int(std::lround(x.bar*(1+i/16.+sw/96.)+hz*row.dynamics.micros/1e6));
            maxFrames=std::max(maxFrames,std::abs(a.on[i+16]-expected));
            assert(std::abs(a.on[i+32]-a.on[i+16]-x.bar)<=2);
            const double error=std::abs(a.peaks[i+16]/a.peaks[16]-row.volume/100.);
            maxGainError=std::max(maxGainError,error);
          }
          ++trials;
        }
      }
  printf("Native audio: %d renders, 16 steps x 3 bars, max onset error %d frames, max peak ratio error %.5f.\n",
      trials,maxFrames,maxGainError);
  assert(maxFrames<=4 && maxGainError<.012);
}

static void live() {
  Rig x;x.start();x.render(x.bar,117);
  auto hear=[&](const Phrase& ph) {
    assert(chipnomadQueueRhythmPreview(x.chip.get(),0,ph,x.p.grooveSettings));
    x.render(x.bar,117);return x.render(x.bar,117);
  };
  auto dry=hear(x.draft(Dry));
  const auto changed=x.draft(Centered);
  auto wet=hear(changed);
  assert(dry.on.size()==8 && wet.on.size()==8 && dry.on!=wet.on && dry.peaks!=wet.peaks);
  assert(hear(x.original).on.size()==1);
  assert(hear(changed).on==wet.on);
  x.original=changed;
  assert(chipnomadQueueProjectRefresh(x.chip.get()));
  x.render(x.bar,117);
  assert(x.render(x.bar,117).on==wet.on);
  puts("Live queue: draft, original, return and project refresh match on complete bars.");
}

// Diagnostic for one bar and its known successor. No project edits or repairs.
static double gapUs(const Rig& x,const Phrase& ph) {
  const auto& g=x.plan.groove;
  int first=-1,last=-1;
  double gap=1.e12;
  auto at=[&](int i) {
    return i*double(g.stepUs)+g.offset(ph.rows[i%16],i%16,g.clockSwing);
  };
  for(int i=0;i<16;++i) if(ph.rows[i].note<x.p.pitchTable.length) {
    if(last>=0) gap=std::min(gap,at(i)-at(last));
    else first=i;
    last=i;
  }
  assert(first>=0);
  if (!x.plan.wrapTails) {
    if (g.nextStep<0) return gap;
    return std::min(gap,(16+g.nextStep)*double(g.stepUs)+g.nextUs-at(last));
  }
  return std::min(gap,at(16+first)-at(last));
}
static void guards() {
  Rig x;
  x.pattern(16,PatternGroove::Straight,0x7fff);
  x.plan.toggleRest(6);
  auto a=x.draft(Centered,100,false);
  auto initial=x.original;
  assert(evolveFill::blank(a.rows[6]) && evolveFill::blank(a.rows[15]));
  x.plan.toggleRest(6);
  auto b=x.draft(Centered,100,false);
  for(int i=0;i<16;i++) if(i!=6) assert(!memcmp(&a.rows[i],&b.rows[i],sizeof(PhraseRow)));
  auto dry=x.draft(Dry);
  auto zero=x.draft(Centered,0,false);
  assert(!memcmp(dry.rows,zero.rows,sizeof(dry.rows)));
  x.rnd.seed++;
  auto shuffled=x.draft(Centered,100,false);
  assert(memcmp(shuffled.rows,b.rows,sizeof(b.rows)));
  x.rnd.seed--;
  auto again=x.draft(Centered,100,false);
  assert(!memcmp(b.rows,again.rows,sizeof(b.rows)));
  assert(!memcmp(initial.rows,x.original.rows,sizeof(initial.rows)));
  assert(!memcmp(&initial.rows[0],&a.rows[0],sizeof(PhraseRow)));
  x.plan.accent.mode=Accent::Flat;
  auto copy=dry;
  assert(!vary(copy,x.plan,x.rnd,50,true,true));
  assert(!memcmp(copy.rows,dry.rows,sizeof(copy.rows)));
  x.p.grooves[0].speed[0]=5;x.pattern();
  assert(!vary(copy,x.plan,x.rnd,50,false,true));
  x.p.grooves[0].speed[0]=6;
  x.p.chains[0].rows[1].phrase=2;
  phraseClear(&x.p.phrases[2]);
  auto& next=x.p.phrases[2].rows[0];writeNote(next,48,0);next.volume=EMPTY_VALUE_16;
  x.pattern();assert(x.plan.levels().kept==0x4000);
  assert(!x.plan.softHits().has(14));
  x.plan.accent.mode=Accent::Flat;
  assert(x.plan.levels().kept==0 && keepLevel(x.plan)==StepMask(0x4000));
  int leaks=0;
  for(x.rnd.seed=1;x.rnd.seed<=256;++x.rnd.seed) {
    auto out=x.draft(Centered,100,false);assert(out.rows[14].volume==100);
    next.volume=88;x.pattern();x.plan.accent.mode=Accent::Flat;
    leaks+=x.draft(Centered,100,false).rows[14].volume!=100;
    next.volume=EMPTY_VALUE_16;x.pattern();x.plan.accent.mode=Accent::Flat;
  }
  printf("Flat before inherited volume: without guard %d/256 last levels would change, with guard 0/256.\n",leaks);
  next.volume=100;
  for(int level=1;level<=127;++level) {
    x.original.rows[0].volume=level;x.pattern();
    for(int pct=0;pct<=100;++pct) {
      x.plan.accent.amount=pct;
      x.rnd.seed=1+level*101+pct;
      auto out=x.draft(Centered,100,false);
      auto low=x.plan.softHits();
      int highestSoft=0,lowestStrong=128;
      for(int i=2;i<16;i+=2) {
        auto v=int(out.rows[i].volume);
        assert(v>=1 && v<=127);
        if(low.has(i))highestSoft=std::max(highestSoft,v);
        else lowestStrong=std::min(lowestStrong,v);
      }
      assert(highestSoft<lowestStrong);
    }
  }
  puts("127 source levels x 101 accent amounts: no zeros, overflow or accent inversions. X, scope, seed, 0%, absent contrast and clock OK.");
  Rig collision;
  auto& first=collision.original.rows[0];
  first.dynamics.micros=-182000;first.dynamics.wideTiming=1;
  collision.pattern(16);
  assert(gapUs(collision,collision.draft(Dry))==5500);
  int crossed=0;
  for(collision.rnd.seed=1;collision.rnd.seed<=256;++collision.rnd.seed)
    crossed+=gapUs(collision,collision.draft(Centered,100))<=0;
  assert(crossed);
  // Same narrow gap when a DIFFERENT phrase follows, with its own offset.
  Rig boundary;
  boundary.p.chains[0].rows[1].phrase=1;
  auto& nextBar=boundary.p.phrases[1];phraseClear(&nextBar);
  nextBar.rows[0]=first;
  boundary.pattern(16);boundary.plan.wrapTails=false;
  boundary.plan.groove.successor(boundary.p,nextBar,0);
  assert(gapUs(boundary,boundary.draft(Dry))==5500);
  int blocked=0;
  for(boundary.rnd.seed=1;boundary.rnd.seed<=256;++boundary.rnd.seed)
    blocked+=gapUs(boundary,boundary.draft(Centered,100))<=0;
  assert(blocked==crossed);
  printf("Next Chain phrase: %d/256 nonpositive gaps, same as loop.\n",blocked);
  printf("Deliberately narrow seam 5.5 ms: %d/256 candidates cross before safety check.\n",crossed);
}
static void firstHit() {
  Rig x;phraseClear(&x.original);x.pattern();
  Phrase take;
  for (x.rnd.seed=1;x.rnd.seed<256;++x.rnd.seed) {
    take=x.draft(Centered,100,false);
    if(take.rows[0].dynamics.micros < -5000) break;
  }
  assert(x.rnd.seed<256);
  const int us=take.rows[0].dynamics.micros;
  x.original=take;x.start();
  auto a=x.render(2*x.bar+x.bar/16,117);
  assert(a.on.size()==17 && a.on.front()<5);
  for(int n:{1,2}) assert(std::abs(a.on[8*n]-n*x.bar-us*x.hz/1.e6)<=4);
  printf("Empty bar, step 01 at %+d us: first %+.2f ms, repeat %+.2f ms.\n",
         us,a.on[0]/48.,(a.on[8]-x.bar)/48.);
}
static void persist() {
  Rig x;
  auto& a=x.p.instruments[0].chip.sample;
  a.slice=sampleEncodeSlice(sliceModeEqual,128);
  assert(writeChop(x.original.rows[0],127,0,x.p.pitchTable.length));
  x.original.rows[0].volume=100;
  x.pattern(8,PatternGroove::Swing8);
  x.original=x.draft(Centered);
  const char* file="human50.cct";
  assert(projectSave(&x.p,file)==0);
  Rig y;assert(projectLoad(&y.p,file)==0);std::remove(file);
  const auto& row=y.original.rows[2];
  assert(row.fx[0].command==fxSLI && row.fx[0].value==128);
  assert(row.volume==48 && row.swing==159);
  assert(row.dynamics.micros==-1062 && row.dynamics.wideTiming);
  puts("CCT roundtrip: SLI 128 metadata, level 48, swing 159 and -1062 us.");
}
static void scope() {
  for(int scenario:{0,1,2}) {
    Rig x;
    if (!scenario) {phraseClear(&x.original);x.pattern();}
    if (scenario==2) x.plan.toggleRest(6);
    auto& p=x.plan;
    int total=0,all=0,beat=0,any=0;
    for(int f=p.Offbeat;f<=p.Euclidean;++f) for(int grid:{4,8,16}) {
      if(f!=p.Euclidean && grid!=16) continue;
      for (int k=1;k<=(f==p.Euclidean ? grid:1);++k) for (int shift=-8;shift<8;++shift) {
        p.style=f;p.grid=grid;p.hits=k;p.shift=shift;p.rebuild();
        ++total;if(!p.added())continue;
        ++all;
        p.accent.mode=Accent::Beat;beat+=bool(p.softHits());
        for(int mode=Accent::Beat;mode<Accent::Count;++mode) {
          p.accent.mode=Accent::Mode(mode);
          if(p.softHits()){++any;break;}
        }
      }
    }
    printf("Scope %d: %d settings, %d additions possible, %d Beat soft, %d soft with at least one tested Accent.\n",
           scenario,total,all,beat,any);
  }
}

int main() {
  setbuf(stdout,nullptr);
  compare();guards();scope();firstHit();persist();player();live();
}
