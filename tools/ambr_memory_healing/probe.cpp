// Control model only. The sequencer and project format do not call this code.
#include "interaction.h"
#include "pitch_table_utils.h"
#include "synth/sample_age.h"
#include <cassert>
#include <cmath>
#include <cstdio>
#include <cstring>

namespace {
enum Clock { sinceStart, afterDueBars, afterDueTurns };
constexpr int bar=96, step=6;
int spacing(const Phrase& ph) {
  return ph.cycle && ph.cycle<ph.steps() ? ph.cycle : ph.steps();
}
// Due date assuming the identical phrase repeats. A restarted Cycle can
// have both shorter and longer gaps than its period across the seam.
int gap(const Phrase& ph,int pos) {
  const int c=spacing(ph);
  if (ph.continueCycle || pos+c<ph.steps()) return c;
  return ph.steps()-pos+pos%c;
}
// Number of nominal returns since a hit, assuming the same phrase repeats.
// Count whole cycles arithmetically. Only one gap per source row can be
// irregular on Reset. Interpolate through it while another phrase plays.
double returns(const Phrase& ph,int lastPos,int64_t deltaSteps) {
  const int c=spacing(ph), length=ph.steps();
  if(ph.continueCycle || length%c==0) return double(deltaSteps)/c;
  const int first=lastPos%c;
  const int k=1+(length-1-first)/c;
  const int last=first+(k-1)*c;
  const int seam=length-last+first;
  const int64_t absolute=lastPos+deltaSteps;
  const int pos=int(absolute%length);
  double turns=(absolute/length)*k-lastPos/c;
  if(pos<first) return turns+double(pos-first)/seam;
  if(pos>=last) return turns+k-1+double(pos-last)/seam;
  return turns+double(pos-first)/c;
}

void missedTurns() {
  Phrase ph{};
  int total=0, mismatch=0;
  double low=1,high=1;
  for(int n=1;n<=PHRASE_STEPS;n++) for(int c=0;c<=n;c++) for(bool carry:{false,true}) {
    ph.length=n; ph.cycle=c; ph.continueCycle=carry;
    for(int pos=0;pos<n;pos++) {
      const int first=gap(ph,pos);
      const int second=gap(ph,(pos+first)%n);
      // One omitted opportunity followed by a real hit.
      const double naive=double(second)/spacing(ph);
      low=std::min(low,naive); high=std::max(high,naive);
      mismatch+=naive!=1;
      assert(returns(ph,pos,first)==1.);
      assert(returns(ph,pos,first+second)==2.);
      assert(std::abs(returns(ph,pos,first+second/2)-(1.+double(second/2)/second))<1e-10);
      int elapsed=0;
      for(int i=1;i<=6;++i) {
        elapsed+=gap(ph,(pos+elapsed)%n);
        assert(returns(ph,pos,elapsed)==i);
      }
      total++;
    }
  }
  printf("One skipped return: %d / %d inconsistent with fixed divisor (%.5f to %.5f turns). Corrected: 0.\n",
         mismatch,total,low,high);
  ph.length=16;ph.cycle=5;ph.continueCycle=false;
  assert(returns(ph,10,6)==2.); // 11 -> skip 16 -> 01
  assert(returns(ph,6,11)==2.); // 07 -> skip 12 -> 02
}

struct Cell {
  // Read at a nominal grid step. Only a committed hit may write.
  int64_t lastStep=0;
  double load=0;
  int lastPos=0;
  double read(int64_t now,const Phrase& ph,int heal,Clock mode) const {
    assert(heal>0 && now>=lastStep);
    if (!load) return 0.;
    const int64_t delta=now-lastStep;
    const auto units=mode==afterDueTurns ? returns(ph,lastPos,delta)-1. :
      double(delta-(mode==sinceStart ? 0:gap(ph,lastPos)))*step/bar;
    return std::max(0.,load-std::max(0.,units)/heal);
  }
  double play(int64_t now,const Phrase& ph,int pos,int depth,int heal,Clock mode) {
    const auto prior=read(now,ph,heal,mode);
    lastStep=now;
    lastPos=pos;
    load=std::min(1.,prior+.25);
    return 1.-prior*depth/100.;
  }
};
struct Compact { uint32_t lastTick; uint16_t load; uint8_t lastPos, generation; };
Project p{};
SampleAgeMemory age;
int16_t data[1024]{};
void linked() {
  // Two identical rows. Equal Volume means the second rests first.
  p.tracksCount=2;
  calculateLinearPitchTable12TET(&p);
  tableClear(&p.tables[0]);
  auto& inst=p.instruments[0];
  inst.type=InstrumentType::Sample;
  auto& s=inst.chip.sample;
  s={}; s.data=data; s.frameCount=1024; s.channels=1; s.sampleRate=48000;
  s.speedPercent=100; s.end=255;
  auto& ph=p.phrases[20];
  phraseClear(&ph);
  ph.length=16;
  for (int i:{0,8}) {
    auto& r=ph.rows[i]; r.note=24; r.instrument=0; r.volume=100;
    assert(evolveStartEligible(p,r));
  }
  p.grooveSettings={};
  p.grooveSettings.interaction[1]={1,80,0,1};
  InteractionEngine interaction;
  Cell cells[PHRASE_STEPS]{};
  age.begin();
  EvolveSettings e{};
  e.velocity=60; e.duration=2; e.recovery=0;
  e.select(0,true); e.select(8,true);
  EvolveGroup existing{};
  existing.prepare(p,20,e);
  assert(existing.count==2);
  Cell continuous;
  for(int tick=0;tick<8*bar;++tick) {
    if(tick) age.advance();
    int lap=tick/bar, pos=tick%bar;
    bool source=(lap==4 || lap==5) && pos==48;
    assert(interaction.begin(p,1500)==2);
    if(source) interaction.collect(0,0,100,1);
    if(pos==0 || pos==48) {
      const auto row=pos/step;
      const double control=row ? continuous.play(tick/step,ph,row,60,4,afterDueTurns):1.;
      bool rest=interaction.rests(p,1,20,row,0,false,0,source ? 100:0,1);
      assert(rest==source);
      if(!rest) {
        interaction.collect(1,0,100,1);
        const auto level=cells[row].play(tick/step,ph,row,60,4,afterDueTurns);
        const auto wear=age.hit(1,0,0,100,2,0,1500);
        bool returning=false;
        const auto progress=evolveProgress(e,tick,returning);
        if(lap==6) {
          assert(std::abs(level-(row ? .7:.4))<1e-8);
          assert(progress==1.f);
          if(row) {
            assert(std::abs(control-.4)<1e-8);
            const auto v=evolveMultiplier(e,existing,row,tick);
            assert(v==1.f);
            printf("Row 09 pass 7, continuous vs rested: %.0f%% vs %.0f%%. Existing Velocity alone: %.0f%%.\n",
                   control*100,level*100,v*100);
          }
        }
        printf("Pass %d row %02d   proposed level %3.0f%%   Age %.1f%%   Evolve progress %.0f%%\n",
               lap+1,row+1,100*level,100*wear,100*progress);
      } else printf("Pass %d row %02d   Interaction Rest\n",lap+1,row+1);
    }
    interaction.finish(p.grooveSettings,[](int,float){assert(false);});
  }
}
void seams() {
  Phrase ph{};
  int cases=0,shorter=0,longer=0,visits=0;
  for(int n=1;n<=PHRASE_STEPS;n++) for(int c=0;c<=n;c++) for(bool carry:{false,true}) {
    ph.length=n; ph.cycle=c; ph.continueCycle=carry;
    CyclePhase phase{};
    int last[PHRASE_STEPS]{};
    Cell cells[PHRASE_STEPS]{};
    // Independent ground truth: skip the second visit to each row,
    // with an initially saturated cell. All second returns must be 55%.
    Cell sparse[PHRASE_STEPS]{};
    int times[PHRASE_STEPS]{};
    for(int lap=0;lap<4;lap++) {
      for(int i=0;i<n;++i) {
        int row=ph.sourceStep(i,phase);
        int now=lap*n+i+1;
        if(last[row]) assert(now-last[row]==gap(ph,(last[row]-1)%n));
        last[row]=now;
        if (lap==0) {
          shorter+=gap(ph,i)<spacing(ph);
          longer+=gap(ph,i)>spacing(ph);
        }
        const auto before=cells[row].load;
        const auto got=cells[row].play(now,ph,i,60,4,afterDueTurns);
        assert(std::abs(got-(1.-.6*before))<1e-8);
        auto& v=times[row];
        if(v==0) sparse[row]={now,1.,i};
        if(v==2) {
          const auto gain=sparse[row].play(now,ph,i,60,4,afterDueTurns);
          assert(std::abs(gain-.55)<1e-8);
        }
        ++v;
        visits++;
      }
      phase=ph.nextPhase(phase);
    }
    for(int i=0;i<spacing(ph);i++) assert(times[i]>=3);
    cases++;
  }
  printf("%d length/cycle/continuation cases, %d visits. First passes: %d short and %d long gaps.\n",
         cases,visits,shorter,longer);
}
// Return whole percentages for the eight visible opportunities.
void series(int period,int mask,int depth,int heal,Clock clock,int out[8]) {
  Cell cell;
  Phrase ph{}; ph.length=period;
  for(int i=0;i<8;i++) {
    out[i]=-1;
    if(!(mask&(1<<i))) continue;
    const auto t=int64_t(i)*period;
    const auto predicted=cell.read(t,ph,heal,clock);
    const auto g=cell.play(t,ph,0,depth,heal,clock);
    assert(g>=.25 && g<=1 && std::abs(g-(1.-depth*.01*predicted))<1e-8);
    if(!depth) assert(g==1.);
    out[i]=int(std::lround(100*g));
  }
}
void matrix() {
  for(int n:{5,16,64}) for(int mask=0;mask<=255;mask++)
    for(int depth:{0,15,30,45,60,75}) for(int heal:{1,2,4,8,16}) {
      printf("%d %d %d %d",n,mask,depth,heal);
      for(Clock clock:{sinceStart,afterDueBars,afterDueTurns}) {
        int values[8];
        series(n,mask,depth,heal,clock,values);
        for(int v:values) printf(" %d",v);
      }
      puts("");
    }
}
void limits() {
  // Same source row in a repeated phrase, separate track and copy.
  Phrase ph{}; ph.length=16;
  Cell cells[2][2]{};
  for(int i=0;i<4;i++) cells[0][0].play(i*16,ph,0,60,4,afterDueTurns);
  assert(cells[0][1].play(64,ph,0,60,4,afterDueTurns)==1.);
  assert(cells[1][0].play(64,ph,0,60,4,afterDueTurns)==1.);
  for(int i=0;i<10;i++) assert(cells[0][0].read(80,ph,4,afterDueTurns)==.75);
  assert(std::abs(cells[0][0].play(96,ph,0,60,4,afterDueTurns)-.7)<1e-8);
  for(int n:{5,16,64}) for(int mask:{255,239,207,129}) {
    printf("Period %d mask %d",n,mask);
    for(Clock clock:{sinceStart,afterDueBars,afterDueTurns}) {
      int values[8]; series(n,mask,60,4,clock,values);
      printf(" |"); for(int v:values) printf(" %d",v);
    }
    puts("");
  }
  // Constant first hit, no accumulated drift, bounded gain and full healing.
  for(int n=1;n<=128;++n) for(int h:{1,2,4,8,16}) {
    Cell cell;
    Phrase ph{}; ph.length=n;
    int64_t t=0;
    for(int i=0;i<10000;i++,t+=n) {
      auto g=cell.play(t,ph,0,75,h,afterDueTurns);
      assert(g==1.-std::min(i,4)*.1875);
    }
    assert(cell.read(t+h*n,ph,h,afterDueTurns)==0.);
    cell={};
    assert(cell.play(0,ph,0,75,h,afterDueTurns)==1.);
  }
  printf("Entries %d. Model %zu bytes per cell, compact layout %zu.\n",
    PROJECT_MAX_TRACKS*PROJECT_MAX_PHRASES*PHRASE_STEPS,sizeof(Cell),sizeof(Compact));
}
}
int main(int argc,char** argv) {
  if(argc==2 && !strcmp(argv[1],"--matrix")) matrix();
  else { linked(); seams(); missedTurns(); limits(); }
}
