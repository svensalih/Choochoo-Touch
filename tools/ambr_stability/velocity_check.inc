// Measure the rendered stereo output, including the mixer. No sound files.
namespace velocityCheck {
using Levels=std::vector<double>;
constexpr int hz=48000,bar=3*hz,window=hz/8;
float peak=0.f;
Levels measure(int hits,int shape,bool mix,int mode,int amount,int seed,bool preview=false) {
  Fixture f(hz,80,0);
  for (int t=0;t<8;++t) {
    auto& ph=f.p.phrases[t];
    phraseClear(&ph);
    ph.length=16;
    if (t>int(mix)) { f.p.song[0][t]=EMPTY_VALUE_16;continue; }
    auto& a=f.p.instruments[t].chip.sample;
    std::fill_n(a.data,2*a.frameCount,0);
    uint32_t state=31;
    double last=0;
    for (int k=0;k<window;++k) {
      const double sec=double(k)/hz;
      state=1664525u*state+1013904223u;
      const double v=double(state)/4294967296.-.5;
      // Noise transient, low pulse, decaying midrange tone. Track 2 stays dry.
      const double x=t || shape==1 ? .5*std::sin(6.2831853*95*sec)*std::exp(-sec*24):
        shape==0 ? (v-last)*std::exp(-sec*65):.35*std::sin(6.2831853*550*sec)*std::exp(-sec*13);
      last=v;
      a.data[k*2]=a.data[k*2+1]=std::lround(8000*x);
    }
    for (int i=0;i<hits;++i) {
      auto& r=ph.rows[16*i/hits];
      r.instrument=t;r.note=48;r.volume=100;
    }
  }
  auto& ph=f.p.phrases[0];
  auto draft=ph;
  if (amount) {
    auto& e=draft.evolve;
    e.velocityMode=mode;e.velocity=amount;e.duration=2;e.recovery=3;e.seed=seed;
    for (int i=0;i<hits;++i) e.select(16*i/hits,true);
  }
  if (!preview) ph=draft;
  require(chipnomadQueueProjectRefresh(f.s.get()),"refresh");
  if (preview) require(chipnomadAuditionPhrase(f.s.get(),0,draft,&f.p.grooveSettings),"audition");
  Levels rms;
  std::vector<float> out(bar*2);
  for (int b=0;b<8;++b) {
    for (int k=0;k<bar;k+=250) f.render(out.data()+k*2,250);
    for (float v:out) {
      require(std::isfinite(v) && std::abs(v)<1,"invalid output or clipping");
      peak=std::max(peak,std::abs(v));
    }
    for (int i=0;i<hits;++i) {
      double sum=0;
      const int start=i*(bar/hits);
      for (int k=2*start;k<2*(start+window);++k) sum+=out[k]*out[k];
      require(sum>0,"missing hit");
      rms.push_back(std::sqrt(sum/(2*window)));
    }
  }
  return rms;
}
void run() {
  using E=EvolveSettings;
  constexpr const char* names[]={"Classic","Rotate","Wander","Random"};
  for (int hits:{8,2}) for (int shape:{0,1,2}) for (bool mix:{false,true}) {
    const auto dry=measure(hits,shape,mix,0,0,1);
    const int seeds=hits==8 && !shape && !mix ? 16:1;
    for (int mode:{E::Classic,E::Rotate,E::Wander,E::Random}) for (int amount:{25,50,75,100}) {
      Levels db,contrasts;
      for (int seed=1;seed<=seeds;++seed) {
        const auto wet=measure(hits,shape,mix,mode,amount,seed);
        if (seed==1 && !shape && hits==8)
          require(wet==measure(hits,shape,mix,mode,amount,seed,true),"audition vs applied");
        for (size_t i=0;i<dry.size();++i) {
          db.push_back(20*std::log10(dry[i]/wet[i]));
          if (i%hits==hits-1) {
            const auto mm=std::minmax_element(db.end()-hits,db.end());
            contrasts.push_back(*mm.second-*mm.first);
          }
        }
      }
      std::sort(db.begin(),db.end());
      std::sort(contrasts.begin(),contrasts.end());
      const double median=(db[db.size()/2-1]+db[db.size()/2])/2;
      const double spread=(contrasts[contrasts.size()/2-1]+contrasts[contrasts.size()/2])/2;
      // The soft-to-loud distance measures accents. A uniform attenuation
      // could pass a median level check without adding any dynamics at all.
      if (seeds>1 && mode!=E::Classic && amount>=50) require(spread>3,"weak dynamics");
      std::printf("hits=%d shape=%d mix=%d seeds=%d %s %d contrast_dB=%.2f median_dB=%.2f max_dB=%.2f\n",
                  hits,shape,mix,seeds,names[mode],amount,spread,median,db.back());
    }
  }
  std::printf("velocity peak=%.6f\n",peak);
}
} // namespace velocityCheck
