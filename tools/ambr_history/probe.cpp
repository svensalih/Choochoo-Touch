// Research executable only. Reuse the exact Preview 25a host fixtures, render
// wrapper and allocation counters without changing the engine or audit targets.
#define main unusedStabilityMain
#include "../ambr_stability/probe.cpp"
#undef main
#include "touch_evolve_save.h"
#include "interaction.h"

namespace {
constexpr int rate=48000;
constexpr int ticksPerBar=96;
constexpr int bars=12;
constexpr int selected=9; // 1-based, evaluated before the 12th bar ends
struct Point {
  uint64_t session,revision,bar,frame;
  struct Track {
    uint16_t phrase,pass,row;
    EvolveReading state;
  } track[PROJECT_MAX_TRACKS];
};

// Single-thread control for a future reference recording. Absolute frame
// ranges prevent reading audio after ring wrap. No save or audio output.
struct Ring {
  std::vector<float> data;
  size_t end=0;
  explicit Ring(size_t frames): data(frames*2) {}
  size_t size() const { return data.size()/2; }
  void append(const float* x,size_t n) {
    require(n<=size(),"oversized block");
    size_t i=end%size(),first=std::min(n,size()-i);
    std::copy_n(x,2*first,data.data()+2*i);
    std::copy_n(x+2*first,2*(n-first),data.data());
    end+=n;
  }
  bool read(size_t start,size_t n,float* dst) const {
    if (start>end || n>end-start || end-start>size()) return false;
    size_t i=start%size(),first=std::min(n,size()-i);
    std::copy_n(data.data()+2*i,2*first,dst);
    std::copy_n(data.data(),2*(n-first),dst+2*first);
    return true;
  }
};

void render(Fixture& f,float* dst,int frames,int block,Ring* ring=nullptr) {
  for (int i=0;i<frames;i+=block) {
    int count=std::min(block,frames-i);
    f.render(dst+2*i,count);
    if (ring) ring->append(dst+2*i,count);
  }
}
int difference(const std::vector<float>& a,const std::vector<float>& b) {
  int n=0;
  for(size_t i=0;i<a.size();++i) {
    require(std::isfinite(a[i]) && std::isfinite(b[i]),"nonfinite output");
    n+=a[i]!=b[i];
  }
  return n;
}
void replay(int bpm) {
  // At both tempos a transport tick occupies an integral number of frames.
  const int frames=rate*240/bpm;
  Fixture a(rate,bpm,Live,Edge::None,true,true),same(rate,bpm,Live,Edge::None,true,true);
  Fixture omitted(rate,bpm,Live,Edge::None,true,true);
  combined25(a);combined25(same);combined25(omitted);
  Ring ring(4*frames+17); // force nonaligned wrap
  std::vector<float> out(frames*2),again(out.size()),without(out.size()),saved(out.size()),copy(out.size());
  int changed=0,missed=0,ringDiff=0;
  Point point{};
  double replayMicros=0;
  for (int bar=1;bar<=bars;++bar) {
    // Committed edit to T1, made after playback starts. Replayed on the
    // same input boundary on B. C receives no change.
    if (bar==4) for (auto f:{&a,&same}) {
      f->p.phrases[0].rows[0].setLevel(12);
      require(chipnomadQueueProjectRefresh(f->s.get()),"edit");
    }
    render(a,out.data(),frames,256,&ring);
    const double t=now(CLOCK_THREAD_CPUTIME_ID);
    render(same,again.data(),frames,117);
    replayMicros+=now(CLOCK_THREAD_CPUTIME_ID)-t;
    render(omitted,without.data(),frames,256);
    int delta=difference(out,without);
    if (bar<4) require(!delta,"differ before edit");
    changed+=difference(out,again);
    missed+=delta;
    auto& st=*chipnomadGetPlaybackStatus(a.s.get());
    require(st.transportPlaying && st.linkPhaseTicks==uint64_t(bar*ticksPerBar-1),"clock mismatch");
    if (bar==selected) {
      saved=out;
      point={1,2,uint64_t(bar),ring.end,{}};
      for(int i=0;i<8;++i) {
        const auto& tr=st.tracks[i];
        require(st.evolve[i].phrasePlusOne==i+1,"active phrase");
        point.track[i]={uint16_t(i),uint16_t(tr.chainRow),uint16_t(tr.phraseRow),st.evolve[i]};
      }
    }
    if (bar>=4) {
      require(ring.read((bar-1)*frames,frames,copy.data()),"recent audio");
      require(!std::memcmp(out.data(),copy.data(),out.size()*sizeof(float)),"recent bytes");
      ringDiff+=difference(out,copy);
    }
  }
  require(ring.read(point.frame-frames,frames,copy.data()),"read past bar");
  require(!std::memcmp(saved.data(),copy.data(),copy.size()*sizeof(float)),"old bytes");
  ringDiff+=difference(saved,copy);
  require(!ring.read(point.frame-frames-18,frames,copy.data()),"expired bar accepted");
  require(!ring.read(ring.end,1,copy.data()),"future audio accepted");
  require(!changed && !ringDiff && missed>0,"replay or history check");

  // Test a tempting shortcut: use the last published Evolve readings of
  // the bar as frozen values, start the same project from its beginning.
  Fixture frozen(rate,bpm,Live,Edge::None,true,true);
  frozen.p.phrases[0].rows[0].setLevel(12);
  for (int t=0;t<8;++t) {
    auto& e=frozen.p.phrases[t].evolve;
    const auto& read=point.track[t].state;
    e.frozen=1;e.frozenTick=read.ticks;
    std::copy_n(read.memoryLoad,PHRASE_STEPS,e.heldLoad);
  }
  combined25(frozen);
  render(frozen,again.data(),frames,256);
  const int freezeDiff=difference(saved,again);
  require(freezeDiff>0,"mix unexpectedly equals freeze");
  std::printf("bpm=%d bars=%d values=%d replay_diff=%d missing_edit_diff=%d replay_cpu_ms=%.2f ring_reads=%d ring_diff=%d expired=rejected future=rejected freeze_bar=%d restart_frozen_diff=%d/%d\n",
    bpm,bars,2*frames*bars,changed,missed,replayMicros*.001,bars-2,ringDiff,selected,freezeDiff,2*frames);
}

// Isolate the information lost inside ONE bar when a source row repeats.
void cycleCase() {
  Fixture x(rate,80,0);
  x.p.tracksCount=1;
  auto& ph=x.p.phrases[0]; phraseClear(&ph);ph.cycle=4;
  auto& r=ph.rows[0]; r.note=48;r.instrument=0;r.volume=100;
  auto& e=ph.evolve;e.memory=60;e.healing=2;e.select(0,true);
  require(chipnomadQueueProjectRefresh(x.s.get()),"cycle");
  std::vector<float> out(rate*2);
  auto pass=[&](bool printed) {
    std::printf("%s",printed ? "copy":"live");
    for(int i=0;i<4;i++) {
      render(x,out.data(),36000,256);
      const float gain=x.s->sampleVoices[0][0]->evolveAtAttack();
      require(std::abs(gain-(printed ? .55f:1.f-.15f*i))<.00002f,"Cycle gain");
      std::printf(" %.5f",gain);
    }
    std::puts("");
  };
  pass(false);
  auto read=chipnomadGetPlaybackStatus(x.s.get())->evolve[0];
  auto draft=e;draft.frozen=1;draft.frozenTick=read.ticks;
  std::copy_n(read.memoryLoad,PHRASE_STEPS,draft.heldLoad);
  require(read.memoryLoad[0]==180,"last heard load");
  const auto original=ph;
  require(touch::saveEvolvedPhrase(x.p,0,0,1,0,draft)==touch::UniqueResult::changed,"save copy");
  require(!std::memcmp(&original,&ph,sizeof(ph)),"source changed");
  require(chipnomadQueueProjectRefresh(x.s.get()),"use copy");
  pass(true);
}
// Alternative for the narrow case of a one-shot, Memory alone and no
// displacement. Materialize each occurrence separately into an empty bar.
// The existing frozen-row converter supplies trim and Interaction strength.
void expand(int cycle) {
  Fixture x(rate,80,0);
  x.p.tracksCount=1;
  auto& ph=x.p.phrases[0]; phraseClear(&ph);ph.cycle=cycle;ph.continueCycle=true;
  auto& r=ph.rows[0];r.note=48;r.instrument=0;r.volume=100;
  auto& e=ph.evolve;e.memory=60;e.healing=2;e.select(0,true);
  require(chipnomadQueueProjectRefresh(x.s.get()),"expand source");
  std::vector<float> out(2*9000);
  Phrase expanded{};
  phraseClear(&expanded);
  const auto original=ph;
  float levels[16]{};
  const int skip=cycle==5 ? 1:0; // 2nd bar starts inside the previous cycle.
  if (skip) for (int i=0;i<16;++i) render(x,out.data(),9000,256);
  std::printf("expand cycle=%d bar=%d",cycle,skip+1);
  for (int step=0;step<16;++step) {
    render(x,out.data(),9000,256);
    const auto& status=*chipnomadGetPlaybackStatus(x.s.get());
    const auto& track=status.tracks[0];
    const bool hit=track.liveGrid==track.gridStep && track.liveStep==0;
    require(hit==((16*skip+step)%cycle==0),"unexpected source step");
    if (!hit) continue;
    auto draft=e;draft.frozen=1;draft.frozenTick=status.evolve[0].ticks;
    draft.heldLoad[0]=status.evolve[0].memoryLoad[0];
    Phrase printed;
    require(renderFrozenPhrase(x.p,0,draft,printed),"individual trim");
    expanded.rows[step]=printed.rows[0];
    levels[step]=x.s->sampleVoices[0][0]->evolveAtAttack();
    std::printf(" %02d@%.2f",step+1,levels[step]);
  }
  require(!std::memcmp(&original,&ph,sizeof(ph)),"changed source");
  Fixture y(rate,80,0);
  for(int t=1;t<8;++t) y.p.song[0][t]=EMPTY_VALUE_16;
  y.p.phrases[0]=expanded;
  require(projectSave(&y.p,"expanded.cct")==0,"serialize expanded");
  Fixture z(rate,80,0);
  require(projectLoad(&z.p,"expanded.cct")==0,"load expanded");
  require(projectFileVersion==31 && !z.p.phrases[0].cycle && !z.p.phrases[0].evolve.enabled(),"expected flat CCT 31");
  require(chipnomadQueueProjectRefresh(z.s.get()),"expanded refresh");
  float worst=0;
  for (int step=0;step<16;++step) {
    render(z,out.data(),9000,117);
    const auto& tr=chipnomadGetPlaybackStatus(z.s.get())->tracks[0];
    const bool hit=tr.liveGrid==tr.gridStep && tr.liveStep==step;
    require(hit==bool(levels[step]),"expanded step mismatch");
    if (!hit) continue;
    worst=std::max(worst,std::abs(levels[step]-z.s->sampleVoices[0][0]->evolveAtAttack()));
    require(z.p.phrases[0].rows[step].sourceTrim()==1.f,"source attenuation");
  }
  require(worst<.00002f,"expanded gains");
  std::printf(" max_gain_delta=%.8f\n",worst);
}

}
int main() {
  std::setvbuf(stdout,nullptr,_IOLBF,0);
  std::printf("bytes project=%zu age=%zu memory=%zu interaction=%zu status=%zu playback=%zu evolveReading=%zu point=%zu point64=%zu\n",
      sizeof(Project),sizeof(SampleAgeMemory),sizeof(PhraseMemory),sizeof(InteractionEngine),
      sizeof(PlaybackStatus),sizeof(PlaybackState),sizeof(EvolveReading),sizeof(Point),64*sizeof(Point));
  cycleCase();
  for(int cycle:{4,5,7}) expand(cycle);
  replay(80); replay(120);
  std::puts("PASS");
}
