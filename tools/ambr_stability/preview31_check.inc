// Host-only probe. The runner sets a disposable working directory.
void checkCuts31() {
  Fixture f(48000,120,0);
  auto& ph=f.p.phrases[1];
  phraseClear(&ph);
  auto& e=ph.evolve;
  auto& sample=f.p.instruments[1].chip.sample;
  for (int i:{0,4,8,12}) {
    auto& r=ph.rows[i];
    r.instrument=1; r.note=48; r.volume=100;
    e.select(i,true);
  }
  e.velocity=55; e.memory=60; e.healing=2;
  e.pitchCents=50; e.timing=4;
  e.duration=0; e.recovery=0;
  e.range={0,1000000,480,StartPattern::Whole,2,100,1,1,0,1,2};
  e.beats[1]={sampleMotion::onsetSource(sample),100,120000};
  require(chipnomadQueueProjectRefresh(f.s.get()),"queue Beat");
  float out[500];
  for (int j=0;j<4*96*6;++j) f.render(out,250);
  const auto status=chipnomadGetPlaybackStatus(f.s.get())->evolve[1];
  e.frozen=1; e.frozenTick=status.ticks;
  std::memcpy(e.heldLoad,status.memoryLoad,sizeof(e.heldLoad));
  for (int i:{0,4,8,12}) {
    require(status.cuts[i].valid(),"heard");
    ph.rows[i].dynamics.held=status.cuts[i];
  }
  auto& copy=f.p.phrases[8];
  require(renderFrozenPhrase(f.p,1,e,copy,0,nullptr,1,status.cuts),"convert");
  require(!copy.evolve.enabled(),"copy should be static");
  f.p.chains[1].rows[1].phrase=8;
  const char* path="beat.cct";
  require(projectSave(&f.p,path)==0,"save");
  std::unique_ptr<ChipNomadState,decltype(&chipnomadDestroy)> fresh{chipnomadCreate(),chipnomadDestroy};
  auto& p=fresh->project;
  require(projectLoad(&p,path)==0,"reopen");
  const auto& original=p.phrases[1];
  const auto& printed=p.phrases[8];
  require(original.evolve.frozen && !printed.evolve.enabled(),"reloaded settings");
  for (int i:{0,4,8,12}) {
    const auto c=status.cuts[i];
    require(original.rows[i].dynamics.held==c && printed.rows[i].dynamics.cut==c,"cut persisted");
    require(sampleMotion::matches(p.instruments[1].chip.sample,printed.rows[i],c),"matching source");
    require(original.evolve.heldLoad[i]==e.heldLoad[i],"memory");
    std::printf("CCT37 held=copy row=%d interval=%u..%u load=%u\n",i+1,c.first,c.last,unsigned(e.heldLoad[i]));
  }
}

// Can captured cuts survive a change in project tempo even after a new attack?
void tempo31() {
  Fixture f(48000,150,0);
  auto& ph=f.p.phrases[0];
  phraseClear(&ph);
  auto& e=ph.evolve;
  const auto& sample=f.p.instruments[0].chip.sample;
  auto& row=ph.rows[0];
  row.note=48; row.volume=100; row.instrument=0;
  e.select(0,true);
  e.range={0,1000000,960,StartPattern::Whole,2,100,1,1,0,0,4};
  e.beats[0]={sampleMotion::onsetSource(sample),480,120000};
  for (int bpm:{150,80,180}) {
    f.p.tickRate=bpm*.4f;
    require(chipnomadQueueProjectRefresh(f.s.get()),"tempo");
    float out[500];
    unsigned furthest=0;
    for (int i=0;i<800;++i) {
      f.render(out,250);
      const auto* v=f.s->sampleVoices[0][0];
      if (i>=100 && v->active()) furthest=std::max<unsigned>(furthest,v->playbackFrame());
    }
    const auto& p=f.s->audioProject;
    const auto read=chipnomadGetPlaybackStatus(f.s.get())->evolve[0];
    const auto grid=sampleMotion::BeatGrid::make(sample,e.beats[0],e.range,sampleMotion::fromSample(sample),
                                                unsigned(std::lround(25*p.tickRate)));
    if (!grid.count()) {
      require(!read.cutRevision && !read.cuts[0].valid(),"expired Song beats marker");
      require(furthest>19680,"original plays past old marker");
    } else {
      require(read.cutRevision && read.cuts[0].first==480 && read.cuts[0].last==grid.cell(0).last,
              "fresh Song beats marker");
    }
    std::printf("tempo=%.1f cells=%u revision=%u last=%u..%u furthest=%u\n",2.5*p.tickRate,grid.count(),
                read.cutRevision,read.cuts[0].first,read.cuts[0].last,furthest);
  }
}

