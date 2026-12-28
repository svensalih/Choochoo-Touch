// Preview 48 study only. All data is temporary. Run in an empty scratch directory.
// Short impulse buffers measure the rendered onset, not just row metadata.
#include "chipnomad_lib.h"
#include "project_utils.h"
#include "touch_batch.h"
#include "touch_step_editor.h"
#include <cassert>
#include <cstdio>
#include <memory>
#include <set>
#include <vector>

using Plan=touch::RhythmSuggestions;
using Accent=touch::PatternAccent;
enum Motion { Straight, Swing8, Swing16, Late, Early, Human, Follow, Modes };
constexpr const char* names[]={"Straight","Swing8","Swing16","Late","Early","Human","Follow"};
// A one-bar 1:1 reference with written fine offsets on four quarter notes.
constexpr int referenceMs[4]={0,16,-12,8};
int signedRound(double v) { return int(std::lround(v)); }
int swingValue(int mode,int amount) {
  return (mode==Swing8 ? 100:0) + 50 + signedRound(17.*amount/100.);
}
int shiftUs(int mode,int i,int amount,int seed,int refUs) {
  if (mode==Late) return 200*amount;
  if (mode==Early) return -200*amount;
  if (mode==Human) {
    // One deterministic draw per source row. X and selection do not re-seed.
    const auto hash=Accent::next(0x9e3779b9u*unsigned(seed+1)+0x85ebca6bu*unsigned(i+1));
    return signedRound((int(hash%2001)-1000)*.12*amount);
  }
  if (mode==Follow) return signedRound(refUs*amount/100.);
  return 0;
}
static void fine(PhraseRow& row,int us) {
  row.dynamics.micros=us;
  row.dynamics.wideTiming=us!=0;
}
// Restricted test model. Follow is a static copy from a known aligned bar.
// For Swing only, decline to layer a second ratio on existing Swing.
static void timing(Project& p,Phrase& ph,const Plan& plan,int mode,int amount,
                   bool softOnly=false,int seed=48,const Phrase* ref=nullptr) {
  if (!amount || mode==Straight) return;
  const bool swing=mode==Swing8 || mode==Swing16;
  const int inherited=p.grooveSettings.track[0] ? p.grooveSettings.track[0]:p.grooveSettings.global;
  if (swing && inherited%100>50) return;
  if (!swing && !touch::StepEditor::fineClock(p,nullptr)) return;
  const auto mask=softOnly ? plan.levels().soft:plan.added().bits[0];
  for (int i=0;i<16;++i) if (mask&(1u<<i)) {
    auto& r=ph.rows[i];
    if (swing) {
      const auto sw=swingValue(mode,amount);
      if (swingTicks(sw,i,6)) r.swing=sw;
      continue;
    }
    if (!evolveVelocityEligible(p,r)) continue;
    int refUs=0;
    if (mode==Follow) {
      if (!ref || ref->steps()!=16 || ref->cycle || inherited%100>50 ||
          (p.grooveSettings.track[1] ? p.grooveSettings.track[1]:p.grooveSettings.global)%100>50) continue;
      const auto& src=ref->rows[i];
      if (!evolveVelocityEligible(p,src) || src.swing || ref->evolve.enabled()) continue;
      refUs=touch::StepEditor::offset(src,p.tickRate);
      if (std::abs(refUs)>20000) continue;
    }
    fine(r,shiftUs(mode,i,amount,seed,refUs));
  }
}
struct Rig {
  std::unique_ptr<ChipNomadState,decltype(&chipnomadDestroy)> chip{chipnomadCreate(),chipnomadDestroy};
  Project& p=chip->project;
  Phrase& ph=p.phrases[0];
  Plan plan{};
  int bpm,hz,bar;
  Rig(int speed=80,int rate=8000):bpm(speed),hz(rate),bar(240*hz/bpm) {
    projectInitTouchSong(&p);
    p.tickRate=.4f*bpm;
    for (auto& row:p.song) for (auto& id:row) id=EMPTY_VALUE_16;
    p.song[0][0]=0;chainClear(&p.chains[0]);p.chains[0].rows[0].phrase=0;
    phraseClear(&ph);phraseClear(&p.phrases[1]);p.trackVolume[0]=100;
    auto& inst=p.instruments[0];
    getInstrumentFunctions(InstrumentType::Sample).init(&inst);inst.volume=160;
    auto& a=inst.chip.sample;
    a.channels=1;a.sampleRate=hz;a.frameCount=32;
    a.attack=a.decay=a.release=0;a.sustain=255;
    a.data=static_cast<int16_t*>(malloc(a.frameCount*sizeof(int16_t)));
    assert(a.data);std::fill_n(a.data,a.frameCount,4096);
    for (int i=0;i<4;i++) {
      auto& row=p.phrases[1].rows[i*4];
      touch::writeNote(row,48,0);fine(row,referenceMs[i]*1000);
    }
  }
  void pattern(int hits=8,int shift=0,int mask=0xffff) {
    plan.begin(p,ph,mask,0,0,true);plan.style=plan.Euclidean;plan.hits=hits;plan.shift=shift;
    plan.accent.scan(p,0,0,0,0);plan.accent.mode=Accent::Beat;plan.rebuild();
  }
  Phrase draft(int mode,int amount,bool soft=false,int seed=48) {
    auto x=ph;assert(plan.apply(x.rows,16));
    timing(p,x,plan,mode,amount,soft,seed,&p.phrases[1]);
    // Cross-check the shipped subset against the independent study model.
    // Use the editor's draft for the actual onset and persistence tests.
    if (mode==Straight || mode==Late || mode==Early || mode==Swing8 || mode==Swing16) {
      auto edit=plan;
      auto& g=edit.groove;
      g.scan(p,ph,0);
      g.status=edit.clockStatus(p,nullptr);
      g.mode=mode==Late ? g.Late:mode==Early ? g.Early:
          mode==Swing8 ? g.Swing8:mode==Swing16 ? g.Swing16:g.Straight;
      g.control()=amount;g.softOnly=soft;
      edit.checkTails();
      auto actual=ph;
      assert(edit.apply(actual.rows,16,true));
      for (int i=0;i<16;++i) {
        const auto& a=actual.rows[i];const auto& b=x.rows[i];
        assert(a.volume==b.volume && a.timing==b.timing && a.swing==b.swing);
        assert(a.dynamics.micros==b.dynamics.micros && a.dynamics.wideTiming==b.dynamics.wideTiming);
      }
      return actual;
    }
    return x;
  }
  void start() {
    chipnomadInitChips(chip.get(),hz,nullptr);
    assert(chipnomadQueuePlaybackStartSong(chip.get(),0,0,1));
  }
  std::vector<int> onsets(int frames,int block) {
    std::vector<int> hits;
    float audio[1024];
    for (int at=0;at<frames;at+=block) {
      int n=std::min(block,frames-at);
      assert(chipnomadRender(chip.get(),audio,n)==n);
      for (int i=0;i<n;++i) if (audio[2*i]>.00125f && (hits.empty() || at+i-hits.back()>hz/80))
        hits.push_back(at+i);
    }
    return hits;
  }
};
static std::vector<int> run(int mode,int amount,int bpm,int hz,int block,bool soft=false,int swing=0) {
  Rig x(bpm,hz);x.p.grooveSettings.global=swing;
  x.pattern();x.ph=x.draft(mode,amount,soft);x.start();
  return x.onsets(x.bar*2+x.bar/16,block);
}
static void matrix() {
  int trials=0,maxError=0;
  for (int bpm:{80,120,160}) for (int hz:{44100,48000}) for (int mode=0;mode<Modes;++mode) {
    const auto a=run(mode,50,bpm,hz,117);
    const auto b=run(mode,50,bpm,hz,256);
    assert(a==b);
    const int bar=240*hz/bpm;
    if (a.size()!=17) {for(int at:a) printf("%d ",at);printf("Unexpected %s %d/%d: %zu attacks\n",names[mode],bpm,hz,a.size());std::abort();}
    if (bpm==80 && hz==48000) printf("%-9s 2nd pass ms:",names[mode]);
    for (int i=0;i<8;i++) {
      const int j=i*2;
      const int sw=mode==Swing8 || mode==Swing16 ? swingTicks(swingValue(mode,50),j,6):0;
      const int us=shiftUs(mode,j,50,48,j%4 ? 0:referenceMs[j/4]*1000);
      const double when=bar*(1.+j/16.+sw/96.)+hz*us/1e6;
      maxError=std::max(maxError,std::abs(a[8+i]-signedRound(when)));
      if (bpm==80 && hz==48000) printf(" %+.2f",(a[8+i]-(bar+bar*j/16))*1000./hz);
    }
    if (bpm==80 && hz==48000) printf("\n");
    ++trials;
  }
  assert(maxError<=4);
  printf("%d renders x 2 block sizes. Maximum frame error, second bar: %d\n",trials,maxError);
}
static void interactions() {
  const auto base=run(Straight,0,80,48000,117);
  const auto late=run(Late,50,80,48000,117,true);
  const auto early=run(Early,50,80,48000,117);
  assert(base.size()==late.size() && base.size()==early.size());
  printf("Beat + Late, soft only, vs. Beat ms:");
  for(int j=0;j<8;++j) {
    const auto d=late[j+8]-base[j+8];
    assert(std::abs(d-(j%2 ? 480:0))<=3);
    printf(" %+.2f",d/48.);
  }
  printf("\nEarly step 01 vs grid (ms): start %+.2f, repeat %+.2f\n",early[0]/48.,(early[8]-144000)/48.);
  assert(early[0]<5 && std::abs(early[8]-143520)<=3);
  const auto inherited=run(Straight,0,80,48000,117,false,158);
  assert(inherited==run(Swing8,50,80,48000,117,false,158));
  auto behind=run(Late,50,80,48000,117,false,158);
  Rig r(80,48000);r.p.grooveSettings.global=158;r.pattern();r.ph=r.draft(Straight,0);
  r.ph.rows[2].timing=2;r.start();const auto twice=r.onsets(2*r.bar,117);
  assert(twice.size()==16 && behind.size()==17);
  printf("Step 03, 80 BPM vs Straight: inherited 158 %+.2f ms, copied ticks %+.2f ms, Late %+.2f ms\n",
         (inherited[9]-base[9])/48.,(twice[9]-base[9])/48.,(behind[9]-base[9])/48.);
  for (int mode:{Swing8,Swing16}) {
    std::set<int> values;
    for (int v=0;v<=100;++v) values.insert(swingTicks(swingValue(mode,v),mode==Swing8?2:1,6));
    printf("Swing 1/%d across 101 amounts, ticks:",mode==Swing8?8:16);
    for(int n:values) printf(" %d",n);
    puts("");
  }
}
// Are native ticks and fixed microseconds distinct once the user edits BPM?
static void tempoAndGaps() {
  for (int mode:{Swing8,Late}) {
    Rig r(160,48000);
    r.p.tickRate=32; // design at 80, change to 160 before audition
    r.pattern();
    r.ph=r.draft(mode,50);
    r.p.tickRate=64;
    r.start();
    const auto hit=r.onsets(2*r.bar,117);
    assert(hit.size()==16);
    const int delay=hit[9]-(r.bar+r.bar/8);
    assert(std::abs(delay-(mode==Swing8 ? 1500:480))<=3);
    printf("%s designed at 80, played at 160 BPM: step 03 vs grid %+.2f ms\n",names[mode],delay/48.);
  }
  // Estimate the risk using a real 350 ms window, then measure the gaps
  // with the short impulses. The risk is not a measurement of audible decay.
  Rig r(80,48000);
  auto& sample=r.p.instruments[0].chip.sample;
  const auto original=sample.frameCount;
  auto* impulse=sample.data;
  std::vector<int16_t> window(16800);
  sample.frameCount=window.size();
  sample.data=window.data();
  r.pattern();
  const auto nominal=r.plan.sounds[0].tail*187.5;
  assert(std::abs(nominal-350)<.01 && !r.plan.tailRisk);
  sample.frameCount=original;sample.data=impulse;
  const auto sw=run(Swing8,50,80,48000,117);
  const int inner=sw[10]-sw[9],wrap=sw[16]-sw[15];
  assert(std::abs(inner-15000)<=3 && inner==wrap);
  printf("350 ms nominal: straight risk 0, swung gaps 03-05 %.2f ms, 15-01 %.2f ms\n",inner/48.,wrap/48.);
}
static void live() {
  Rig r;r.pattern();r.start();r.onsets(r.bar,117);
  auto hear=[&](const Phrase& ph) {
    assert(chipnomadQueueRhythmPreview(r.chip.get(),0,ph,r.p.grooveSettings));
    r.onsets(r.bar,117); // compare complete passes after the transition
    return r.onsets(r.bar,117);
  };
  auto dry=hear(r.draft(Straight,0));
  auto preview=r.draft(Late,50,true);
  auto played=hear(preview);
  assert(played.size()==8 && played!=dry);
  assert(hear(r.ph).empty());
  assert(hear(preview)==played);
  r.ph=preview;
  assert(chipnomadQueueProjectRefresh(r.chip.get()));
  r.onsets(r.bar,117);assert(r.onsets(r.bar,117)==played);
  touch::StepEditor edit;edit.begin(r.p,0,0,0,StepMask::single(2),0,false);
  assert(edit.fine && edit.value(edit.Timing,r.p.tickRate)==10000);
  edit.set(r.p,edit.Timing,-5000);
  assert(edit.draft.rows[2].dynamics.micros==-5000 && r.ph.rows[2].dynamics.micros==10000);
  puts("Live queue: Straight, soft Late, original, return, commit and fine step re-edit OK.");
}
static void guards() {
  Rig r;auto& p=r.p;auto& ph=r.ph;
  touch::writeNote(ph.rows[0],48,0);ph.rows[0].volume=73;fine(ph.rows[0],-4000);
  ph.rows[4].timing=-2;ph.rows[5].swing=55;ph.rows[8].fx[1]={fxDEL,4};
  ph.evolve.velocity=50;ph.evolve.select(10,true);
  r.pattern(16,0,0x7fff);r.plan.toggleRest(2);
  assert(!r.plan.added().has(0) && !r.plan.added().has(2) && !r.plan.added().has(4));
  for (int i:{5,8,10,15}) assert(!r.plan.added().has(i));
  for (int m=0;m<Modes;++m) {
    auto x=r.draft(m,100);
    auto dry=r.draft(Straight,0);
    for (int i=0;i<16;++i) {
      if (!r.plan.added().has(i)) assert(!memcmp(&x.rows[i],&ph.rows[i],sizeof(PhraseRow)));
      assert(dry.rows[i].volume==x.rows[i].volume);
    }
  }
  auto human=r.draft(Human,100);r.plan.toggleRest(6);
  auto changed=r.draft(Human,100);auto shuffled=r.draft(Human,100,false,49);
  assert(human.rows[3].dynamics.micros==changed.rows[3].dynamics.micros);
  assert(changed.rows[3].dynamics.micros!=shuffled.rows[3].dynamics.micros);
  p.grooves[0].speed[0]=5;assert(!r.draft(Early,100).rows[3].dynamics.micros);
  p.grooves[0].speed[0]=6;
  auto& sample=p.instruments[0].chip.sample;
  sample.loopMode=1;assert(!r.draft(Early,100).rows[3].dynamics.micros);sample.loopMode=0;
  auto& ref=p.phrases[1];ref.cycle=5;assert(!r.draft(Follow,100).rows[12].dynamics.micros);
  ref.cycle=0;assert(r.draft(Follow,100).rows[12].dynamics.micros==8000);
  puts("Written levels and fine timing, FX, swing, Evolve, X, selection, seed, speed, loop, reference cycle OK.");
}
static void persist() {
  Rig r;
  auto& a=r.p.instruments[0].chip.sample;
  a.slice=sampleEncodeSlice(sliceModeEqual,128);
  assert(touch::writeChop(r.ph.rows[0],127,0,r.p.pitchTable.length));
  r.pattern();
  r.ph=r.draft(Early,50);
  auto& target=r.ph.rows[2];
  assert(target.fx[0].command==fxSLI && target.fx[0].value==128 && target.volume==50);
  assert(target.dynamics.micros==-10000 && target.dynamics.wideTiming);
  const char* file="timing48.cct";
  assert(projectSave(&r.p,file)==0);
  Rig restored;assert(projectLoad(&restored.p,file)==0);std::remove(file);
  const auto& row=restored.ph.rows[2];
  assert(row.volume==50 && row.dynamics.micros==-10000 && row.dynamics.wideTiming);
  assert(row.fx[0].command==fxSLI && row.fx[0].value==128);
  puts("CCT roundtrip: SLI 128, level 50, -10000 us, wide flag OK (metadata, not slice audio).");
}
static void coverage() {
  for (int scenario:{0,1,2}) {
    Rig r;
    if (scenario) touch::writeNote(r.ph.rows[0],48,0);
    r.pattern();auto& s=r.plan;
    if (scenario==2) s.toggleRest(6);
    int total=0,any=0,eighth=0,sixteenth=0,both=0,soft=0,follow=0;
    for(int f=s.Offbeat;f<=s.Euclidean;++f) for(int g:{4,8,16}) {
      if (f!=s.Euclidean && g!=16) continue;
      for (int k=1;k<=(f==s.Euclidean?g:1);++k) for(int by=-8;by<8;++by) {
        s.style=f;s.grid=g;s.hits=k;s.shift=by;s.rebuild();
        ++total;if (!s.added()) continue;
        ++any;
        auto moved=[&](int m,bool only=false){
          const auto ph=r.draft(m,50,only);
          for(int i=0;i<16;++i) if(s.added().has(i) &&
              (ph.rows[i].dynamics.micros || swingTicks(ph.rows[i].swing,i,6))) return true;
          return false;
        };
        bool a=moved(Swing8),b=moved(Swing16);
        eighth+=a;sixteenth+=b;both+=a||b;soft+=moved(Late,true);follow+=moved(Follow);
      }
    }
    printf("Scenario %d of %d: additions %d, swing8 %d, swing16 %d, either %d, Beat soft %d, Follow %d\n",
           scenario,total,any,eighth,sixteenth,both,soft,follow);
  }
}
int main() {
  setbuf(stdout,nullptr);
  matrix();interactions();tempoAndGaps();live();guards();persist();coverage();
}
