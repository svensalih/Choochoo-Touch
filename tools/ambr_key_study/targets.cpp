// Compare the real target masks on one selected row, no audio output.
#include "phrase_pitch.h"
#include <cassert>
#include <cstdio>
#include <memory>

int main() {
  auto p=std::make_unique<Project>();
  auto& ph=p->phrases[0];
  ph.length=16;
  ph.rows[0].instrument=0;
  ph.rows[0].note=48;
  auto& inst=p->instruments[0];
  p->pitchTable.length=96;
  p->pitchTable.octaveSize=12;
  inst.transposeEnabled=1;
  EvolveSettings settings{};
  settings.pitchCents=1200;
  settings.pitchMode=EvolveSettings::Turn;
  uint8_t active[PHRASE_STEPS]={1};
  int same=0, different=0;
  for (int root=0;root<12;root++) {
    EvolveKey major{uint8_t(root),EvolveKey::Major,0};
    EvolveKey minor{uint8_t((root+9)%12),EvolveKey::Minor,0};
    for (int midi=59;midi<=71;midi++) for (int shift:{-2,0,3}) {
      auto& sample=inst.chip.sample;
      sample.rootMidi=midi==59 ? 0:midi;
      sample.fineTune=15;
      PitchPlan a,b;
      a.build(*p,0,settings,active,shift,major);
      b.build(*p,0,settings,active,shift,minor);
      auto& x=a.targets(0);
      auto& y=b.targets(0);
      bool identical=x.bits==y.bits && x.correction==y.correction;
      assert(x.moves() && y.moves());
      if (sample.rootMidi) {assert(identical);same++;}
      else {assert(!identical);different++;}
    }
  }
  std::printf("PitchPlan relative major/minor, known roots: %d equal pairs; unknown: %d different pairs\n",same,different);
}
