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
  enum Link : uint8_t { None, Pass, Toward, Neighbour, Adjacent, NoTarget,
                        OtherInstrument, Dense, OffScale, Limit, MovingPitch, Tuning };
  struct Slot {
    int16_t cents[4];
    uint8_t count,rank,order;
    Link link;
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

  // Resolve each run once at peak density. The plan's written mask stops at
  // selection holes, partial rows and Cycle. Never look into the next phrase.
  void connect(const Project& p,const Phrase& ph,const EvolveSettings& e,
               const Plan& plan,EvolveKey key,uint16_t mask) {
    const auto inScale=[mask](int note){ return mask & (1u<<((note%12+12)%12)); };
    for (int i=0;i<ph.steps();) {
      if (!plan.from[i]) { ++i; continue; }
      const int left=plan.from[i]-1,right=plan.afterRun(i);
      Slot* pick=nullptr;
      int hits=0;
      for (;i<right;++i) {
        auto& slot=slots[i];
        if (!slot.rank || slot.rank>e.fill.extra) continue;
        slot.link=Dense;
        pick=&slot;
        ++hits;
      }
      if (hits!=1) continue;
      auto& reason=pick->link;
      if (!plan.written.has(right)) { reason=NoTarget; continue; }
      const auto& row=ph.rows[right];
      if (row.instrument!=ph.rows[left].instrument) { reason=OtherInstrument; continue; }
      if (e.pitchCents) { reason=MovingPitch; continue; }
      if (p.pitchTable.octaveSize!=12) { reason=Tuning; continue; }
      const auto& inst=p.instruments[row.instrument];
      const int index=row.note+(inst.transposeEnabled ? context.transpose:0);
      if (index<0 || index>=p.pitchTable.length) { reason=Limit; continue; }
      auto base=[&](int j) {
        return (int(inst.chip.sample.rootMidi)-key.root)*100+
            sampleBaseCents(p,ph.rows[j],context.transpose,context.root,context.mask);
      };
      const int cents=base(left),a=std::lround(cents/100.),b=std::lround(base(right)/100.);
      if (!inScale(a) || !inScale(b)) { reason=OffScale; continue; }
      if (a==b) { reason=Neighbour; continue; }
      const int sign=b>a ? 1:-1;
      int first=a+sign;
      while (first!=b && !inScale(first)) first+=sign;
      if (first==b) { reason=Adjacent; continue; }
      int next=first+sign;
      while (next!=b && !inScale(next)) next+=sign;
      reason=Limit;
      for (int k=0;k<pick->count;++k) if (cents+pick->cents[k]==100*first) {
        std::swap(pick->cents[0],pick->cents[k]);
        reason=next==b ? Pass:Toward;
        break;
      }
    }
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
    if (f.scaleConnect && !f.scaleRelative && !f.scaleWide && !f.mutation && !f.existing)
      connect(p,ph,e,plan,key,mask);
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
