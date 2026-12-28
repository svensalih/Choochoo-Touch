// Read-only host study, not linked to the Android application.
// Include the actual internal helper instead of approximating the swing curve.
#include "playback.cpp"
#include "touch_batch.h"
#include <cassert>
#include <memory>
#include <set>
#include <cstdio>

int main() {
  auto p=std::make_unique<Project>();
  p->pitchTable.length=96;
  Phrase& ph=p->phrases[0];
  phraseClear(&ph);
  auto& r=ph.rows[1];
  auto& g=p->grooveSettings;
  auto delay=[&](int source=1,int clock=1) { return grooveOffset(p.get(),0,source,r,6,clock); };
  std::set<int> offsets;
  for (int w=50;w<=75;++w) {
    g.global=w;
    offsets.insert(delay());
    assert(delay(0,0)==0);
  }
  assert((offsets==std::set<int>{0,1,2,3}));
  g.global=58;assert(delay()==1);
  printf("Swing 16th, 6 ticks, 50..75: %zu distinct offsets. 58 gives %d tick(s).\n",offsets.size(),delay());
  for (int tempo:{80,100,120}) {
    const double tick=60000./(24*tempo);
    r.timing=0; const int base=delay();
    r.timing=base; const int doubled=delay();
    assert(doubled==2*base);
    printf("%d BPM, inherited %.3f ms, copied as timing too %.3f ms\n",tempo,tick*base,tick*doubled);
  }
  r.timing=0;g.track[0]=67;assert(delay()==2);
  r.swing=50;assert(delay()==0);
  r.swing=75;assert(delay()==3 && delay(0,1)==0 && delay(1,0)==3);
  r.swing=0;assert(delay(0,1)==2 && delay(1,0)==0);
  r.timing=5;assert(delay()==5);
  printf("Row > track > project, row vs clock phase, tick clamp: OK\n");
  g={};phraseClear(&ph);
  ph.cycle=5;ph.continueCycle=true;
  CyclePhase phase{};
  int count=0,same=0;
  for (int loop=0;loop<5;++loop) {
    for (int i=0;i<16;++i) if (ph.sourceStep(i,phase)==0) {
      ++count; same+=i%4==0;
    }
    phase=ph.nextPhase(phase);
  }
  assert(count==16 && same==4 && phase.offset==0);
  printf("Cycle 5 Continue, 5 x 16: first row sounds %d times, %d on quarter beats\n",count,same);
  phraseClear(&ph);
  ph.length=128;
  auto& a=ph.rows;
  a[1].note=48;a[1].instrument=0;a[1].volume=100;
  a[2].fx[1]={fxPAN,0}; a[3].timing=-1; a[4].swing=50; a[5].noteEQ.hz[0]=800;
  a[6].dynamics.rest=1; a[7].volume=0; a[8].instrument=3; a[9].fx[0]={fxSLI,127};
  a[10].noteEQ.bypass=1; a[11].dynamics.micros=100; a[12].fx[0]={FX_ID_EMPTY,4};
  touch::Batch b; b.op=touch::BatchOp::fill;b.interval=1;b.pulses=1;b.note=60;
  for (int i=0;i<128;i++) b.mask|=StepMask::single(i);
  assert(!b.rhythm() && b.fillTarget(1,a[1]));
  Phrase probe=ph;
  b.apply(probe.rows,96,128);
  assert(probe.rows[1].note==60 && a[1].note==48);
  for (int i=0;i<128;++i)
    assert(evolveFill::blank(a[i])==(i==0 || i>=13));
  printf("Full hit can overwrite. Empty guard excludes 12 occupied cases. Row 128 reachable.\n");
  phraseClear(&ph);
  int16_t silent[1024]{};
  tableClear(&p->tables[0]);
  auto& inst=p->instruments[0];
  inst.type=InstrumentType::Sample;
  auto& s=inst.chip.sample;
  s.data=silent; s.frameCount=1024; s.channels=1; s.sampleRate=8000;
  s.speedPercent=100; s.end=255; s.rootMidi=45;
  a[0].note=48;a[0].volume=100;a[0].instrument=0;
  a[2].fx[0]={fxPAN,127};
  a[5]=a[0];
  evolveFill::Plan plan;
  plan.prepare(*p,ph,StepMask{0xffbf},3,FillSettings::Auto);
  assert(plan.from[1]==1 && plan.from[3]==0 && plan.from[4]==0 && plan.from[6]==0 && plan.from[7]==0);
  printf("Source inheritance stops at FX and selection gaps: OK\n");
}
