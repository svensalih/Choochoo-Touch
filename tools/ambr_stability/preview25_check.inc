// Preview 25 reproductions with Preview 25a regression checks. Runs inside probe.cpp's anonymous namespace.
// Keep it separate from release code. Output only counts, settings and levels.
void checkFreeze25() {
  constexpr int hz=48000;
  Fixture f(hz,120,0);
  auto& ph=f.p.phrases[0];
  phraseClear(&ph);
  auto& e=ph.evolve;
  e.memory=60;
  e.healing=2;
  for (int i:{0,8}) {
    auto& r=ph.rows[i];
    r.note=48; r.instrument=0; r.volume=100;
    e.select(i,true);
  }
  require(chipnomadQueueProjectRefresh(f.s.get()),"initialize two hits");
  float out[500]{};
  auto ticks=[&](ChipNomadState* s,int n) {
    for(int i=0;i<4*n;++i)
      require(chipnomadRender(s,out,250)==250,"two-hit render");
  };
  auto gain=[](ChipNomadState* s) { return s->sampleVoices[0][0]->evolveAtAttack(); };
  ticks(f.s.get(),5*96);
  auto heard=chipnomadGetPlaybackStatus(f.s.get())->evolve[0];
  require(heard.memoryLoad[0]==240 && heard.memoryLoad[8]==240,"both rows at floor");
  e.frozen=1; e.frozenTick=heard.ticks;
  std::copy_n(heard.memoryLoad,PHRASE_STEPS,e.heldLoad);
  require(chipnomadQueueProjectRefresh(f.s.get()),"freeze both rows");
  ticks(f.s.get(),96);
  require(projectSave(&f.p,"memory-frozen.cct")==0,"save real freeze");
  Phrase copy;
  require(renderFrozenPhrase(f.p,0,e,copy),"print frozen phrase");
  for(int i:{0,8}) require(std::abs(copy.rows[i].trim()-.4f)<.00002f &&
        ph.rows[i].volume==100 && !copy.evolve.enabled(),"printed gains or source");
  std::printf("freeze stored=%u/%u printed=%.5f/%.5f source=100/100\n",
    e.heldLoad[0],e.heldLoad[8],copy.rows[0].trim(),copy.rows[8].trim());
  for(int path:{0,1,2}) for(int at:{12,60}) {
    std::unique_ptr<ChipNomadState,decltype(&chipnomadDestroy)> s{chipnomadCreate(),chipnomadDestroy};
    auto& p=s->project;
    require(projectLoad(&p,"memory-frozen.cct")==0,"open real freeze");
    auto& saved=p.phrases[0];
    require(saved.evolve.frozen && saved.evolve.heldLoad[0]==240 &&
            saved.evolve.heldLoad[8]==240,"freeze payload");
    chipnomadInitChips(s.get(),hz,nullptr);
    require(chipnomadQueuePlaybackStartSong(s.get(),0,0,1),"restart");
    ticks(s.get(),at);
    require(std::abs(gain(s.get())-.4f)<.0001f,"heard after reload");
    auto draft=saved;
    draft.evolve.frozen=0; draft.evolve.frozenTick=0;
    std::fill_n(draft.evolve.heldLoad,PHRASE_STEPS,0);
    if (path) require(chipnomadQueueRhythmPreview(s.get(),0,draft,p.grooveSettings),"unfreeze draft");
    if (path==2) ticks(s.get(),1);
    if (path!=1) {
      saved=draft;
      require(chipnomadQueueProjectRefresh(s.get()),"unfreeze apply");
    }
    ticks(s.get(),(at<48 ? 49:145)-at-(path==2));
    const auto ninth=gain(s.get());
    ticks(s.get(),48);
    const auto first=gain(s.get());
    ticks(s.get(),48);
    const auto next=gain(s.get());
    std::printf("unfreeze path=%s after=%s row09=%.3f row01=%.3f next09=%.3f\n",
      path==2 ? "draft+apply":path ? "draft":"apply",at<48 ? "01":"09",ninth,first,next);
    for (float v:{ninth,first,next}) require(std::abs(v-.4f)<.0001f,"unfreeze failed to resume held load");
    if (path==1) {
      require(chipnomadQueueProjectRefresh(s.get()),"cancel");
      ticks(s.get(),48);
      require(std::abs(gain(s.get())-.4f)<.0001f,"cancel restored frozen 01");
      ticks(s.get(),48);
      require(std::abs(gain(s.get())-.4f)<.0001f,"cancel restored frozen 09");
    }
  }
}

void combined25(Fixture& f) {
  auto& g=f.p.grooveSettings;
  g.interaction[1]={1,80,2,1};
  g.interaction[3]={3,70,3,0};
  require(chipnomadQueueProjectRefresh(f.s.get()),"combined Interaction");
}