void dense31(bool beat,bool edit) {
  Fixture f(48000,180,Live,Edge::Dense,true,true);
  for (int t=0;t<8;++t) {
    auto& e=f.p.phrases[t].evolve;
    e.velocityMode=EvolveSettings::Wander;
    e.timingMode=EvolveSettings::Turn;
    e.pitchMode=EvolveSettings::Wave;
    if (beat) {
      auto& s=f.p.instruments[t].chip.sample;
      e.range={0,1000000,480,StartPattern::Whole,2,100,1,1,0,1,1};
      e.beats[t]={sampleMotion::onsetSource(s),0,120000};
    }
  }
  require(chipnomadQueueProjectRefresh(f.s.get()),"dense refresh");
  constexpr int buffers=11250;
  constexpr double budget=256e6/48000;
  float out[512];
  Stats stats;
  unsigned seen=0;
  std::vector<double> cost(buffers);
  int cpuLate=0,wallLate=0,editLate=0,applied=0;
  bool pending=false;
  double total=0;
  for (int i=0;i<750;++i) f.render(out,256);
  const auto before=rssKiB();
  allocations=frees=0;
  for (int i=0;i<buffers;++i) {
    if (edit && i%6==0) {
      pending=true;
      auto draft=f.p.phrases[1];
      draft.evolve.velocity=5+i/6%90;
      if (beat) draft.evolve.beats[1].first=1+(i/6)%4800;
      require(chipnomadQueueRhythmPreview(f.s.get(),1,draft,f.p.grooveSettings),"drag");
    }
    const auto tick=f.s->linkPhaseTicks;
    const double wall=now(CLOCK_MONOTONIC),cpu=now(CLOCK_THREAD_CPUTIME_ID);
    f.render(out,256);
    cost[i]=now(CLOCK_THREAD_CPUTIME_ID)-cpu;
    wallLate+=now(CLOCK_MONOTONIC)-wall>budget;
    cpuLate+=cost[i]>budget;
    if (pending && tick!=f.s->linkPhaseTicks) {
      pending=false;
      ++applied;
      editLate+=cost[i]>budget;
    }
    total+=cost[i];
    stats.check(out,256);
    if (i%6==5) {
      stats.inspect(f);
      auto& status=*chipnomadGetPlaybackStatus(f.s.get());
      for (int t=0;t<8;++t) if (status.evolve[t].cutRevision) seen|=1u<<t;
    }
  }
  std::sort(cost.begin(),cost.end());
  std::printf("beat=%d edits=%d editLate=%d cpu_pct=%.3f p99_us=%.2f max_us=%.2f wallLate=%d cpuLate=%d alloc=%ld free=%ld rssKiB=%ld/%ld cuts=%02x age=%02x evolve=%02x memory=%02x\n",
    beat,applied,editLate,total/600000,cost[buffers*99/100],cost.back(),wallLate,cpuLate,allocations,frees,before,rssKiB(),
    seen,stats.ages,stats.evolves,stats.remembered);
  require(!allocations && !frees && (!beat || seen==255),"render or coverage");
  require(stats.ages==255 && stats.evolves==255 && stats.remembered==255,"other controls");
}
void review31() {
  std::printf("settings_bytes=%zu phrase_bytes=%zu reading_bytes=%zu\n",sizeof(EvolveSettings),sizeof(Phrase),sizeof(EvolveReading));
  checkCuts31();
  tempo31();
  for (int flags:{1,3,2,2,3,1}) dense31(flags&1,flags&2);
}
