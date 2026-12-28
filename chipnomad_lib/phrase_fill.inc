// Included from phrase_evolve.h. Precompute on the producer side, then
// use the same immutable plan for playback, the editor and frozen copies.
#include "phrase_euclid.h"
namespace evolveFill {
inline bool blank(const PhraseRow& r) {
  const auto& d=r.dynamics;
  if (r.note!=EMPTY_VALUE_8 || r.instrument!=EMPTY_VALUE_8 || r.volume!=EMPTY_VALUE_16 ||
      r.timing || r.swing || r.noteEQ.bypass || d.any() || d.input || d.sourceGain ||
      d.wideTiming || !(d.cut==SampleCut{}) || !(d.held==SampleCut{})) return false;
  for (int j=0;j<3;++j) {
    if (r.fx[j].command!=FX_ID_EMPTY || r.fx[j].value ||
        r.noteEQ.gain[j] || r.noteEQ.q[j] || r.noteEQ.hz[j]) return false;
  }
  return true;
}

inline bool usable(Project& p,const PhraseRow& r) {
  // Start with self-contained one-shots. A single legal SLI selects a chop.
  // Never infer an instrument, an inherited level or a recorded sample cut.
  if (!evolveStartEligible(p,r) || r.dynamics.any() || r.dynamics.input ||
      r.dynamics.sourceGain || r.dynamics.wideTiming) return false;
  for (auto fx:r.fx) if (fx.command==FX_ID_EMPTY && fx.value) return false;
  return true;
}

struct Plan {
  EvolveAccent writtenAccent,accent;
  // 0 is absent. Both maps are one-based so that row 128 fits.
  uint8_t from[PHRASE_STEPS]{},rank[PHRASE_STEPS]{};
  StepMask written; // Usable anchors, including a final hit with no gap after it.
  int afterRun(int i) const {
    const auto source=from[i];
    while (i<PHRASE_STEPS && from[i]==source) ++i;
    return i;
  }
  int count=0,sources=0;
  Euclid grid;
  // Producer-owned storage moves between plan banks. Only active Mutation
  // phrases (and the current editor) need lists of alternative sources.
  struct Target {
    uint16_t first;
    uint8_t count,order;
  };
  std::vector<Target> targets;
  std::vector<uint8_t> alternatives;
  unsigned eligible=0;

  // Prepare once for each edit, never per sample. Prefer the centre of
  // the largest remaining gap, using distant subdivisions for equal gaps.
  void prepare(Project& p,const Phrase& ph,StepMask range,int extra=0,uint8_t rhythm=0) {
    *this={};
    const int n=ph.cycle && ph.cycle<ph.steps() ? ph.cycle:ph.steps();
    int source=-1;
    for (int i=0;i<n;++i) {
      if (!range.has(i)) { source=-1; continue; }
      const auto& r=ph.rows[i];
      if (!blank(r)) {
        source=usable(p,r) ? i:-1;
        if (source>=0) { ++sources; written|=StepMask::single(i); }
      }
      else if (source>=0) { from[i]=uint8_t(source+1); ++count; }
    }
    int distance[PHRASE_STEPS]{};
    for (int order=1;order<=count;++order) {
      int left=-1,right=n,best=-1,score=0;
      for (int i=0;i<n;++i) {
        if (!from[i] || rank[i]) left=i;
        distance[i]=i-left;
      }
      for (int i=n-1;i>=0;--i) {
        if (!from[i] || rank[i]) { right=i; continue; }
        const int space=std::min(distance[i],right-i);
        if (space>score || (space==score && evolveBeatPriority(i)<evolveBeatPriority(best))) {
          best=i;
          score=space;
        }
      }
      if (best<0) break;
      rank[best]=uint8_t(order);
    }
    if (rhythm) grid.arrange(n,written,sources,rank,count,extra,rhythm);
  }