// At 48 kHz all checkpoints are aligned to 48,000 frames. Compare actual
// samples even when one render call straddles a delayed start.
void replay25() {
  Fixture a(48000,123,Live,Edge::None,true,true),b(48000,123,Live,Edge::None,true,true);
  combined25(a);combined25(b);
  constexpr int blocks[]={117,512,128,1024,65,257};
  int k=0,changed=0,mismatch=0,rests=0,played=0,duck=0;
  std::vector<float> x(96000),y(96000);
  Stats stats;
  for (int sec=0;sec<40;++sec) {
    a.edit(sec);b.edit(sec);
    for(int i=0;i<48000;i+=256) a.render(&x[2*i],std::min(256,48000-i));
    for(int i=0;i<48000;) {
      const auto n=std::min(48000-i,blocks[k++%6]);
      b.render(&y[2*i],n); i+=n;
    }
    for (int j=0;j<96000;++j) changed+=x[j]!=y[j];
    stats.check(x.data(),48000);stats.inspect(a);
    const auto& l=*chipnomadGetPlaybackStatus(a.s.get());
    const auto& r=*chipnomadGetPlaybackStatus(b.s.get());
    rests+=l.interactionDecision[1]==InteractionLink::rest;
    played+=l.interactionDecision[1]==InteractionLink::played;
    duck+=l.interactionLevel[3]>0 && l.interactionLevel[3]<101;
    for(int t=0;t<8;++t) {
      const auto& u=l.evolve[t];const auto& v=r.evolve[t];
      mismatch+=u.ticks!=v.ticks || u.memoryRow!=v.memoryRow || u.memoryLevel!=v.memoryLevel ||
        std::memcmp(u.memoryLoad,v.memoryLoad,PHRASE_STEPS) || l.lastAge[t].wear!=r.lastAge[t].wear ||
        l.interactionDecision[t]!=r.interactionDecision[t] || l.interactionLevel[t]!=r.interactionLevel[t] ||
        l.tracks[t].liveStep!=r.tracks[t].liveStep;
    }
  }
  std::printf("mixed changed=%d/3840000 stateDiff=%d/320 sampled_rest=%d played=%d reduced=%d remembered=%02x\n",
              changed,mismatch,rests,played,duck,stats.remembered);
  require(rests && played && duck && stats.remembered==255,"combined coverage");
  require(!changed && !mismatch,"mixed block independence");
}

// Measure complete callbacks only, with no shortened buffer every second.
// 48,000 frames per second is not divisible by 256. Align edits to the
// next full callback and classify the tick where the engine consumes them.
void timing25(int block,bool memory,bool links,int seconds,bool rapid=false) {
  constexpr int hz=48000;
  Fixture f(hz,123,Live,rapid ? Edge::Dense:Edge::None,true,memory);
  if (links) combined25(f);
  struct Bucket {
    int all=0,late=0;
  } groups[4]{}; // render only, tick, draft, project
  const auto budget=block*1e6/hz;
  int overCPU=0,lateSwitch=0,lateFault=0,repeat=0,sec=-1,pending=0;
  double cost=0,peakCPU=0;
  bool prevLate=false;
  float out[1024]{};
  const int count=hz*seconds/block;
  std::vector<double> times(count);
  std::vector<int> lateAt;
  Stats stats;
  allocations=frees=0;
  const int first=hz*4/block;
  for (int i=0;i<first+count;++i) {
    const int next=i*block/(rapid ? hz/60:hz);
    if (next!=sec) {
      sec=next;
      // First let the engine consume the initial project refresh.
      if (rapid && sec>0) {
        auto draft=f.p.phrases[1];
        draft.evolve.memory=1+sec%75;
        draft.evolve.healing=(sec/60)%5;
        require(chipnomadQueueRhythmPreview(f.s.get(),1,draft,f.p.grooveSettings),"drag Memory");
        pending=2;
      } else {
        f.edit(sec);
        if (sec) pending=sec%8 ? 2:3;
      }
    }
    const auto tick=f.s->linkPhaseTicks;
    rusage before{},after{};
    require(!getrusage(RUSAGE_THREAD,&before),"getrusage");
    const double cpu=now(CLOCK_THREAD_CPUTIME_ID);
    const double start=now(CLOCK_MONOTONIC);
    f.render(out,block);
    const double us=now(CLOCK_MONOTONIC)-start;
    const double work=now(CLOCK_THREAD_CPUTIME_ID)-cpu;
    require(!getrusage(RUSAGE_THREAD,&after),"getrusage");
    int type=0;
    if (tick!=f.s->linkPhaseTicks) {
      type=pending ? pending:1;
      pending=0;
    }
    if (i<first) continue;
    times[i-first]=us; cost+=work;
    peakCPU=std::max(peakCPU,work);
    auto& group=groups[type];
    ++group.all;
    if (us>budget) {
      ++group.late;lateAt.push_back(i-first);
      lateSwitch+=after.ru_nivcsw!=before.ru_nivcsw || after.ru_nvcsw!=before.ru_nvcsw;
      lateFault+=after.ru_majflt!=before.ru_majflt || after.ru_minflt!=before.ru_minflt;
      overCPU+=work>budget;
      repeat+=prevLate;
    }
    prevLate=us>budget;
    stats.check(out,block);
    if (i%100==0) stats.inspect(f);
  }
  std::sort(times.begin(),times.end());
  if (rapid) std::printf("dense60Hz ");
  std::printf("frames=%d memory=%d links=%d n=%d cpu=%.3f p99_us=%.1f p999_us=%.1f max_us=%.1f cpuMax_us=%.1f late=%zu lateCPU=%d switched=%d faults=%d adjacent=%d alloc=%ld free=%ld",
              block,memory,links,count,100.*cost/(budget*count),times[count*99/100],
              times[count*999/1000],times.back(),peakCPU,lateAt.size(),overCPU,
              lateSwitch,lateFault,repeat,allocations,frees);
  for(auto& g:groups) std::printf(" %d/%d",g.late,g.all);
  std::printf(" indexes=");
  for(int n:lateAt) std::printf("%d,",n);
  std::printf("\n");
  require(!allocations && !frees,"render heap activity");
  require(stats.ages==255 && stats.evolves==255 && (!memory || stats.remembered==255),"timing coverage");
}

