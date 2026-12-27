// Read-only design probe. Only the existing editor and engine headers decide which event wins.
#include "touch_batch.h"
#include <cassert>
#include <cstdio>
#include <memory>

int main() {
  auto p=std::make_unique<Project>();
  p->pitchTable.length=96;
  p->pitchTable.octaveSize=12;
  p->grooveSettings.pitchKey={9,EvolveKey::Minor,0};
  tableClear(&p->tables[0]);
  auto& inst=p->instruments[0];
  inst.type=InstrumentType::Sample;
  auto& s=inst.chip.sample;
  int16_t silent[1024]{};
  s.data=silent;
  s.frameCount=1024;
  s.channels=1;
  s.sampleRate=8000;
  s.speedPercent=100;
  s.end=255;
  auto& ph=p->phrases[0];
  int naive=0,unsafe=0,visible=0,replayed=0,compared=0;
  // 0 = Repeat, 1 = Existing, 2 = Scale, 3 = protected gap, 4 = unavailable Scale
  for (int scene=0; scene<5; ++scene) {
    phraseClear(&ph);
    ph.length=16;
    s.slice=scene==2 || scene==4 ? 0:4;
    s.rootMidi=scene==2 ? 45:0;
    for(int i=0;i<16;i+=4) {
      auto& row=ph.rows[i];
      row.note=s.slice ? 48+i/4:48;
      row.instrument=0;
      row.volume=100;
    }
    if (scene==3) ph.rows[2].timing=1;
    touch::Batch b{};
    b.prepareEvolve(*p,0,false);
    b.evolveSeed=1; // id 0, same seed as prepareEvolve()
    b.evolveActivity=50;
    b.startFill();
    b.fillExisting=scene==1;
    b.fillScale=scene==2 || scene==4;
    b.mutationHits=b.canMutate()?1:0;
    b.mutationSpeed=0;
    b.ghostNotes=true;
    b.ghostLow=b.ghostHigh=40;
    b.evolveDuration=0;
    b.evolveRecovery=0;
    for(int extra=1;extra<=8;++extra) {
      b.fillExtra=extra;
      b.refreshScale(*p,0,0,0);
      auto e=b.evolveValues(true);
      assert(e.filling());
      evolveFill::Plan audio;
      audio.prepareFor(*p,ph,e);
      evolveFill::ScalePlan scale;
      scale.build(*p,0,e,audio,{0,0,0},p->grooveSettings.pitchKey);
      // A separate read-only plan from the same draft, sized to its requested extras.
      evolveFill::Plan inspect;
      inspect.prepareFor(*p,ph,e);
      const int goal=b.fillGoal();
      if(scene==4) assert(goal==0);
      for (int ticks=0;ticks<=480;ticks+=24) {
        int active=0;
        for(int i=0;i<16;++i) {
          const bool pitched=b.scaling();
          const int rank=pitched ? scale.slots[i].rank:audio.rank[i];
          PhraseRow a{},d{};
          const bool hit=pitched ? scale.resolve(ph,e,audio,i,ticks,a):audio.resolve(ph,e,i,ticks,a);
          const bool view=pitched ? b.scalePlan.resolve(ph,e,inspect,i,ticks,d):inspect.resolve(ph,e,i,ticks,d);
          assert(hit==view);
          if(hit) {
            assert(a.note==d.note && a.volume==d.volume && a.instrument==d.instrument);
            assert(a.dynamics.pitchCents==d.dynamics.pitchCents);
            ++active;
            assert(evolveFill::blank(ph.rows[i]) && a.volume==40);
            if(scene==1) {
              ++visible;
              const int donor=audio.sourceAt(e,i,ticks);
              if (donor!=b.fillPlan.sourceAt(e,i,ticks)) ++unsafe;
              if (donor!=b.repeatPlan.from[i]) ++naive;
              assert(audio.sourceAt(e,i,ticks)==inspect.sourceAt(e,i,ticks));
              assert(a.note==ph.rows[donor-1].note);
            }
          }
          ++compared;
          auto locked=e;
          locked.frozen=true;
          locked.frozenTick=ticks;
          PhraseRow saved{};
          const bool again=pitched ? scale.resolve(ph,locked,audio,i,ticks+113,saved):
                                      audio.resolve(ph,locked,i,ticks+113,saved);
          assert(again==hit);
          if (again) {
            assert(saved.note==a.note && saved.volume==a.volume && saved.dynamics.pitchCents==a.dynamics.pitchCents);
            ++replayed;
          }
          auto bypass=e;
          bypass.bypass=1;
          assert(!(pitched ? scale.resolve(ph,bypass,audio,i,ticks,saved):audio.resolve(ph,bypass,i,ticks,saved)));
          // Compact demonstrator data. No PCM or new timing or pitch model.
          if(extra!=4 || (ticks!=48 && ticks!=96 && ticks!=192)) continue;
          int src=hit ? audio.sourceAt(e,i,ticks):0;
          int note=hit ? a.note:ph.rows[i].note;
          int id=note>=96 ? 0:(s.slice ? note%4+1:45);
          std::printf("%d %d %d %d %d %d %d %d %d %d\n",scene,ticks,i+1,rank,src,id,
                      hit?int(a.dynamics.pitchCents):0,hit?int(a.volume):0,
                      int(ph.rows[i].timing),int(b.repeatPlan.from[i]));
        }
        assert(active==(b.scaling()?scale.active(e,ticks):audio.active(e,ticks)));
        assert(active<=goal);
      }
    }
  }
  std::fprintf(stderr,"row checks %d, frozen hits %d, Existing occurrences %d\n",compared,replayed,visible);
  std::fprintf(stderr,"wrong donors if using Repeat %d, if querying full editor plan %d\n",naive,unsafe);
  assert(naive>0 && unsafe>0);
}
