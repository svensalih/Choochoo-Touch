// Compare Preview 47 with the independent pre-study model on private copies.
#include "touch_suggest.h"
#include "playback.h"
#include <cassert>
#include <cstdio>
#include <cstring>
#include <memory>
#include <set>
using Plan=touch::RhythmSuggestions;
using Mask=unsigned;
constexpr Mask all=65535;
enum Mode { Flat,Beat,Offbeat,Groups,Euclid,Random,Downbeat,Pickup,Alternate,Total };
const char* names[]={"Flat","Beat","Offbeat","3+3+2","Euclid","Random","Downbeat","Pickup","Alternate"};
int count(Mask m) { return __builtin_popcount(m); }
Mask bit(int i) { return 1u<<((16+i)%16); }
Mask rotate(Mask m,int by) {
  by=(by+16)%16;
  return ((m<<by)|(m>>(16-by)))&all;
}
Mask marked(Mode mode,Mask target,int shift,unsigned seed,Mask own) {
  Mask out=0;
  if (mode==Flat) return target;
  if (mode==Downbeat) return 1;
  if (mode==Beat || mode==Offbeat || mode==Groups) {
    const int id=mode==Beat?EvolveSettings::AccentBeat:mode==Offbeat?EvolveSettings::AccentOffbeat:EvolveSettings::AccentGroups;
    for (int i=0;i<16;++i) if (EvolveAccent::marked(id,i)) out|=bit(i);
    return out;
  }
  if (mode==Pickup) {
    // Loop only. Last sixteenth or eighth before a missing quarter.
    for (int i=0;i<16;i+=4) if (!((target|own)&bit(i)))
      out|=(target|own)&bit(i-1) ? bit(i-1):bit(i-2);
    return out;
  }
  Mask hits[16]{};
  int n=0;
  for (int j=0;j<16;++j) if (target&bit(j+shift)) hits[n++]=bit(j+shift);
  const int k=(n+2)/3;
  if (mode==Random) {
    for (int i=n-1;i>0;--i) {
      seed^=seed<<13;seed^=seed>>17;seed^=seed<<5;
      std::swap(hits[i],hits[seed%(i+1)]);
    }
  }
  for (int j=0;j<n;++j)
    if (mode==Random ? j<k:mode==Alternate ? j%2==0:evolveFill::Euclid::pulse(n,k,0,j))
      out|=hits[j];
  return out;
}
Mask attenuated(Mode mode,Mask target,int shift,unsigned seed,Mask own,Mask add) {
  const Mask strong=marked(mode,target,shift,seed,own)&add;
  return strong ? add&~strong:0;
}
int weakLevel(int level,int amount) {
  return std::max(1,int(std::lround(level*std::pow(10.,-.006*amount))));
}
void accent(Phrase& ph,Mask weak,int base,int amount) {
  for (int i=0;i<16;++i) if (weak&bit(i)) ph.rows[i].setLevel(weakLevel(base,amount));
}
struct Stats {
  int trials=0,eligible=0,coverage[Total]{},active[Total]{},unique[Total]{};
  void add(Mask target,int shift,Mask own,Mask added,FILE* vectors) {
    ++trials;
    eligible+=count(added)>=2;
    std::set<Mask> seen{0};
    for (int m=0;m<Total;++m) {
      Mask weak=attenuated(Mode(m),target,shift,47,own,added);
      assert(!(weak&~added) && (!weak || weak!=added));
      active[m]+=weak!=0;
      unique[m]+=seen.insert(weak).second;
      coverage[m]+=seen.size()>1;
      if (vectors) fprintf(vectors," %u",weak);
    }
    if (vectors) fprintf(vectors,"\n");
  }
  void print(const char* label) const {
    printf("%s: %d settings, %d with >=2 new hits\n",label,trials,eligible);
    for (int i=1;i<Total;++i)
      printf("  %-10s %3d contrasts, %3d distinct from earlier modes, %3d cumulative\n",names[i],active[i],unique[i],coverage[i]);
  }
};
// Reuse actual playbackVolumeGain and SampleVoice. Impulses are test data only.
double render(int volume,int rate) {
  auto t=std::make_unique<PlaybackTrackState>();
  t->note.instrumentTable.tableIdx=t->note.auxTable.tableIdx=EMPTY_VALUE_8;
  t->note.volume=volume;
  const float gain=playbackVolumeGain(nullptr,t.get());
  assert(std::abs(gain-volume/127.f)<1e-6);
  int16_t pcm[1024]{};pcm[256]=16000;pcm[257]=-16000;
  InstrumentSample s{};
  s.data=pcm;s.channels=1;s.frameCount=1024;s.sampleRate=rate;s.sustain=255;s.end=255;
  SampleVoice v;
  v.init(rate);v.configure(&s,0,gain,100,0,255,0,20000,0);
  v.noteOn();
  float audio[2048]{};
  v.render(audio,1024);
  double energy=0;
  for (float a:audio) {assert(std::isfinite(a));energy+=a*a;}
  assert(energy>0);
  return std::sqrt(energy);
}
void protection(Project& p) {
  auto& ph=p.phrases[0];phraseClear(&ph);
  auto& r=ph.rows[0];
  r.note=48;r.instrument=0;r.volume=73;r.fx[1]={fxSLI,128};
  ph.rows[1].timing=-1;ph.rows[2].fx[0]={fxPAN,18};ph.rows[3].noteEQ.hz[0]=100;
  ph.evolve.velocity=50;ph.evolve.select(4,true);ph.evolve.protect(5,true);
  ph.rows[6].dynamics.rest=1;ph.rows[7].swing=55;
  ph.rows[10].note=48;ph.rows[10].instrument=0; // 09 and 10 cannot change inherited level
  sampleSliceInitEven(&p.instruments[0].chip.sample,sliceModeEqual,128);
  Plan s;s.begin(p,ph,0x7fff,0,0,true);
  s.style=Plan::Euclidean;s.hits=16;s.toggleRest(11);
  const Mask add=s.added().bits[0];
  assert(add==0x7000 && s.sounds[0].slice==128);
  Phrase preview=ph;
  assert(s.apply(preview.rows,16));
  const Mask weak=attenuated(Beat,all,0,47,1,add);
  assert(weak==0x6000);
  accent(preview,weak,73,50);
  for (int i=0;i<16;++i) {
    auto& out=preview.rows[i];
    if (!(add&bit(i))) assert(!std::memcmp(&out,&ph.rows[i],sizeof(PhraseRow)));
    else assert(out.instrument==0 && out.note==48 && out.fx[0].command==fxSLI &&
                out.fx[0].value==128 && out.volume==(i==12 ? 73:37));
  }
  auto flat=ph;
  assert(s.apply(flat.rows,16));
  auto again=flat;
  for (int amount:{50,100,0,50}) accent(again,weak,73,amount);
  assert(!std::memcmp(again.rows,preview.rows,sizeof(ph.rows)));
  s.compare=true;
  assert(!s.apply(ph.rows,16));s.compare=false;
  ph.rows[14].swing=65;
  assert(!s.apply(ph.rows,16) && evolveFill::blank(ph.rows[12]));
  puts("Private copies: original, retry, stale destination, partial selection, X, timing, FX, EQ, Evolve, inheritance, chop 128 OK");
}
// Pattern guards intra-phrase inheritance. Show the risk across a Chain boundary.
void boundary(Project& p) {
  p.viewMode=ViewMode::classic;p.tracksCount=1;p.song[0][0]=0;
  chainClear(&p.chains[0]);
  p.chains[0].rows[0].phrase=0;p.chains[0].rows[1].phrase=1;
  phraseClear(&p.phrases[0]);phraseClear(&p.phrases[1]);
  auto& next=p.phrases[1].rows[0];next.note=48;next.instrument=0;
  Plan s;s.begin(p,p.phrases[0],all,0,0,true);
  s.style=Plan::Euclidean;s.hits=8;s.rebuild();
  auto ph=p.phrases[0];assert(s.apply(ph.rows,16));
  auto weak=attenuated(Beat,0x5555,0,47,0,0x5555);
  assert(ph.rows[14].volume==100 && next.volume==EMPTY_VALUE_16);
  accent(ph,weak,100,50);
  assert(ph.rows[14].volume==50);
  using Ref=touch::RhythmReference;
  assert(Ref::inheritsNext(p,{0,0},false));
  next.volume=73;
  assert(!Ref::inheritsNext(p,{0,0},false));
  s.accent.mode=touch::PatternAccent::Beat;
  s.accent.scan(p,0,0,0,0);
  assert(s.levels().soft==weak);
  next.volume=EMPTY_VALUE_16;
  s.accent.scan(p,0,0,0,0);
  assert(s.levels().kept==bit(14) && s.levels().soft==(weak^bit(14)));
  puts("Two phrases: Preview 47 protects step 15 before inherited level, allows attenuation before explicit 73.");
}
int main(int argc,char** argv) {
  assert(argc==2);
  FILE* vectors=std::fopen(argv[1],"w");assert(vectors);
  auto project=std::make_unique<Project>();
  auto& p=*project;p.pitchTable.length=96;p.pitchTable.octaveSize=12;
  auto& inst=p.instruments[0];inst.type=InstrumentType::Sample;
  auto& sample=inst.chip.sample;
  int16_t data[1024]{};sample.data=data;sample.channels=1;sample.frameCount=1024;
  sample.sampleRate=48000;sample.end=255;
  auto& ph=p.phrases[0];
  Stats stats[3];
  int shifts=0,drift=0,stable=0;
  for (int scene=0;scene<3;++scene) {
    phraseClear(&ph);
    const Mask own=scene ? 1:0;
    if (own) {ph.rows[0].instrument=0;ph.rows[0].note=48;ph.rows[0].volume=100;}
    Plan s;s.begin(p,ph,all,0,0,true);
    if (scene==2) s.toggleRest(6);
    auto test=[&](int style,int grid,int k) {
      s.style=style;s.grid=grid;s.hits=k;s.shift=0;
      Mask base=s.target(style).bits[0];
      for (int by=-8;by<8;++by) {
        s.shift=by;s.rebuild();
        Mask target=s.target(style).bits[0],add=s.added().bits[0];
        assert(target==rotate(base,by));
        assert(add==(target&~own&~(scene==2?64u:0u)));
        auto copy=ph;
        assert(s.apply(copy.rows,16)==bool(add));
        for (int i=0;i<16;++i) if (add&bit(i)) assert(copy.rows[i].volume==100);
        fprintf(vectors,"%d %d %d %d %d %u %u",scene,style-Plan::Offbeat,grid,k,by,target,add);
        stats[scene].add(target,by,own,add,vectors);
        for (int m=0;m<touch::PatternAccent::Count;++m) {
          s.accent.mode=touch::PatternAccent::Mode(m);
          auto preview=ph;
          const auto weak=attenuated(Mode(m),target,by,47,own,add);
          assert(s.levels().soft==weak && s.apply(preview.rows,16)==bool(add));
          for (int i=0;i<16;++i) {
            if (add&bit(i)) assert(preview.rows[i].volume==(weak&bit(i) ? 50:100));
            else assert(!std::memcmp(&preview.rows[i],&ph.rows[i],sizeof(PhraseRow)));
          }
        }
        s.accent.mode=touch::PatternAccent::Flat;
        if (!scene && count(target)>=3) {
          for (int i=0;i<16;++i) if (target&bit(i)) {
            const Mask rest=target^bit(i);
            Mask fixed=marked(Euclid,target,by,47,0)&rest;
            Mask recounted=marked(Euclid,rest,by,47,0)&rest;
            ++shifts;drift+=fixed!=recounted;
            stable+=(fixed==((rotate(marked(Euclid,base,0,47,0),by))&rest));
          }
        }
      }
    };
    for (int f=Plan::Offbeat;f<Plan::Euclidean;++f) test(f,16,3);
    for (int n:{4,8,16}) for (int k=1;k<=n;++k) test(Plan::Euclidean,n,k);
    assert(stats[scene].trials==528);
    stats[scene].print(scene==0?"Empty":scene==1?"Own 01":"Own 01, X07");
  }
  fclose(vectors);assert(stable==shifts);
  printf("Euclid before contrast guard: re-indexing after X changes %d/%d remaining masks. Frozen ordinal shifts correct %d/%d\n",drift,shifts,stable,shifts);
  for (int amount:{0,25,50,75,100}) {
    int level=weakLevel(100,amount);
    printf("Amount %3d: 100 -> %d, 73 -> %d, 40 -> %d",amount,level,weakLevel(73,amount),weakLevel(40,amount));
    for (int hz:{44100,48000}) {
      double ratio=render(level,hz)/render(100,hz);
      assert(std::abs(ratio-level/100.)<.0001);
      printf(", %d Hz %.2f dB",hz,20*std::log10(ratio));
    }
    puts("");
  }
  int diffs=0;
  for (int amount=0;amount<=100;++amount) {
    EvolveSettings e{};e.velocity=amount;e.velocityMode=EvolveSettings::AccentBeat;
    EvolveAccent a;a.include(e.velocityMode,0);a.include(e.velocityMode,2);
    for(int v=1;v<=PHRASE_VOLUME_MAX;++v) {
      const auto w=weakLevel(v,amount);
      assert(touch::PatternAccent::lower(v,amount)==w);
      assert(w>0 && w<=v && (!amount || w<=weakLevel(v,amount-1)));
      diffs+=w!=std::max(1,int(std::lround(v*a.gainAt(e,2,1.f))));
    }
  }
  printf("127 levels x 101 amounts: no boost or silence, monotonic. Differences from rounded full Evolve gain: %d\n",diffs);
  boundary(p);protection(p);
}
