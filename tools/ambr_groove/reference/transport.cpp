// Experiment only. Reuse the transport's look-ahead and Cycle helpers in a
// standalone host test. One grid step per track, no timing FX or loop ranges.
#include "playback.cpp"
#include "touch_suggest.h"

#include <cassert>
#include <memory>
#include <cstdio>

struct Cursor {
  Project& p;
  int t,song=0,bar=0,row=0;
  PlaybackTrackState state{};
  CyclePhase phase{};
  Cursor(Project& p,int t,bool loop=true):p(p),t(t) {
    state.mode=PlaybackMode::song;
    state.loop=loop;
  }
  int id() const { return playbackResolvePhraseAt(&p,song,t,bar); }
  int step() const { assert(id()<PROJECT_MAX_PHRASES);return p.phrases[id()].sourceStep(row,phase); }
  bool next() {
    const auto& ph=p.phrases[id()];
    if (!advanceTimingPosition(&p,t,state,song,bar,row)) return false;
    if (!row) phase=ph.nextPhase(phase);
    return id()<PROJECT_MAX_PHRASES;
  }
};

static void configure(Project& p,int a,int b,int period=0,bool carry=false) {
  p.tracksCount=2;
  for (auto& row:p.song) for (auto& id:row) id=EMPTY_VALUE_16;
  for (int i=0;i<4;i++) {
    auto& ph=p.phrases[i];
    phraseClear(&ph);ph.length=i ? b:a;
    if (i) { ph.cycle=period;ph.continueCycle=carry; }
  }
  for (int t=0;t<2;t++) {
    p.song[0][t]=t;
    p.patterns[t].length=t+1;
    for (int b=0;b<16;b++)
      p.patterns[t].bars[b].phrase=p.chains[t].rows[b].phrase=b<=t?t+b:EMPTY_VALUE_16;
  }
}

int main(int argc,char** argv) {
  auto heap=std::make_unique<Project>();
  auto& p=*heap;
  for (auto mode:{ViewMode::classic,ViewMode::simplified}) {
    p.viewMode=mode;
    configure(p,16,8);
    Cursor a(p,0),b(p,1);
    for(int i=0;i<8;i++){assert(a.next());assert(b.next());}
    assert(b.id()==2 && b.step()==0 && a.id()==0 && a.step()==8);
    configure(p,16,16,5,true);
    Cursor c(p,0),d(p,1);
    int counts[5]{},hits[5]{};
    for(int i=0;i<80;i++) {
      assert(c.step()==i%16 && d.step()==i%5);
      ++counts[d.step()];hits[d.step()]+=c.step()%4==0;
      assert(c.next());assert(d.next());
    }
    for(int i=0;i<5;i++) assert(counts[i]==16 && hits[i]==4);
    configure(p,16,16,5,false);
    Cursor reset(p,1);
    for(int i=0;i<80;i++){assert(reset.step()==i%16%5);assert(reset.next());}
    configure(p,8,16);
    Cursor noLoop(p,0,false);
    for(int i=0;i<7;i++)assert(noLoop.next());
    assert(!noLoop.next());
    p.song[1][0]=1;
    Cursor nextSong(p,0,false);
    for(int i=0;i<8;i++)assert(nextSong.next());
    assert(nextSong.song==1 && nextSong.bar==0 && nextSong.row==0 && nextSong.id()==1);
    printf("%s: 8/16 offset, Cycle 5 Continue and Reset, loop off and next Song row OK\n",
           mode==ViewMode::classic ? "Chains":"Patterns");
  }
  configure(p,16,16);
  // Measure the app projection as well as the raw transport. A hit every
  // third step makes an accidental phase reset visible in the mask.
  p.pitchTable.length=96;p.pitchTable.octaveSize=12;
  p.instruments[0].type=InstrumentType::AY1;
  for(int i=0;i<128;i+=3) touch::writeNote(p.phrases[0].rows[i],48,0);
  int cases=0,misses=0;
  for(int x=1;x<=128;x++)for(int y=1;y<=128;y++) {
    p.phrases[0].length=x;p.phrases[1].length=y;
    Cursor a(p,0),b(p,1);
    for(int i=0;i<y;i++) { assert(a.next());assert(b.next()); }
    assert(b.id()==2 && b.step()==0 && a.step()==y%x);
    touch::RhythmReference map;
    map.scan(p,0,1,1,2,0,true);
    for(int i=0;i<16;++i) {
      bool hit=((y+i)%x)%3==0;
      assert(map.allows(i,true)==hit);
      assert(map.allows(i,false)!=hit);
    }
    ++cases;misses+=a.step()!=0;
  }
  printf("Reference start row would be wrong in %d/%d length pairs if reset at target boundary\n",misses,cases);

  if (argc<2) return 0;
  auto output=std::fopen(argv[1],"w");
  assert(output);
  touch::RhythmSuggestions plan;
  auto& ph=p.phrases[2];
  for(int i:{2,10}) touch::writeNote(ph.rows[i],48,0);
  plan.begin(p,ph,StepMask{65535},0);plan.amount=4;
  touch::RhythmReference ref;
  ref.state=touch::RhythmReference::Ready;ref.track=0;
  for(unsigned mask=1;mask<65536;mask++) {
    if (__builtin_popcount(mask)!=4) continue;
    ref.hits=mask;ref.gaps=65535^mask;
    plan.setReference(ref);
    fprintf(output,"%u %u %u\n",mask,(unsigned)plan.patterns[plan.Between].bits[0],
            (unsigned)plan.patterns[plan.With].bits[0]);
  }
  std::fclose(output);
}