  // Choose only on the producer side, once after prepare(). Each key
  // represents the written sound, not an occurrence, volume or PCM copy.
  // Return the first rank where Existing and Repeat actually differ.
  int chooseExisting(Project& p,const Phrase& ph,StepMask range,unsigned seed,int mutationLimit=0) {
    if (sources<2 || !count) return 0;
    const int n=ph.cycle && ph.cycle<ph.steps() ? ph.cycle:ph.steps();
    struct Source {
      int region=0,key=-1;
      unsigned slice=0;
      bool guarded=false;
    };
    struct Sound {
      int first=0,nearest=-1,uses=0;
      unsigned identity=0;
    };
    Source rows[PHRASE_STEPS]{};
    Sound sounds[PHRASE_STEPS]{};
    int target[PHRASE_STEPS]{},region=1,keys=0;
    for (int i=0;i<n;++i) {
      auto& info=rows[i];
      const auto& r=ph.rows[i];
      if (!range.has(i)) { ++region; continue; }
      if (!blank(r)) {
        if (!usable(p,r)) { ++region; continue; }
        for (auto fx:r.fx) if (fx.command==fxSLI) info.slice=fx.value;
        const int slices=sampleDecodeSliceCount(p.instruments[r.instrument].chip.sample.slice);
        const unsigned tone=slices ? (info.slice ? info.slice-1:r.note%slices):r.note;
        const unsigned identity=(unsigned(r.instrument)<<8)|tone;
        int k=0;
        while (k<keys && (rows[sounds[k].first].region!=region || sounds[k].identity!=identity)) ++k;
        if (k==keys) {
          sounds[k].first=i;
          sounds[k].identity=identity;
          ++keys;
        }
        info.key=k;
      }
      info.region=region;
      if (rank[i]) target[rank[i]-1]=i;
    }
    // A following partial command or a boundary may inherit state. Match
    // Repeat's instrument, input level and slice command in that case.
    bool nextComplete=false;
    for (int i=n-1;i>=0;--i) {
      if (!blank(ph.rows[i])) nextComplete=rows[i].key>=0;
      rows[i].guarded=!nextComplete;
    }
    if (mutationLimit>0) targets.resize(n);
    int firstChange=0;
    for (int k=0;k<count;++k) {
      const int i=target[k],anchor=from[i]-1;
      const auto& base=ph.rows[anchor];
      for (int j=0;j<keys;++j) sounds[j].nearest=-1;
      for (int j=0;j<n;++j) {
        const auto& src=rows[j];
        if (src.key<0 || src.region!=rows[i].region) continue;
        const auto& r=ph.rows[j];
        if (rows[i].guarded && (r.instrument!=base.instrument || r.volume!=base.volume ||
                                src.slice!=rows[anchor].slice)) continue;
        int& closest=sounds[src.key].nearest;
        if (closest<0 || std::abs(j-i)<std::abs(closest-i)) closest=j;
      }
      // Fewest uses wins. On ties prefer a different sound, then the
      // phrase seed. Work in activation order so a change of amount,
      // recovery or Ghost Notes never re-rolls an earlier hit.
      int best=2*PHRASE_STEPS+2,donor=anchor;
      unsigned tie=0;
      for (int j=0;j<keys;++j) {
        const auto& sound=sounds[j];
        if (sound.nearest<0) continue;
        const bool same=j==rows[anchor].key;
        const int cost=2*sound.uses+int(same);
        if (cost>best) continue;
        const unsigned h=evolveHash(seed ^ (0x9e3779b9u*unsigned(i+1)) ^
                                   (0x85ebca6bu*unsigned(sound.first+1)));
        if (cost<best || h<tie) {
          best=cost; tie=h;
          donor=same ? anchor:sound.nearest;
        }
      }
      if (!firstChange && donor!=anchor) firstChange=k+1;
      from[i]=uint8_t(donor+1);
      const int origin=rows[donor].key;
      ++sounds[origin].uses;
      if (k<mutationLimit) {
        // Start after Existing in written sound order, wrapping once.
        // nearest already filters the selection, Cycle and inherited state.
        auto& slot=targets[i];
        slot.first=uint16_t(alternatives.size());
        for (int step=1;step<keys;++step) {
          const int alt=sounds[(origin+step)%keys].nearest;
          if (alt<0) continue;
          alternatives.push_back(uint8_t(alt+1));
          ++slot.count;
        }
      }
    }
    for (auto& slot:targets) if (slot.count) slot.order=uint8_t(eligible++);
    return firstChange;
  }

