// Standalone probe of the real Fill plan. No playback and no project files.
#include "phrase_evolve.h"
#include <cassert>
#include <cstdio>
#include <memory>

int main() {
  auto p = std::make_unique<Project>();
  p->pitchTable.length = 96;
  p->pitchTable.octaveSize = 12;
  tableClear(&p->tables[0]);
  auto& inst = p->instruments[0];
  inst.type = InstrumentType::Sample;
  int16_t data[64]{};
  auto& sample = inst.chip.sample;
  sample.frameCount = 64;
  sample.channels = 1;
  sample.sampleRate = 8000;
  sample.speedPercent = 100;
  sample.data = data;
  sample.start = 0;
  sample.end = 255;
  auto& ph = p->phrases[0];
  auto hit = [&](int i) {
    auto& r = ph.rows[i];
    r.note = 48;
    r.instrument = 0;
    r.volume = 100;
  };
  StepMask all{};
  for (int i = 0; i < PHRASE_STEPS; ++i) all |= StepMask::single(i);
  evolveFill::Plan plan;
  phraseClear(&ph);
  ph.length = 128;
  hit(0);
  plan.prepare(*p, ph, all);
  assert(plan.count == 127 && plan.from[127] == 1 && plan.rank[127]);
  ph.cycle = 7;
  plan.prepare(*p, ph, all);
  assert(plan.count == 6 && !plan.from[7]);
  ph.cycle = 0;
  ph.length = 1;
  plan.prepare(*p, ph, all);
  assert(!plan.count);
  ph.length = 16;
  ph.rows[2].timing = 1;
  hit(6);
  StepMask selected{};
  for (int i = 0; i < 16; ++i) if (i != 8) selected |= StepMask::single(i);
  plan.prepare(*p, ph, selected);
  assert(plan.sources == 2 && plan.count == 2 && plan.from[1] == 1 && plan.from[7] == 7);
  // Check Scale destinations separately from their playback order.
  phraseClear(&ph);
  ph.length = 16;
  for (int i=0; i<16; i+=4) hit(i);
  sample.rootMidi=45;
  auto& e=ph.evolve;
  e.fill.scaleRange=5;
  e.fill.extra=4;
  e.seed=2;
  plan.prepare(*p,ph,all);
  evolveFill::ScalePlan scale;
  for (int wide=0; wide<2; ++wide) {
    e.fill.scaleWide=wide;
    scale.build(*p,0,e,plan,{0,0,0},{9,EvolveKey::Minor,0});
    assert(scale.count==12 && scale.slots[2].count==4);
    assert(scale.slots[2].rank<=4);
    const int expected[2][4]={{200,-200,300,-400},{500,-500,300,-400}};
    for (int i=0; i<4; ++i) {
      int cents=scale.slots[2].cents[i];
      assert(cents==expected[wide][i]);
      std::fprintf(stderr,"%s row 03 choice %d: %+d cents\n",wide?"Wide":"Near",i+1,cents);
    }
  }
  sample.rootMidi=0;
  scale.build(*p,0,e,plan,{0,0,0},{9,EvolveKey::Minor,0});
  assert(scale.count==0);
  for (unsigned mask = 1; mask < 65536; ++mask) {
    phraseClear(&ph);
    ph.length = 16;
    for (int i = 0; i < 16; ++i) if (mask & (1u << i)) hit(i);
    plan.prepare(*p, ph, all);
    // Each line corresponds to one nonempty mask, low bit = first step.
    for (int i = 0; i < 16; ++i) std::putchar('A' + plan.rank[i]);
    for (int i = 0; i < 16; ++i) std::putchar('A' + plan.from[i]);
    // Include the actual Auto rotation, adaptation and full active prefix
    // for comparison with the independent pre-study model.
    const int gaps=plan.count;
    for (int extra=1;extra<=gaps;++extra) {
      plan.prepare(*p,ph,all,extra,FillSettings::Auto);
      std::putchar('A'+plan.grid.turn);
      std::putchar('0'+plan.grid.match);
      for (int rank=1;rank<=extra;++rank)
        for (int i=0;i<16;++i) if (plan.rank[i]==rank) std::putchar('A'+i);
    }
    std::putchar('\n');
  }
}