// Compare the same two source attacks before and after the Save as Phrase
// conversion. Inspect both the source and a second track reacting to it.
void transfer25() {
  for (int mode:{0,1}) for (bool print:{false,true}) for (bool reopen:{false,true}) {
    Fixture f(48000,120,0);
    for (int t:{0,1}) {
      auto& ph=f.p.phrases[t];
      phraseClear(&ph);
      for (int i:{0,8}) {
        auto& row=ph.rows[i];
        row.note=48; row.instrument=t; row.volume=100;
      }
    }
    auto& e=f.p.phrases[0].evolve;
    e.memory=60;e.healing=2;e.frozen=1;
    for (int i:{0,8}) { e.select(i,true); e.heldLoad[i]=240; }
    if (print) {
      require(renderFrozenPhrase(f.p,0,e,f.p.phrases[8]),"transfer");
      f.p.chains[0].rows[0].phrase=8;
    }
    f.p.grooveSettings.interaction[1]={1,80,0,uint8_t(mode)};
    std::unique_ptr<ChipNomadState,decltype(&chipnomadDestroy)> fresh{nullptr,chipnomadDestroy};
    auto* player=f.s.get();
    if (reopen) {
      fresh.reset(chipnomadCreate());
      player=fresh.get();
      require(projectSave(&f.p,"transfer.cct")==0,"save link");
      require(projectLoad(&player->project,"transfer.cct")==0,"open link");
      chipnomadInitChips(player,48000,nullptr);
      require(chipnomadQueuePlaybackStartSong(player,0,0,1),"restart link");
    } else require(chipnomadQueueProjectRefresh(player),"load link");
    float out[500];
    for (int i=0;i<196;++i) require(chipnomadRender(player,out,250)==250,"transfer render");
    const auto& status=*chipnomadGetPlaybackStatus(player);
    require(std::abs(player->sampleVoices[0][0]->evolveAtAttack()-.4f)<.0001f,"T1 printed level");
    if (mode) {
      require(status.interactionDecision[1]==InteractionLink::rest && status.tracks[1].liveStep==0,
              "Activity rest lost during transfer");
    } else {
      require(std::abs(player->sampleVoices[1][0]->evolveAtAttack()-(1.f-.4f*100.f/127.f))<.0001f,
              "Velocity changed during transfer");
    }
    std::printf("mode=%s input=%s reopen=%d T1_gain=%.5f T2_gain=%.5f T2_lastRow=%d decision=%d\n",
       mode ? "Activity":"Velocity",print ? "copy":"frozen",reopen,
       player->sampleVoices[0][0]->evolveAtAttack(), player->sampleVoices[1][0]->evolveAtAttack(),
       status.tracks[1].liveStep+1,status.interactionDecision[1]);
  }
}

// A slider moves between two attacks. Does the reading describe the last
// audible gain or a projection based on the new depth?
void display25() {
  Fixture f(48000,120,0);
  auto& ph=f.p.phrases[0];
  phraseClear(&ph);
  ph.rows[0].note=48; ph.rows[0].instrument=0; ph.rows[0].volume=100;
  ph.evolve.select(0,true);
  ph.evolve.memory=60; ph.evolve.healing=2;
  require(chipnomadQueueProjectRefresh(f.s.get()),"display fixture");
  for(int n:{385,1,95}) {
    if (n==1) {
      auto draft=ph;
      draft.evolve.memory=10;
      require(chipnomadQueueRhythmPreview(f.s.get(),0,draft,f.p.grooveSettings),"change depth");
    }
    float out[500];
    for(int i=0;i<4*n;++i) f.render(out,250);
    auto reading=chipnomadGetPlaybackStatus(f.s.get())->evolve[0];
    const float gain=f.s->sampleVoices[0][0]->evolveAtAttack();
    require(std::abs(gain-(n==95 ? .9f:.4f))<.0001f &&
      reading.memoryRow==1 && reading.memoryLevel==(n==95 ? 90:40),"display ahead of noteOn");
    std::printf("grid=%llu lastRow=%d shown=%d voiceGain=%.3f\n",
       (unsigned long long)f.s->playbackState.tracks[0].gridStep,
       reading.memoryRow,reading.memoryLevel,f.s->sampleVoices[0][0]->evolveAtAttack());
  }
}
