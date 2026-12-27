// Accent follows source-step positions, independent of note order and seed.
// Rank 0 is present from the start. Only playable Fill slots enter the plan.
struct EvolveAccent {
  static constexpr uint8_t absent=255;
  uint8_t firstStrong=absent,extra=0;
  bool weak=false;
  static bool marked(int mode,int i) {
    if (mode==EvolveSettings::AccentGroups) return i%16==0 || i%16==6 || i%16==12;
    return i%4==(mode==EvolveSettings::AccentOffbeat ? 2:0);
  }
  void include(int mode,int row,uint8_t rank=0) {
    if (marked(mode,row)) firstStrong=std::min(firstStrong,rank);
    else weak=true;
  }
  static EvolveAccent written(Project& p,const Phrase& ph,const EvolveSettings& e) {
    EvolveAccent a;
    const int n=ph.cycle && ph.cycle<ph.steps() ? ph.cycle:ph.steps();
    for (int i=0;i<n;++i)
      if (e.selected(i) && evolveVelocityEligible(p,ph.rows[i])) a.include(e.velocityMode,i);
    return a;
  }
  template<class Rank>
  void addFill(const EvolveSettings& e,int count,Rank rank) {
    extra=std::min<int>(count,e.fill.extra);
    for (int i=0;i<PHRASE_STEPS;++i) {
      const auto r=rank(i);
      if (r && r<=extra) include(e.velocityMode,i,r);
    }
  }
  bool contrast() const { return firstStrong!=absent && weak; }
  float gainAt(const EvolveSettings& e,int i,float p) const {
    if (!e.accent() || e.bypass || !contrast() || marked(e.velocityMode,i)) return 1.f;
    // Fill rounds m*p to the nearest integer. Start the ramp at the
    // first available strong attack, including on the way back down.
    const float q=firstStrong && extra ? (firstStrong-.5f)/extra:0.f;
    return p<=q ? 1.f:std::pow(10.f,-.006f*e.velocity*(p-q)/(1.f-q));
  }
  float gain(const EvolveSettings& e,int i,unsigned ticks) const {
    bool returning;
    return gainAt(e,i,evolveProgress(e,ticks,returning));
  }
  void applyExtra(const EvolveSettings& e,int i,unsigned ticks,PhraseRow& row) const {
    const float factor=gain(e,i,ticks);
    if (factor>=1.f) return;
    auto& d=row.dynamics;
    const float trim=row.trim()*factor;
    if (!row.hasTrim()) d.input=uint8_t(row.volume);
    d.gain=uint16_t(std::clamp<long>(std::lround(65535.f*trim),1,65535));
    row.volume=d.level();
  }
};