  void prepareFor(Project& p,const Phrase& ph,const EvolveSettings& e) {
    prepare(p,ph,e.fill.range,e.fill.extra,e.fill.rhythm);
    if (e.fill.existing) chooseExisting(p,ph,e.fill.range,e.seed,e.fill.mutation ? e.fill.extra:0);
    if (e.accent()) {
      accent=writtenAccent=EvolveAccent::written(p,ph,e);
      accent.addFill(e,count,[&](int i){ return rank[i]; });
    }
  }

  // A slot can be queried by lookahead, playback, export and Freeze. Derive
  // its turn from active phrase time without advancing shared random state.
  uint8_t sourceAt(const EvolveSettings& e,int i,uint32_t ticks) const {
    const auto& f=e.fill;
    if (unsigned(i)>=PHRASE_STEPS) return 0;
    const auto base=from[i];
    if (!f.mutation || !f.every || size_t(i)>=targets.size() || !targets[i].count)
      return base;
    const auto& slot=targets[i];
    const unsigned index=mutationIndex(e,ticks,slot.order,slot.count,eligible);
    return index ? alternatives[slot.first+index-1]:base;
  }
  // Zero is home. Existing rotates sources, Scale rotates intervals.
  static unsigned mutationIndex(const EvolveSettings& e,uint32_t ticks,unsigned order,
                                unsigned others,unsigned eligible) {
    const auto& f=e.fill;
    if (!others || !eligible || !f.mutation || !f.every) return 0;
    const unsigned t=e.timeAt(ticks),rise=evolveRise(e);
    if (t<=rise) return 0;
    const uint64_t windows=(t-rise)/(96u*f.every);
    const uint64_t turns=windows*std::min<unsigned>(f.mutation,eligible);
    const uint64_t visits=turns/eligible+(order<turns%eligible);
    if (!visits) return 0;
    // With only one alternative, alternate even when Return is zero.
    if (others==1) return visits%2;
    // Distribute R returns over 100 departures plus R returns. A return
    // cannot occur twice in succession or on the first visit.
    const unsigned key=evolveHash(e.seed),r=f.returnPercent;
    const uint64_t sum=visits*r+key%100;
    const auto homes=sum/(100+r);
    if (homes!=(sum-r)/(100+r)) return 0;
    return 1+((key>>8)+visits-homes-1)%others;
  }

  int active(const EvolveSettings& e,uint32_t ticks) const {
    if (!e.filling() || e.bypass) return 0;
    bool returning;
    return int(std::min<int>(count,e.fill.extra)*evolveProgress(e,ticks,returning)+.5f);
  }
  bool resolve(const Phrase& ph,const EvolveSettings& e,int i,uint32_t ticks,PhraseRow& dst) const {
    if (unsigned(i)>=PHRASE_STEPS || !rank[i] || rank[i]>active(e,ticks)) return false;
    if (!write(ph,e,i,sourceAt(e,i,ticks)-1,dst)) return false;
    if (e.accent()) accent.applyExtra(e,i,ticks,dst);
    return true;
  }
  static bool write(const Phrase& ph,const EvolveSettings& e,int i,int anchor,PhraseRow& dst) {
    if (!blank(ph.rows[i])) return false;
    const auto& src=ph.rows[anchor];
    dst=ph.rows[i];
    dst.note=src.note;
    dst.instrument=src.instrument;
    dst.volume=src.volume;
    for (int j=0;j<3;++j) if (src.fx[j].command==fxSLI) dst.fx[j]=src.fx[j];
    if (e.fill.ghost) {
      // Preserve the input level for subsequent notes that inherit volume.
      const unsigned lo=std::clamp<int>(e.fill.low,1,99);
      const unsigned hi=std::clamp<int>(e.fill.high,lo,99);
      const unsigned level=lo+evolveHash(0x9e3779b9u*unsigned(i+1)+e.seed)%(hi-lo+1);
      dst.dynamics.input=uint8_t(src.volume);
      dst.dynamics.gain=uint16_t((level*65535+50)/100);
      dst.volume=dst.dynamics.level();
    }
    return true;
  }
};
} // namespace evolveFill
