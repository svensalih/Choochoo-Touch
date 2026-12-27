#include "chipnomad_lib.h"
#include "model.h"
#include "project_utils.h"
#include <cstdio>
#include <memory>
#include <string>
#ifdef NDEBUG
#error Enable assertions for this study
#endif

namespace {
using namespace study36;
using Engine=std::unique_ptr<ChipNomadState,decltype(&chipnomadDestroy)>;
constexpr int gaps[]={2,6,10,14};
void reset(Project& p) {
  auto& ph=p.phrases[0];
  phraseClear(&ph);ph.length=16;
  auto& e=ph.evolve;
  e.seed=2;e.activity=50;e.duration=2;
  e.fill={StepMask(65535),4,0,25,25,0,1,2,50};
  for (int i=0;i<16;i+=4) {
    auto& r=ph.rows[i]; r.instrument=0;r.note=48;r.volume=100;
    e.select(i,true);
  }
  p.grooveSettings.pitchKey={9,EvolveKey::Minor,0};
  auto& a=p.instruments[0].chip.sample;
  a.slice=0;a.rootMidi=45;a.fineTune=0;a.pitch=0;
}
Engine fresh() {
  Engine s(chipnomadCreate(),chipnomadDestroy);
  auto& p=s->project;
  projectInitTouchSong(&p);p.tickRate=32;
  for (auto& row:p.song) for (auto& cell:row) cell=EMPTY_VALUE_16;
  chainClear(&p.chains[0]);p.chains[0].rows[0].phrase=0;
  p.song[0][0]=0;p.trackVolume[0]=100;
  auto& inst=p.instruments[0];
  getInstrumentFunctions(InstrumentType::Sample).init(&inst);
  inst.volume=160;inst.transposeEnabled=1;
  auto& a=inst.chip.sample;
  a.channels=1;a.sampleRate=8000;a.frameCount=8192;
  a.attack=a.decay=a.release=0;a.sustain=255;
  a.data=static_cast<int16_t*>(malloc(a.frameCount*sizeof(int16_t)));
  assert(a.data);
  // Artificial ramp for comparing sampler read speeds. No audio files.
  for (unsigned j=0;j<a.frameCount;j++) a.data[j]=int16_t(20*(j%257));
  reset(p);
  return s;
}

void matrix(Project& p) {
  auto& ph=p.phrases[0];
  auto& a=p.instruments[0].chip.sample;
  unsigned trials=0,none=0,n=0,naive=0,compared=0,active=0;
  unsigned long long nearSum=0,wideSum=0;
  for(int root=0;root<12;root++) for(int shape=1;shape<=7;shape++)
  for(int midi:{36,45,62,70}) for(int shift:{-5,0,3})
  for(int fine:{-31,0,23}) for(int width:{2,5,7,12}) for(int q:{0,1}) {
    auto& key=p.grooveSettings.pitchKey;
    key={uint8_t(root),uint8_t(shape),uint16_t(shape==7 ? 129:0)};
    a.rootMidi=midi;a.fineTune=fine;
    Context ctx{shift,5,uint16_t(q ? scalePresetMask(scaleMinorPentatonic):0),false,false,width};
    Scale near,wide;
    near.prepare(p,0,ph.evolve,ctx);
    ctx.wide=true;wide.prepare(p,0,ph.evolve,ctx);
    // Check both app plans against the independently prepared study
    // including the rise, first two changes, wrap and return.
    for (bool far:{false,true}) {
      auto draft=ph.evolve;
      draft.fill.scaleRange=uint8_t(width);
      draft.fill.scaleWide=far;
      evolveFill::Plan plan;
      plan.prepareFor(p,ph,draft);
      evolveFill::ScalePlan app;
      app.build(p,0,draft,plan,{shift,ctx.quantRoot,ctx.quantMask},key);
      const auto& model=far ? wide:near;
      assert(model.repeat.count==app.count);
      for (int j:gaps) {
        const auto& slot=app.slots[j];
        assert(slot.count==model.options[j].n);
        for (int i=0;i<slot.count;i++) assert(slot.cents[i]==model.options[j].offsets[i]);
        for(unsigned time:{0u,96u,384u,576u,768u,1344u,2688u}) {
          PhraseRow a{},b{};
          const bool valid=app.resolve(ph,draft,plan,j,time,a);
          assert(valid==model.resolve(ph,draft,j,time,b));
          assert(!valid || (a.dynamics.pitchCents==b.dynamics.pitchCents &&
                  a.note==b.note && a.volume==b.volume && a.instrument==b.instrument));
        }
      }
    }
    ++trials;
    int tracker=q ? scaleQuantizeNote(48+shift,5,ctx.quantMask,p.pitchTable.length):48+shift;
    int base=(midi+tracker-48)*100+fine;
    // Independent enumeration of in-key destinations within the limit.
    int best=9999,worst=0;
    for (int note=0;note<128;note++) {
      int diff=std::abs(note*100-base);
      if (diff<50 || diff>100*width || !(key.degrees()&(1<<((note+12-root)%12)))) continue;
      best=std::min(best,diff);worst=std::max(worst,diff);
    }
    assert((worst!=0)==(near.repeat.count>0));
    if (!worst) {++none;continue;}
    ++active;
    for (int j:gaps) {
      auto& c=near.options[j];auto& w=wide.options[j];
      assert(c.n && c.n==w.n);
      nearSum+=std::abs(c.offsets[0]);wideSum+=std::abs(w.offsets[0]);
      assert(std::abs(c.offsets[0])<=std::abs(w.offsets[0]));
      for (auto* set:{&c,&w}) for (unsigned i=0;i<set->n;i++) {
        int cents=set->offsets[i],result=base+cents;
        assert(std::abs(cents)>=best && std::abs(cents)<=worst && result%100==0);
        assert(key.degrees()&(1<<((result/100+12-root)%12)));
        for(unsigned k=0;k<i;k++) assert(cents!=set->offsets[k]);
        ++n;
      }
    }
    // A plausible but incorrect shortcut, choose the next allowed tracker
    // cell directly. Compare pitch classes for the unquantized +0 cent cases.
    if (!fine && !q) {
      ++compared;int next=49;
      while (!(key.degrees()&(1<<((next-root)%12)))) ++next;
      naive+=!(key.degrees()&(1<<((midi+next-48+shift-root)%12)));
    }
  }
  printf("Grid %u contexts | %u active | %u without a new note | %u valid offsets\n",trials,active,none,n);
  printf("First choice, mean absolute cents | Near %.2f | Wide %.2f\n",double(nearSum)/(4*active),double(wideSum)/(4*active));
  printf("Naive next grid cell out of key %u/%u (active, unquantized, no fine tuning)\n",naive,compared);
  reset(p);
}

void guards(Project& p) {
  auto& ph=p.phrases[0];auto& e=ph.evolve;
  auto& a=p.instruments[0].chip.sample;
  Scale s;Context c;
  auto prepare=[&]{s.prepare(p,0,e,c);return s.repeat.count;};
  assert(prepare()==12 && e.key(p.grooveSettings.pitchKey).scale==EvolveKey::Free);
  auto first=s.options[2].offsets[0];
  p.grooveSettings.pitchKey={};assert(!prepare());
  e.ownKey=1;e.pitchKey={9,EvolveKey::Custom,1};assert(!prepare());
  e.pitchKey={9,EvolveKey::Minor,0};assert(prepare()==12 && first==s.options[2].offsets[0]);
  e.pitchKey.mask=4096;assert(!prepare());e.pitchKey.mask=0;
  a.rootMidi=0;assert(!prepare());c.relative=true;assert(prepare()==12);
  for(int slices:{4,8,16,32,64,128}) {
    a.rootMidi=45;a.slice=sampleEncodeSlice(sliceModeEqual,slices);
    ph.rows[0].note=0;ph.rows[0].fx[1]={fxSLI,uint8_t(slices)};
    c.relative=false;assert(!prepare());
    c.relative=true;assert(prepare()==12);
    PhraseRow out{};
    for(int k=4;k<=64;k++) {
      assert(s.resolve(ph,e,2,k*96,out));
      assert(out.note==0 && out.fx[1].command==fxSLI && out.fx[1].value==slices);
      assert(out.dynamics.pitchCents);
    }
  }
  reset(p);c={};
  e.fill.ghost=1;
  for (int k=0;k<8;k++) {
    e.fill.mutation=1+k%4;e.fill.every=1<<(k%4);
    for(int r:{0,25,50,75,100}) {
      e.fill.returnPercent=r;
      assert(prepare()==12 && s.clock.eligible==4);
      for (int t=1;t<=72;t++) {
        unsigned tick=384+t*96*e.fill.every;
        int changes=0;
        for (int j:gaps) {
          PhraseRow orig{},now{},copy{};
          assert(s.resolve(ph,e,j,tick-1,orig));
          assert(s.resolve(ph,e,j,tick,now));
          changes+=orig.dynamics.pitchCents!=now.dynamics.pitchCents;
          auto held=e;held.frozen=1;held.frozenTick=tick;
          assert(s.resolve(ph,held,j,tick+12345,copy));
          assert(now.dynamics.pitchCents==copy.dynamics.pitchCents);
          assert(now.volume==25 && now.hasTrim() && now.dynamics.input==100);
          assert(evolveFill::blank(ph.rows[j]));
        }
        assert(changes==e.fill.mutation);
      }
    }
    e.recovery=3;
    assert(s.repeat.active(e,384)==4 && !s.repeat.active(e,768));e.recovery=0;
  }
  e.bypass=1;PhraseRow dst{};assert(!s.resolve(ph,e,2,400,dst));e.bypass=0;
  ph.cycle=8;assert(prepare()==6);
  e.fill.range^=StepMask::single(1);
  assert(prepare()==3 && !s.repeat.from[2]);
  ph.rows[6].timing=1;assert(prepare()==1 && !s.repeat.from[7]);
  ph.rows[4].volume=EMPTY_VALUE_16;assert(!prepare());
  reset(p);ph.length=128;e.fill.range.bits[1]=~uint64_t(0);
  ph.rows[126]=ph.rows[0];e.fill.extra=4;prepare();
  assert(s.repeat.from[127]==127);
  reset(p);ph.rows[0].instrument=EMPTY_VALUE_8;assert(prepare()==9);
  ph.rows[4].fx[0]={fxSPT,2};assert(prepare()==6);
  ph.rows[8].note=0;c.transpose=-5;assert(prepare()==3);
  reset(p);
  printf("Guards OK | independent key, Free, Custom, unknown root, SLI 4..128, 128 steps, Cycle, selection, partial row, FX, bypass, Ghost 25%%, Recovery, frozen time, Mutation\n");
}

void example(Project& p,bool catalog) {
  auto& ph=p.phrases[0];auto& e=ph.evolve;
  for (int shape:{2,3,4,5,6}) for (bool wide:{false,true})
  for (int range:{2,5,7,12}) for(int rotation=0;rotation<12;rotation++) {
    p.grooveSettings.pitchKey={uint8_t((9+rotation)%12),uint8_t(shape),0};
    Scale s;s.prepare(p,0,e,{0,0,0,false,wide,range});
    for(int bar=5;bar<=29;bar+=2) {
      if (!catalog && (rotation || range!=5 || shape!=3 || bar>13)) continue;
      if(catalog) printf("%d %d %d %d %d",shape,int(wide),range,rotation,bar);
      else printf("%-4s bar %2d, cents 03/07/11/15",wide?"Wide":"Near",bar);
      for (int j:gaps) {
        PhraseRow out{};
        bool ok=s.resolve(ph,e,j,(bar-1)*96,out);
        printf(" %d",ok?out.dynamics.pitchCents:0);
      }
      puts("");
    }
  }
  reset(p);
}

std::vector<float> audio(int block,bool chop,bool base) {
  auto s=fresh();auto& p=s->project;auto& ph=p.phrases[0];
  auto& a=p.instruments[0].chip.sample;
  if (chop) {
    a.slice=sampleEncodeSlice(sliceModeEqual,128);
    ph.rows[0].note=0;ph.rows[0].fx[1]={fxSLI,128};
    std::fill_n(a.data,127*64,0);
    for (int j=0;j<64;j++) a.data[127*64+j]=int16_t(200*j);
  }
  Scale plan;Context ctx;ctx.relative=chop;
  plan.prepare(p,0,ph.evolve,ctx);
  PhraseRow out{};
  assert(plan.resolve(ph,ph.evolve,2,384,out));
  assert(out.dynamics.pitchCents==200);
  if (base) out.dynamics.pitchCents=0;
  // Print a single decision and render it through unchanged Preview 35.
  phraseClear(&ph);ph.rows[0]=out;
  chipnomadInitChips(s.get(),8000,nullptr);
  assert(chipnomadQueuePlaybackStartSong(s.get(),0,0,1));
  std::vector<float> samples(2*1024);
  for(int i=0;i<1024;i+=block) {
    int frames=std::min(block,1024-i);
    assert(chipnomadRender(s.get(),samples.data()+2*i,frames)==frames);
  }
  return samples;
}
void checkAudio() {
  for(bool chop:{false,true}) {
    auto pcm=audio(117,chop,false),plain=audio(117,chop,true);
    assert(pcm==audio(512,chop,false));
    assert(*std::max_element(pcm.begin(),pcm.end())>.00001f);
    assert(plain!=pcm);
    printf("Printed row, %s | +200 cents differs from 0, identical blocks 117/512\n",chop?"chop 128":"one-shot");
  }
}
}
int main(int argc,char** argv) {
  auto s=fresh();auto& p=s->project;
  if (argc>1 && std::string(argv[1])=="--catalog") {example(p,true);return 0;}
  guards(p);example(p,false);matrix(p);checkAudio();
}
