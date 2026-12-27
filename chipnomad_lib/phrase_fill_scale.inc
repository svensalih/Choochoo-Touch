// Included after phrase_fill.inc. One fixed-size cache per playing track.
// Anchors and priority come from the producer's Repeat plan. Transposition
// and playback quantization belong to each occurrence of the phrase.
namespace evolveFill {
struct ScaleContext {
  int transpose,root;
  uint16_t mask;
  bool operator==(const ScaleContext& x) const {
    return transpose==x.transpose && root==x.root && mask==x.mask;
  }
  static ScaleContext at(const Project& p,int track,int shift,int root,ScalePreset preset) {
    if (track<0 || track>=PROJECT_MAX_TRACKS || !p.scaleApply || p.scaleMode ||
        !(p.scaleTracksMask&(1u<<track)) || p.pitchTable.octaveSize!=12) return {shift,0,0};
    return {shift,root,preset==scaleCustom ? p.scaleCustomMask:scalePresetMask(preset)};
  }
};

struct ScalePlan {
  EvolveAccent accent;
  struct Slot {
    int16_t cents[4];
    uint8_t count,rank,order;
  };
  Slot slots[PHRASE_STEPS]{};
  int phrase=-1,count=0,eligible=0,unknown=0,sliced=0;
  ScaleContext context{};

  // Keep the nearest or widest two destinations on each side. The
  // centre is excluded even if it would apply a fine-tuning correction.
  static Slot choices(const PitchTargets& grid,bool up,bool wide) {
    Slot result{};
    int16_t side[2][2]{};
    int used[2]{};
    for (int d=1;d<=12;++d) for (int sign:{1,-1}) {
      const int i=12+sign*(wide ? 13-d:d);
      if (!(grid.bits&(1u<<i))) continue;
      const int a=(sign>0)!=up;
      if (used[a]<2) side[a][used[a]++]=int16_t(grid.interval(i));
    }
    for (int d=0;d<2;++d) for (int a=0;a<2;++a)
      if (used[a]>d) result.cents[result.count++]=side[a][d];
    return result;
  }

  void build(const Project& p,int id,const EvolveSettings& e,const Plan& plan,
             ScaleContext ctx,EvolveKey global) {
    *this={};
    context=ctx;
    phrase=id;
    accent=plan.writtenAccent;
    const auto& ph=p.phrases[id];
    const auto key=e.fillKey(global);
    const auto& f=e.fill;
    if (!key.valid() || key.scale==EvolveKey::Free || !FillSettings::validRange(f.scaleRange)) return;
    const uint16_t mask=key.degrees();
    // Gaps in one run share an anchor. Compute the pitch grid once per run.
    PitchTargets grid{};
    int last=-1,ordinal=0;
    uint8_t priority[PHRASE_STEPS]{};
    for (int i=0;i<ph.steps();++i) if (plan.rank[i]) {
      const int anchor=plan.from[i]-1;
      if (anchor!=last) {
        last=anchor;
        grid.bits=0;
        const auto& row=ph.rows[anchor];
        const auto& inst=p.instruments[row.instrument];
        const auto& s=inst.chip.sample;
        const bool chop=sampleActsAsSliced(&s);
        if (!f.scaleRelative && chop) { ++sliced; continue; }
        if (!f.scaleRelative && (s.rootMidi<12 || s.rootMidi>119)) { ++unknown; continue; }
        const int note=row.note+(inst.transposeEnabled ? ctx.transpose:0);
        if (!chop && (note<0 || note>=p.pitchTable.length)) continue;
        const int base=f.scaleRelative ? 0:(int(s.rootMidi)-key.root)*100+
            sampleBaseCents(p,row,ctx.transpose,ctx.root,ctx.mask);
        grid.high=f.scaleRange*100;
        grid.low=-grid.high;
        grid.selectScale(base,mask);
      }
      if (!(grid.bits&~(1u<<12))) continue;
      slots[i]=choices(grid,(e.seed+ordinal++)%2,f.scaleWide);
      priority[plan.rank[i]-1]=uint8_t(i+1);
    }
    // Preserve Fill's priority order, skipping unusable gaps. Two linear
    // passes instead of re-ranking all empty steps on the audio thread.
    for (auto index:priority) if (index) slots[index-1].rank=uint8_t(++count);
    if (e.accent()) accent.addFill(e,count,[&](int i){ return slots[i].rank; });
    for (auto& s:slots) if (s.count>1 && s.rank<=f.extra) s.order=uint8_t(eligible++);
  }
  int active(const EvolveSettings& e,uint32_t ticks) const {
    if (!e.filling() || e.bypass) return 0;
    bool returning;
    return int(std::min<int>(count,e.fill.extra)*evolveProgress(e,ticks,returning)+.5f);
  }
  int interval(const EvolveSettings& e,int i,uint32_t ticks) const {
    const auto& s=slots[i];
    if (!s.count || s.rank>e.fill.extra) return 0;
    return s.cents[Plan::mutationIndex(e,ticks,s.order,s.count-1,eligible)];
  }
  bool resolve(const Phrase& ph,const EvolveSettings& e,const Plan& plan,int i,
               uint32_t ticks,PhraseRow& dst) const {
    if (unsigned(i)>=PHRASE_STEPS || !slots[i].rank || slots[i].rank>active(e,ticks)) return false;
    if (!Plan::write(ph,e,i,plan.from[i]-1,dst)) return false;
    if (e.accent()) accent.applyExtra(e,i,ticks,dst);
    dst.dynamics.pitchCents=int16_t(interval(e,i,ticks));
    return true;
  }
};
} // namespace evolveFill
