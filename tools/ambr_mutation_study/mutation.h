#pragma once
// Experimental donor lookup. Only the offline probe includes this file.
#include "../ambr_existing_study/model.h"
#include <vector>

namespace study35 {
using existingStudy::sliceFX;
using existingStudy::identity;

struct Controls {
  unsigned hits=1, bars=2, back=50;
};

struct Plan {
  struct Target {
    uint16_t start;
    uint8_t count,order;
  };
  evolveFill::Plan baseline;
  Target slots[PHRASE_STEPS]{};
  std::vector<uint8_t> donors;
  unsigned eligible=0;

  // Prepare on a producer. Use the actual Preview 34 plan as the origin.
  // Reference metadata supplies the partition and inheritance guard.
  void prepare(Project& p,const Phrase& ph,const EvolveSettings& e,bool rotate=true) {
    *this={};
    baseline.prepareFor(p,ph,e);
    if (!e.filling() || !e.fill.existing) return;
    existingStudy::Plan ref;
    ref.prepare(p,ph,e.fill.range,e.seed);
    assert(!memcmp(ref.chosen.from,baseline.from,sizeof(baseline.from)));
    const int n=ph.cycle ? std::min(int(ph.cycle),ph.steps()):ph.steps();
    for (int i=0;i<n;++i) {
      if (!baseline.rank[i] || baseline.rank[i]>e.fill.extra) continue;
      const int origin=baseline.from[i]-1;
      const auto& base=ph.rows[origin];
      auto& slot=slots[i];
      slot.start=uint16_t(donors.size());
      int seen[PHRASE_STEPS]{};
      for (int j=0;j<n;++j) {
        const auto& r=ph.rows[j];
        if (ref.group[j]!=ref.group[i] || !evolveFill::usable(p,r) ||
            ref.classes[j]==ref.classes[origin]) continue;
        if (ref.guarded[i] && (r.instrument!=base.instrument || r.volume!=base.volume ||
                               sliceFX(r)!=sliceFX(base))) continue;
        int& key=seen[ref.classes[j]];
        if (!key) {
          donors.push_back(uint8_t(j+1));
          key=int(donors.size());
          ++slot.count;
        } else if (std::abs(i-j)<std::abs(i+1-int(donors[key-1])))
          donors[key-1]=uint8_t(j+1);
      }
      if (slot.count) {
        slot.order=uint8_t(eligible++);
        // On a common source set all rows rotate in the same direction.
        // Begin just after this row's original sound, wrapping at the end.
        if (rotate) {
          auto start=donors.begin()+slot.start;
          std::sort(start,donors.end(),[&](uint8_t a,uint8_t b){
            const int originKey=ref.classes[origin];
            return (ref.classes[a-1]-originKey+PHRASE_STEPS)%PHRASE_STEPS <
                   (ref.classes[b-1]-originKey+PHRASE_STEPS)%PHRASE_STEPS;
          });
        }
      }
    }
    assert(donors.size()<=PHRASE_STEPS*PHRASE_STEPS/4);
  }

  // Number of visits to a particular gap, reconstructed without consuming
  // a random stream. The same nominal tick may be queried many times.
  uint8_t at(const EvolveSettings& e,int i,uint32_t ticks,Controls c,bool rotate=true) const {
    assert(unsigned(i)<PHRASE_STEPS && c.back<=100 && c.bars>=1 && c.bars<=16);
    const uint8_t base=baseline.from[i];
    const auto& slot=slots[i];
    if (!slot.count || !c.hits) return base;
    const unsigned t=e.timeAt(ticks),rise=evolveRise(e);
    if (t<=rise) return base;
    const uint64_t windows=(t-rise)/(96u*c.bars);
    const uint64_t turns=windows*std::min(c.hits,eligible);
    const uint64_t v=turns/eligible+(slot.order<turns%eligible);
    if (!v) return base;
    // Spread returns evenly. Over 100+back visits, 100 departures and
    // back returns. Never return twice in succession or on the first visit.
    if (rotate && slot.count==1) return v%2 ? donors[slot.start]:base;
    const unsigned key=rotate ? evolveHash(e.seed):evolveHash(e.seed^(0x9e3779b9u*unsigned(i+1)));
    const uint64_t sum=v*c.back+key%100;
    const auto home=sum/(100+c.back);
    if (home!=(sum-c.back)/(100+c.back)) return base;
    const uint64_t index=((key>>8)+v-home-1)%slot.count;
    return donors[slot.start+index];
  }
  evolveFill::Plan snapshot(const EvolveSettings& e,uint32_t t,Controls c) const {
    auto out=baseline;
    for (int i=0;i<PHRASE_STEPS;++i) out.from[i]=at(e,i,t,c);
    return out;
  }
};
} // namespace study35
