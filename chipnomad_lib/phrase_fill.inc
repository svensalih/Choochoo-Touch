// Included from phrase_evolve.h. Precompute on the producer side, then
// use the same immutable plan for playback, the editor and frozen copies.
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
  // 0 is absent. Both maps are one-based so that row 128 fits.
  uint8_t from[PHRASE_STEPS]{},rank[PHRASE_STEPS]{};
  int count=0,sources=0;

  // Prepare once for each edit, never per sample. Prefer the centre of
  // the largest remaining gap, using distant subdivisions for equal gaps.
  void prepare(Project& p,const Phrase& ph,StepMask range) {
    *this={};
    const int n=ph.cycle && ph.cycle<ph.steps() ? ph.cycle:ph.steps();
    int source=-1;
    for (int i=0;i<n;++i) {
      if (!range.has(i)) { source=-1; continue; }
      const auto& r=ph.rows[i];
      if (!blank(r)) {
        source=usable(p,r) ? i:-1;
        if (source>=0) ++sources;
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
  }


  int active(const EvolveSettings& e,uint32_t ticks) const {
    if (!e.filling() || e.bypass) return 0;
    bool returning;
    return int(std::min<int>(count,e.fill.extra)*evolveProgress(e,ticks,returning)+.5f);
  }
  bool resolve(const Phrase& ph,const EvolveSettings& e,int i,uint32_t ticks,PhraseRow& dst) const {
    if (unsigned(i)>=PHRASE_STEPS || !rank[i] || rank[i]>active(e,ticks)) return false;
    const auto& src=ph.rows[from[i]-1];
    if (!blank(ph.rows[i])) return false;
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
