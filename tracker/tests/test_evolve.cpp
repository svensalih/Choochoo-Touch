#include "doctest.h"
#include "chipnomad_lib.h"
#include "project_utils.h"
#include "phrase_evolve.h"
#include "phrase_print.h"
#include "touch_evolve_save.h"
#include "touch_evolve_view.h"
#include "touch_batch.h"
#include "touch_note.h"
#include <cstring>
#include "touch_length.h"
#include "synth/sample_voice.h"
#include "export/export.h"
#include <algorithm>
#include <cstdlib>
#include <memory>
#include <vector>
#include <fstream>
#include <string>

namespace {
struct EvolveRig {
  std::unique_ptr<ChipNomadState,decltype(&chipnomadDestroy)> s{chipnomadCreate(),chipnomadDestroy};
  Project& p=s->project;
  EvolveRig() {
    projectInitTouchSong(&p);
    p.tickRate=32;
    for (auto& row:p.song) for (auto& cell:row) cell=EMPTY_VALUE_16;
    for (int t=0;t<2;++t) {
      p.song[0][t]=t;
      chainClear(&p.chains[t]);
      p.chains[t].rows[0].phrase=t;
      phraseClear(&p.phrases[t]);
      p.trackVolume[t]=100;
    }
    auto& inst=p.instruments[0];
    getInstrumentFunctions(InstrumentType::Sample).init(&inst);
    inst.volume=160;
    auto& a=inst.chip.sample;
    a.channels=1; a.sampleRate=8000; a.frameCount=720;
    a.attack=a.decay=a.release=0; a.sustain=255;
    a.data=static_cast<int16_t*>(malloc(a.frameCount*sizeof(int16_t)));
    REQUIRE(a.data);
    std::fill_n(a.data,a.frameCount,4096);
  }
  void hit(int id,int i,bool mark=true) {
    auto& ph=p.phrases[id];
    auto& row=ph.rows[i];
    row.note=48; row.instrument=0; row.volume=100;
    if (mark) {
      ph.evolve.velocity=70;
      ph.evolve.seed=23;
      ph.evolve.select(i,true);
    }
  }
  void begin() {
    chipnomadInitChips(s.get(),8000,nullptr);
    REQUIRE(chipnomadQueuePlaybackStartSong(s.get(),0,0,1));
  }
  std::vector<float> ticks(int count,int block=250) {
    const int frames=count*250;
    std::vector<float> out(frames*2);
    for (int i=0;i<frames;i+=block) {
      const int n=std::min(block,frames-i);
      REQUIRE(chipnomadRender(s.get(),out.data()+2*i,n)==n);
    }
    return out;
  }
  float gain(int t=0) const { return s->sampleVoices[t][0]->evolveAtAttack(); }
  EvolveReading read(int t=0) const { return chipnomadGetPlaybackStatus(s.get())->evolve[t]; }
};

TEST_CASE("Evolve bounded targets, independent recovery and mask resizing") {
  Phrase ph{};
  phraseClear(&ph);
  auto& e=ph.evolve;
  e.velocity=100;
  e.select(0,true);
  e.select(15,true);
  for (int d=0;d<=8;d++) for (int back=0;back<=9;back++) {
    e.duration=d; e.recovery=back;
    unsigned up=96u<<d,down=back ? 96u<<(back-1):0u;
    bool falling=false;
    CHECK(evolveProgress(e,0,falling)==0.f);
    CHECK(evolveProgress(e,up/2,falling)==.5f);
    CHECK(evolveProgress(e,up,falling)==1.f);
    CHECK(evolveProgress(e,up+down/2,falling)==(back ? .5f:1.f));
    CHECK(falling==bool(back));
    CHECK(evolveProgress(e,up+down,falling)==(back ? 0.f:1.f));
  }
  touch::LengthEdit edit{16,128,0};
  edit.repeat=true;
  REQUIRE(edit.apply(ph));
  CHECK(e.selected(127));
  CHECK_FALSE(e.selected(126));
  edit={128,16,0}; edit.confirm=true;
  REQUIRE(edit.apply(ph));
  CHECK_FALSE(e.selected(127));
  CHECK(e.selected(15));
  e.remove(0); e.remove(15);
  CHECK(!e.velocity);
}

TEST_CASE_FIXTURE(EvolveRig,"Evolve floor follows all five anchors without boosting or quantizing quiet hits") {
  auto& ph=p.phrases[0];
  ph.length=128;
  for (int i:{0,1,2,31,32,63,64,100,127}) hit(0,i);
  ph.rows[0].volume=0;
  ph.rows[1].volume=EMPTY_VALUE_16;
  ph.rows[2].volume=1;
  ph.rows[31].volume=127;
  ph.rows[32].fx[1]={fxPRO,100};
  EvolveGroup group;
  group.prepare(p,0);
  REQUIRE(group.count==6);
  auto& e=ph.evolve;
  CHECK(evolveFloor(0)==1.f);
  CHECK(evolveFloor(25)==.70f);
  CHECK(evolveFloor(50)==.35f);
  CHECK(evolveFloor(75)==.10f);
  CHECK(evolveFloor(100)==.01f);
  CHECK(evolveFloor(80)==doctest::Approx(.082));
  for (int v=0;v<=100;++v) {
    e.velocity=v;
    if (v) CHECK(evolveFloor(v)<evolveFloor(v-1));
    for (int i:{-1,0,1,3,32,128})
      CHECK(evolveMultiplier(e,group,i,96)==1.f);
    CHECK(evolveMultiplier(e,group,2,96)==doctest::Approx(evolveFloor(v)));
    CHECK(evolveMultiplier(e,group,31,96)==1.f);
    for (int i:{2,31,63,64,100,127}) {
      float prior=1.f;
      for (unsigned tick=0;tick<=96;tick+=4) {
        const float gain=evolveMultiplier(e,group,i,tick);
        CHECK(gain<=prior);
        CHECK(gain>=evolveFloor(v));
        prior=gain;
      }
      CHECK(evolveMultiplier(e,group,i,1000000)==prior);
    }
  }
  e.bypass=1;
  CHECK(evolveMultiplier(e,group,2,96)==1.f);
  e.bypass=0;
  ph.cycle=3;
  group.prepare(p,0);
  CHECK(group.count==1);
  CHECK(evolveMultiplier(e,group,2,96)==doctest::Approx(.01));
  CHECK(evolveMultiplier(e,group,127,96)==1.f);
}

TEST_CASE_FIXTURE(EvolveRig,"Evolve rotates accents only after recovery with independent speeds and stable targets") {
  auto& ph=p.phrases[0];
  ph.length=128;
  for (int i=0;i<128;++i) hit(0,i);
  auto& e=ph.evolve;
  e.velocity=75;
  e.recovery=2;
  EvolveGroup group;
  group.prepare(p,0);
  REQUIRE(group.count==128);
  for (unsigned cycle=0;cycle<128;++cycle) {
    const unsigned start=cycle*288;
    auto at=[&](int row,unsigned tick){return evolveMultiplier(e,group,row,start+tick);};
    CHECK(at(cycle,0)==1);
    CHECK(at(cycle,96)==doctest::Approx(.10));
    CHECK(at((cycle+1)%128,96)==1);
    CHECK(at(cycle,48)==at(cycle,192));
    CHECK(at(cycle,288)==1);
    CHECK(at(cycle,384)>at(cycle,96));
  }
  auto rate=[&](int i) {
    return (1-evolveMultiplier(e,group,i,48))/(1-evolveMultiplier(e,group,i,96));
  };
  CHECK(rate(0)!=doctest::Approx(rate(2)));
  for (int i=0;i<128;++i) {
    const float prior=evolveMultiplier(e,group,i,96);
    CHECK(evolveMultiplier(e,group,i,384)!=prior);
    CHECK(evolveMultiplier(e,group,i,96)==prior);
  }
  ph.cycle=1;
  group.prepare(p,0);
  CHECK(evolveMultiplier(e,group,0,48)!=evolveMultiplier(e,group,0,288+48));
  CHECK(evolveMultiplier(e,group,0,96)==evolveMultiplier(e,group,0,288+96));
}

TEST_CASE("Evolve rendered peaks match the curve at default and maximum Volume") {
  for (const int volume:{100,127}) {
    auto render=[&](int velocity,bool bypass) {
      EvolveRig x;
      x.hit(0,0); x.hit(0,8);
      auto& ph=x.p.phrases[0];
      ph.rows[0].volume=ph.rows[8].volume=volume;
      ph.evolve.velocity=velocity;
      ph.evolve.bypass=bypass;
      x.begin();
      const auto audio=x.ticks(150,117);
      auto peak=[&](int tick) {
        const auto start=audio.begin()+tick*500;
        return *std::max_element(start,start+1000);
      };
      return std::vector<float>{peak(0),peak(96),peak(144)};
    };
    const auto dry=render(100,true);
    REQUIRE(dry[1]>0);
    REQUIRE(dry[2]>0);
    for (int v:{0,25,50,75,100}) {
      CAPTURE(volume);
      CAPTURE(v);
      const auto wet=render(v,false);
      CHECK(wet[0]==dry[0]);
      CHECK(wet[1]/dry[1]==doctest::Approx(evolveFloor(v)).epsilon(.0001));
      CHECK(wet[2]==dry[2]);
    }
  }
}

TEST_CASE_FIXTURE(EvolveRig,"Evolve changes roles after Recovery and updates eligible rows in live preview") {
  hit(0,0); hit(0,8);
  auto& ph=p.phrases[0];
  ph.evolve.velocity=75;
  ph.evolve.recovery=1;
  begin(); ticks(97);
  CHECK(gain()==doctest::Approx(.10));
  ticks(96);
  CHECK(gain()==1);
  ticks(96);
  CHECK(gain()==1);
  ticks(48);
  CHECK(gain()<1);
  auto draft=ph;
  draft.evolve.recovery=0;
  draft.rows[0].volume=EMPTY_VALUE_16;
  REQUIRE(chipnomadQueueRhythmPreview(s.get(),0,draft,p.grooveSettings));
  ticks(48);
  CHECK(gain()==1);
  ticks(48);
  CHECK(gain()==doctest::Approx(.10));
  ph.evolve.recovery=0;
  REQUIRE(chipnomadQueueProjectRefresh(s.get()));
  ticks(96);
  CHECK(gain()==1);
}

TEST_CASE_FIXTURE(EvolveRig,"Evolve four bars pause and resume across a different phrase and track") {
  for (int id:{0,1}) {
    hit(id,0);
    p.phrases[id].evolve.duration=2;
    p.phrases[id].evolve.recovery=3;
  }
  for (int i=0;i<4;i++) {
    p.chains[0].rows[i].phrase=i==2 ? 1:0;
    p.chains[1].rows[i].phrase=i==3 ? 0:1;
  }
  begin(); ticks(1);
  CHECK(gain()==1);
  CHECK(read().percent==0);
  ticks(96);
  CHECK(read().percent==25);
  CHECK(gain()<1);
  ticks(96);
  CHECK(read().phrasePlusOne==2);
  CHECK(read().percent==0);
  ticks(96);
  CHECK(read().phrasePlusOne==1);
  CHECK(read().percent==50);
  CHECK(read(1).percent==0);
  CHECK(gain()<gain(1));
  ticks(96);
  CHECK(read().percent==75);
  ticks(96);
  CHECK(read().percent==100);
  auto& ph=p.phrases[0];
  ph.evolve.bypass=1;
  REQUIRE(chipnomadQueueProjectRefresh(s.get()));
  ticks(96*2);
  CHECK(read().returning);
  CHECK(read().percent==75);
  CHECK(gain()==1);
  chipnomadQueuePlaybackStop(s.get());
  REQUIRE(chipnomadQueuePlaybackStartSong(s.get(),0,0,1));
  ticks(1);
  CHECK(read().percent==0);
}

TEST_CASE_FIXTURE(EvolveRig,"Evolve leaves inherited and protected hits, OFF and Age history untouched") {
  for (int i=0;i<4;i++) hit(0,i,i!=2);
  auto& ph=p.phrases[0];
  ph.rows[1].volume=EMPTY_VALUE_16;
  p.instruments[0].chip.sample.age.amount=100;
  EvolveRig reference;
  reference.p.phrases[0]=ph;
  reference.p.phrases[0].evolve={};
  reference.p.instruments[0].chip.sample.age.amount=100;
  begin(); reference.begin();
  ticks(97); reference.ticks(97);
  CHECK(gain()<1);
  for (int i=1;i<=3;i++) {
    ticks(6); reference.ticks(6);
    CHECK(s->playbackState.tracks[0].note.volume==100);
    CHECK(s->sampleVoices[0][0]->ageAtAttack()==reference.s->sampleVoices[0][0]->ageAtAttack());
    if (i<3) CHECK(gain()==1);
  }
  CHECK(ph.rows[0].volume==100);
  CHECK(ph.rows[1].volume==EMPTY_VALUE_16);
  auto row=ph.rows[0];
  REQUIRE(evolveEligible(p,row));
  row.note=NOTE_OFF;
  CHECK_FALSE(evolveEligible(p,row));
  row=ph.rows[0]; row.fx[0]={fxPRO,100};
  CHECK_FALSE(evolveEligible(p,row));
  p.instruments[0].chip.sample.loopMode=1;
  CHECK_FALSE(evolveEligible(p,ph.rows[0]));
}

TEST_CASE("Evolve renders reproducible changes, bypass and exact recovery through Cycle") {
  auto render=[](bool active,bool bypass,int block) {
    EvolveRig x;
    x.hit(0,0,active);
    auto& ph=x.p.phrases[0];
    ph.cycle=4; ph.continueCycle=true;
    ph.evolve.bypass=bypass; ph.evolve.recovery=1;
    x.begin();
    return x.ticks(200,block);
  };
  auto dry=render(false,false,250);
  CHECK(dry==render(true,true,250));
  auto wet=render(true,false,250);
  CHECK(std::equal(dry.begin(),dry.begin()+1000,wet.begin()));
  CHECK(wet!=dry);
  auto other=render(true,false,117);
  float error=0;
  for (size_t i=0;i<wet.size();++i) error=std::max(error,std::abs(wet[i]-other[i]));
  CHECK(error<.00001f);
  auto peak=[](const std::vector<float>& audio,int tick) {
    auto start=audio.begin()+tick*500;
    return *std::max_element(start,start+1000);
  };
  CHECK(peak(wet,96)<.8f*peak(dry,96));
  CHECK(peak(wet,192)==doctest::Approx(peak(dry,192)).epsilon(.001));
}

TEST_CASE_FIXTURE(EvolveRig,"Evolve CCT 20 round-trips masks, optional Drift and downgrade") {
  auto& ph=p.phrases[0];
  ph.length=128; ph.cycle=128;
  hit(0,0); hit(0,127);
  auto& e=ph.evolve;
  e.duration=8; e.recovery=9; e.seed=65535;
  EvolveRig other;
  const char* file="build/tests/evolve.cct";
  REQUIRE(projectSave(&p,file)==0);
  REQUIRE(projectLoad(&other.p,file)==0);
  auto& r=other.p.phrases[0].evolve;
  CHECK(r.selected(127)); CHECK(r.selected(0)); CHECK_FALSE(r.selected(32));
  CHECK(r.duration==8); CHECK(r.recovery==9);
  CHECK(r.seed==65535); CHECK(r.velocity==70);
  std::ifstream in(file);
  std::string text(std::istreambuf_iterator<char>(in),{});
  in.close();
  CHECK(text.find("Module 20.0")!=std::string::npos);
  const auto pos=text.find("## AMBR evolve ");
  REQUIRE(pos!=std::string::npos);
  auto end=text.find('\n',pos);
  for (auto bad:{"","## AMBR evolve 0 101 8 9 2 1 0 0 0","## AMBR evolve 1 20 2 1 1 1 0 0 1",
                 "## AMBR evolve 0 30 9 2 2 1 0 0 0","## AMBR evolve 0 5 0 0 2 0 0 0 0"}) {
    std::ofstream(file)<<std::string(text).replace(pos,end-pos,bad);
    CHECK(projectLoad(&other.p,file)!=0);
  }
  p.grooveSettings.drift[0]={5,1,30};
  p.grooveSettings.links[1]={1,50};
  REQUIRE(projectSave(&p,file)==0);
  REQUIRE(projectLoad(&other.p,file)==0);
  CHECK(other.p.grooveSettings.links[1].percent==50);
  CHECK(r.selected(127));
  e={};
  REQUIRE(projectSave(&p,file)==0);
  REQUIRE(projectLoad(&other.p,file)==0);
  CHECK_FALSE(r.any());
  std::ifstream legacy(file);
  std::string header;
  std::getline(legacy,header);
  CHECK(header.find("Module 18.0")!=std::string::npos);
  legacy.close(); std::remove(file);
}
}

namespace {
TEST_CASE_FIXTURE(EvolveRig,"Evolve live draft bypass and cancel do not edit the source or restart the clock") {
  hit(0,0,false);
  auto draft=p.phrases[0];
  draft.evolve.velocity=80; draft.evolve.select(0,true);
  begin();
  ticks(1);
  REQUIRE(chipnomadQueueRhythmPreview(s.get(),0,draft,p.grooveSettings));
  ticks(96);
  CHECK(read().percent==99);
  CHECK(gain()<.6f);
  CHECK(p.phrases[0].evolve.velocity==0);
  draft.evolve.bypass=1;
  REQUIRE(chipnomadQueueRhythmPreview(s.get(),0,draft,p.grooveSettings));
  ticks(96);
  CHECK(read().percent==100);
  CHECK(gain()==1);
  draft.evolve.bypass=0; draft.evolve.velocity=30;
  REQUIRE(chipnomadQueueRhythmPreview(s.get(),0,draft,p.grooveSettings));
  ticks(96);
  CHECK(gain()==doctest::Approx(.63));
  REQUIRE(chipnomadQueueProjectRefresh(s.get()));
  ticks(96);
  CHECK(gain()==1);
  CHECK(!read().phrasePlusOne);
  CHECK(!p.phrases[0].evolve.velocity);
}

TEST_CASE_FIXTURE(EvolveRig,"Evolve identical WAV stems retain selection and per-phrase progress") {
  p.tracksCount=2;
  hit(0,0);
  for (int t=0;t<2;t++) {
    p.chains[t].rows[0].phrase=0;
    p.chains[t].rows[1].phrase=0;
  }
  ExporterWAV exportWav("build/tests/evolve-stem",&p,0,48000,16,1.f,true);
  int guard=0;
  while (exportWav.next()!=-1) REQUIRE(++guard<100);
  REQUIRE(exportWav.finish()==0);
  std::vector<int16_t> reference;
  for (int t=0;t<2;++t) {
    char path[80];
    snprintf(path,sizeof(path),"build/tests/evolve-stem-%02d.wav",t+1);
    InstrumentSample wav{};
    char error[128]{};
    REQUIRE(sampleLoadWav16(path,&wav,error,sizeof(error))==0);
    std::remove(path);
    std::unique_ptr<int16_t,decltype(&std::free)> pcm(wav.data,std::free);
    std::vector<int16_t> track(wav.data,wav.data+wav.channels*wav.frameCount);
    REQUIRE(wav.frameCount>145000);
    const auto mid=track.begin()+144000*wav.channels;
    int first=*std::max_element(track.begin(),mid);
    int second=*std::max_element(mid,track.end());
    CHECK(first>0);
    CHECK(second>0);
    CHECK(second<first*.8);
    if (!t) reference=track; else CHECK(track==reference);
  }
}
}

namespace {
// Use short isolated constant PCM buffers to measure the actual onset frame,
// independently of the sequencer cursor, UI progress and sample voice state.
std::vector<int> evolveOnsets(const std::vector<float>& audio,float threshold=.00125f) {
  std::vector<int> hits;
  for (int i=0;i<int(audio.size()/2);++i)
    if (audio[2*i]>threshold && (hits.empty() || i-hits.back()>96)) hits.push_back(i);
  return hits;
}

TEST_CASE("Evolve Timing moves individual attacks in both directions and protects the grid") {
  auto render=[](int ms,int block,bool bypass=false,int timing=0,int swing=0) {
    EvolveRig x;
    x.p.instruments[0].chip.sample.frameCount=32;
    x.hit(0,0); x.hit(0,1); x.hit(0,2,false);
    auto& ph=x.p.phrases[0];
    ph.evolve.velocity=0; ph.evolve.timing=ms; ph.evolve.bypass=bypass;
    x.p.grooveSettings.global=swing;
    for (int i=0;i<3;i++) ph.rows[i].timing=timing;
    x.begin();
    return evolveOnsets(x.ticks(125,block));
  };
  for (int micro:{-3,-1,0,1,2}) for (int swing:{0,60}) {
    CAPTURE(micro); CAPTURE(swing);
    const auto fixed=render(0,250,false,micro,swing);
    REQUIRE(fixed.size()==6);
    CHECK(render(30,117,true,micro,swing)==fixed);
    for (int ms:{1,8,18,30}) {
      CAPTURE(ms);
      const auto hits=render(ms,117,false,micro,swing);
      REQUIRE(hits.size()==fixed.size());
      CHECK(hits==render(ms,250,false,micro,swing));
      CHECK(hits[0]>=fixed[0]);
      CHECK(hits[1]<=fixed[1]);
      CHECK(hits[2]==fixed[2]);
      CHECK(hits[5]==fixed[5]);
      if (micro>=0) CHECK(hits[3]==fixed[3]+8*ms);
      else CHECK(hits[3]>fixed[3]);
      CHECK(hits[4]==fixed[4]-8*ms);
    }
  }
}

TEST_CASE_FIXTURE(EvolveRig,"Evolve Timing returns to zero and rotates without changing saved microtiming") {
  p.instruments[0].chip.sample.frameCount=32;
  hit(0,0); hit(0,4);
  auto& ph=p.phrases[0];
  ph.evolve.timing=20; ph.evolve.recovery=1; ph.evolve.velocity=0;
  begin();
  const auto hits=evolveOnsets(ticks(312,149));
  REQUIRE(hits.size()==7);
  CHECK(hits[2]-hits[0]==24000+160);
  CHECK(hits[4]-hits[0]==48000);
  CHECK(hits[6]-hits[0]==72000-160);
  CHECK(ph.rows[0].timing==0);
  CHECK(ph.rows[4].timing==0);
  CHECK(gain()==1.f);
}

TEST_CASE("Evolve Timing handles opposing adjacent hits, Cycle, Free and directed Drift") {
  auto render=[](int block,DriftSettings d,int ms,int gap) {
    EvolveRig x;
    auto& ph=x.p.phrases[0];
    x.p.instruments[0].chip.sample.frameCount=16;
    x.hit(0,0); x.hit(0,1); x.hit(0,2,false);
    ph.cycle=5; ph.continueCycle=true;
    ph.evolve.timing=ms; ph.evolve.velocity=0;
    ph.rows[0].timing=3;
    ph.rows[1].timing=gap-3;
    x.p.grooveSettings.drift[0]=d;
    x.begin();
    return evolveOnsets(x.ticks(224,block));
  };
  for (auto drift:{DriftSettings{},DriftSettings{12,0,35},
       DriftSettings{17,1,0,DriftSettings::Behind,0,DriftSettings::Hold},
       DriftSettings{14,1,0,DriftSettings::Ahead,0,DriftSettings::Hold}}) {
    CAPTURE(int(drift.direction)); CAPTURE(drift.amount);
    for (int gap:{1,2,4,6}) {
      CAPTURE(gap);
      const auto dry=render(250,drift,0,gap);
      const auto wet=render(117,drift,30,gap);
      REQUIRE(dry.size()==24);
      REQUIRE(wet.size()==dry.size());
      CHECK(wet==render(250,drift,30,gap));
      for (size_t i=2;i<wet.size();i+=3) CHECK(wet[i]==dry[i]);
      if (gap>=4) {
        CHECK(wet[12]>dry[12]);
        CHECK(wet[13]<dry[13]);
      }
    }
  }
}

TEST_CASE_FIXTURE(EvolveRig,"Evolve Timing CCT 21 supports mixed phrases, rejects invalid timing and downgrades") {
  hit(0,0); hit(1,2);
  auto& e=p.phrases[1].evolve;
  e.velocity=0; e.timing=30;
  const char* path="build/tests/evolve21.cct";
  REQUIRE(projectSave(&p,path)==0);
  EvolveRig other;
  REQUIRE(projectLoad(&other.p,path)==0);
  auto& r=other.p.phrases[1].evolve;
  CHECK(r.velocity==0);
  CHECK(r.timing==30);
  CHECK(r.selected(2));
  CHECK(other.p.phrases[0].evolve.timing==0);
  CHECK(other.p.phrases[0].evolve.velocity==70);
  std::ifstream in(path);
  const std::string text(std::istreambuf_iterator<char>(in),{});
  in.close();
  REQUIRE(text.find("Module 21.0")!=std::string::npos);
  const auto pos=text.find("## AMBR evolve 1 ");
  REQUIRE(pos!=std::string::npos);
  const auto end=text.find('\n',pos);
  for (auto bad:{""," 0"," 31"," -1"," 0100"," 4 extra"}) {
    std::ofstream(path)<<std::string(text).replace(end-3,3,bad);
    CHECK(projectLoad(&other.p,path)!=0);
  }
  e.velocity=45;
  REQUIRE(projectSave(&p,path)==0);
  REQUIRE(projectLoad(&other.p,path)==0);
  CHECK(r.velocity==45);
  CHECK(r.timing==30);
  e.timing=0;
  REQUIRE(projectSave(&p,path)==0);
  REQUIRE(projectLoad(&other.p,path)==0);
  CHECK(r.timing==0);
  std::ifstream legacy(path);
  std::string header;
  std::getline(legacy,header);
  CHECK(header.find("Module 20.0")!=std::string::npos);
  legacy.close(); std::remove(path);
}
}

namespace {
TEST_CASE_FIXTURE(EvolveRig,"Evolve Timing live preview, bypass, cancel and velocity share one clock") {
  p.instruments[0].chip.sample.frameCount=32;
  hit(0,0,false); hit(0,4,false);
  auto draft=p.phrases[0];
  auto& e=draft.evolve;
  e.select(0,true); e.select(4,true); e.timing=20;
  begin();
  const auto initial=evolveOnsets(ticks(96));
  REQUIRE(initial.size()==2);
  auto audition=[&]() {
    REQUIRE(chipnomadQueueRhythmPreview(s.get(),0,draft,p.grooveSettings));
    return evolveOnsets(ticks(96,117));
  };
  audition();
  CHECK(read().percent>=98);
  auto shifted=audition();
  REQUIRE(shifted.size()==2);
  CHECK(shifted[0]==initial[0]+160);
  CHECK(shifted[1]==initial[1]-160);
  CHECK(gain()==1);
  e.bypass=1;
  CHECK(audition()==initial);
  e.bypass=0;
  e.velocity=50;
  REQUIRE(chipnomadQueueRhythmPreview(s.get(),0,draft,p.grooveSettings));
  const auto first=evolveOnsets(ticks(12,117));
  REQUIRE(first.size()==1);
  // The quieter transient can cross the fixed detection threshold one frame later.
  CHECK(std::abs(first[0]-shifted[0])<=1);
  CHECK(gain()==doctest::Approx(.35));
  ticks(84);
  REQUIRE(chipnomadQueueProjectRefresh(s.get()));
  CHECK(evolveOnsets(ticks(96))==initial);
  CHECK(!p.phrases[0].evolve.enabled());
  CHECK(gain()==1);
}

TEST_CASE("Evolve Timing and Activity WAV and stem onsets agree with live playback at non-integral tick sizes") {
  for (int rate:{44100,48000}) for (int mode:{0,1,2,3,4,5,6}) {
    EvolveRig x;
    x.p.tracksCount=1;
    x.p.tickRate=48; // 120 BPM
    x.p.grooveSettings.global=60;
    x.p.instruments[0].chip.sample.frameCount=32;
    auto& ph=x.p.phrases[0];
    ph.length=32;
    ph.cycle=16;
    // Leave space at both export boundaries for a full half-beat shift.
    if (mode>=5) {
      for (int i:{4,12}) x.hit(0,i);
    } else for (int i=0;i<32;++i) x.hit(0,i);
    ph.evolve.velocity=mode>=2 ? 75:0;
    ph.evolve.timing=14;
    ph.evolve.activity=mode ? 75:0;
    ph.evolve.activityMode=mode>=2;
    if (mode>=3) {
      ph.evolve.recovery=1;
      ph.evolve.frozen=1;
      ph.evolve.frozenTick=96;
      if (mode>=5) {
        auto& e=ph.evolve;
        e.velocity=e.activity=e.activityMode=0;
        e.timingMode=EvolveSettings::Together;
        e.timingDirection=mode==5 ? EvolveSettings::Ahead:EvolveSettings::Behind;
        e.timing=5; e.timingBeats=1;
      }
      if (mode==4) {
        REQUIRE(renderFrozenPhrase(x.p,0,ph.evolve,x.p.phrases[2]));
        x.p.chains[0].rows[0].phrase=2;
      }
    }
    chipnomadInitChips(x.s.get(),rate,nullptr);
    REQUIRE(chipnomadQueuePlaybackStartSong(x.s.get(),0,0,0));
    std::vector<int> reference;
    float buffer[514];
    for (int pos=0;pos<rate*5;pos+=257) {
      const int n=chipnomadRender(x.s.get(),buffer,257);
      for (int i=0;i<n;++i)
        if (buffer[2*i]>.00125f && (reference.empty() || pos+i-reference.back()>rate/25))
          reference.push_back(pos+i);
      if (n<257) break;
    }
    if (mode>=5) {
      REQUIRE(reference.size()==4);
      for (int k=0;k<4;++k)
        CHECK(std::abs(reference[k]-(k*rate+rate*(mode==5 ? 1:3)/4))<=2);
    } else if (!mode) {
      REQUIRE(reference.size()==32);
      CHECK(std::abs(reference[16]-reference[0]-rate*2-int(std::lround(.014*rate)))<=1);
    } else {
      REQUIRE(reference.size()<32);
      if (mode>=3) CHECK(reference.size()==8);
      CHECK(std::count_if(reference.begin(),reference.end(),[&](int i){ return i>=rate*2; })==4);
    }
    for (bool stems:{false,true}) {
      const char* base=stems ? "build/tests/timing-stem":"build/tests/timing.wav";
      const char* path=stems ? "build/tests/timing-stem-01.wav":base;
      ExporterWAV out(base,&x.p,0,rate,16,1.f,stems);
      int guard=0;
      while (out.next()!=-1) REQUIRE(++guard<12);
      REQUIRE(out.finish()==0);
      InstrumentSample wav{};
      char error[128]{};
      REQUIRE(sampleLoadWav16(path,&wav,error,sizeof(error))==0);
      std::remove(path);
      std::unique_ptr<int16_t,decltype(&std::free)> pcm(wav.data,std::free);
      std::vector<int> hits;
      for (unsigned j=0;j<wav.frameCount;++j)
        if (pcm.get()[2*j]>40 && (hits.empty() || int(j)>hits.back()+rate/25)) hits.push_back(j);
      REQUIRE(hits.size()==reference.size());
      for (size_t j=0;j<hits.size();++j) CHECK(std::abs(reference[j]-hits[j])<=1);
    }
  }
}

TEST_CASE("Evolve Timing on a Drift leader stays local to that phrase") {
  auto follower=[](DriftSettings d,int ms) {
    EvolveRig x;
    x.p.tracksCount=2;
    x.p.instruments[0].chip.sample.frameCount=32;
    x.p.trackVolume[0]=0;
    x.p.grooveSettings.drift[0]=d;
    x.p.grooveSettings.links[1]={1,100};
    for (int i=0;i<16;++i) { x.hit(0,i); x.hit(1,i,false); }
    x.p.phrases[0].evolve.timing=ms;
    x.begin();
    return evolveOnsets(x.ticks(253,117));
  };
  for (auto drift:{DriftSettings{12,0,40},DriftSettings{75,1,0,DriftSettings::Ahead,0,DriftSettings::Bounce}}) {
    const auto reference=follower(drift,0);
    REQUIRE(reference.size()>38);
    CHECK(follower(drift,24)==reference);
  }
}
}

namespace {
TEST_CASE_FIXTURE(EvolveRig,"Evolve Activity rests weak hits first and retraces the same decisions on recovery") {
  auto& ph=p.phrases[0];
  for (int i=0;i<16;i+=2) hit(0,i);
  auto& e=ph.evolve;
  e.velocity=0; e.activity=75; e.duration=3; e.recovery=4;
  EvolveGroup group;
  group.prepare(p,0);
  REQUIRE(group.count==8);
  const auto up=evolveRise(e);
  auto playing=[&](unsigned tick) {
    std::vector<int> rows;
    for (int i=0;i<16;i+=2) if (!group.rests(e,i,tick)) rows.push_back(i);
    return rows;
  };
  CHECK(playing(0).size()==8);
  CHECK(playing(up/2).size()==5);
  CHECK(playing(up)==std::vector<int>{0,8});
  CHECK(playing(2*up).size()==8);
  for (unsigned i=0;i<=up;++i) {
    CHECK(playing(i)==playing(2*up-i));
    CHECK(playing(i)==playing(i+2*up));
  }
  e.velocity=70; e.timing=30;
  CHECK(playing(up)==std::vector<int>{0,8});
  e.activity=100;
  CHECK(playing(up)==std::vector<int>{0});
  ph.rows[0].volume=1;
  ph.rows[10].volume=127;
  group.prepare(p,0);
  CHECK(playing(up)==std::vector<int>{10});
  e.activity=13;
  CHECK(group.rests(e,0,up));
  CHECK(playing(up).size()==7);
  e.bypass=1;
  CHECK(playing(up).size()==8);
  e.bypass=0;
  e.activity=0;
  CHECK(playing(up).size()==8);
}

TEST_CASE_FIXTURE(EvolveRig,"Evolve Activity protects one accessible source even at 128 steps and under Cycle") {
  auto& ph=p.phrases[0];
  ph.length=128;
  for (int i=0;i<128;i++) hit(0,i);
  ph.rows[127].volume=127;
  ph.evolve.activity=100;
  EvolveGroup group;
  group.prepare(p,0);
  REQUIRE(group.count==128);
  for (int i=0;i<128;i++) CHECK(group.rests(ph.evolve,i,96)==(i!=127));
  ph.cycle=5;
  ph.rows[1].fx[0]={fxPRO,100};
  ph.rows[2].volume=EMPTY_VALUE_16;
  ph.rows[3].note=NOTE_OFF;
  ph.evolve.select(4,false);
  group.prepare(p,0);
  REQUIRE(group.count==1);
  for (int i=0;i<128;i++) CHECK_FALSE(group.rests(ph.evolve,i,96));
  for (int n=1;n<=128;++n) {
    int prior=0;
    for (int amount=0;amount<=100;amount++) {
      const auto count=evolveRestCount(n,amount);
      REQUIRE(count>=prior);
      REQUIRE(count<n);
      prior=count;
    }
  }
}

TEST_CASE_FIXTURE(EvolveRig,"Evolve Activity renders two of eight hits at 75 percent, bypasses live and restores the original") {
  p.instruments[0].chip.sample.frameCount=32;
  for (int i=0;i<16;i+=2) hit(0,i,false);
  auto draft=p.phrases[0];
  auto& e=draft.evolve;
  for (int i=0;i<16;i+=2) e.select(i,true);
  e.activity=75;
  begin();
  const auto dry=evolveOnsets(ticks(96));
  REQUIRE(dry.size()==8);
  auto preview=[&]{
    REQUIRE(chipnomadQueueRhythmPreview(s.get(),0,draft,p.grooveSettings));
    return evolveOnsets(ticks(96,117));
  };
  preview();
  CHECK(preview()==std::vector<int>{dry[0],dry[4]});
  CHECK(read().percent==100);
  e.bypass=1;
  CHECK(preview()==dry);
  e.bypass=0;
  e.activity=100;
  CHECK(preview()==std::vector<int>{dry[0]});
  REQUIRE(chipnomadQueueProjectRefresh(s.get()));
  CHECK(evolveOnsets(ticks(96))==dry);
  CHECK_FALSE(p.phrases[0].evolve.enabled());
}

TEST_CASE("Evolve Activity rests preserve a long voice and give Age the same rest as an empty row") {
  auto render=[](bool activity) {
    EvolveRig x;
    auto& a=x.p.instruments[0].chip.sample;
    a.age={100,0,0};
    a.frameCount=12000;
    free(a.data);
    a.data=static_cast<int16_t*>(malloc(a.frameCount*sizeof(int16_t)));
    REQUIRE(a.data);
    std::fill_n(a.data,a.frameCount,4096);
    x.hit(0,0,false); x.hit(0,2,false); x.hit(0,8,false);
    auto& ph=x.p.phrases[0];
    x.begin();
    x.ticks(96);
    auto next=ph;
    if (activity) {
      next.evolve.activity=100;
      next.evolve.select(0,true);
      next.evolve.select(2,true);
    } else next.rows[2]=ph.rows[3];
    REQUIRE(chipnomadQueueRhythmPreview(x.s.get(),0,next,x.p.grooveSettings));
    x.ticks(96);
    // Compare the second lap after reaching peak. Reset Age on both paths
    // to isolate the same history even when the first lap sounded different.
    auto& inst=x.p.instruments[0];
    ++inst.ageFreeze.reset;
    ph=next;
    REQUIRE(chipnomadQueueProjectRefresh(x.s.get()));
    auto sound=x.ticks(30);
    CHECK(x.s->playbackState.tracks[0].liveStep==0);
    CHECK(std::abs(sound[2*5000])>.001f);
    x.ticks(19);
    const auto wear=x.s->sampleVoices[0][0]->ageAtAttack();
    CHECK(wear==doctest::Approx((1.-std::exp(-.52*100*100/(127.*127.)))*std::exp2(-.5)));
    return sound;
  };
  const auto reference=render(false), active=render(true);
  REQUIRE(reference.size()==active.size());
  for (int i=2*2000;i<int(reference.size());i++) REQUIRE(reference[i]==active[i]);
}

TEST_CASE_FIXTURE(EvolveRig,"Evolve Activity protects inherited sources, FX, unselected hits and Note Off") {
  for (int row:{0,2,4,6,8,10,12}) hit(0,row,row!=10);
  auto& ph=p.phrases[0];
  ph.evolve.velocity=0; ph.evolve.activity=100;
  ph.rows[2].volume=60;
  ph.rows[4].volume=EMPTY_VALUE_16;
  ph.rows[6].fx[0]={fxPRO,100};
  ph.rows[12].note=NOTE_OFF;
  begin();
  ticks(97);
  auto& t=s->playbackState.tracks[0];
  CHECK(t.liveStep==0);
  ticks(12); CHECK(t.liveStep==2);
  ticks(12); CHECK(t.liveStep==4); CHECK(t.note.volume==60);
  ticks(12); CHECK(t.liveStep==6);
  ticks(12); CHECK(t.liveStep==6);
  ticks(12); CHECK(t.liveStep==10);
  // The one-tick release flag is consumed by applyVoiceEvents. Check the lasting result.
  REQUIRE(t.note.pitchBase!=EMPTY_VALUE_8);
  ticks(12); CHECK(t.note.pitchBase==EMPTY_VALUE_8);
}
}

namespace {
TEST_CASE_FIXTURE(EvolveRig,"Evolve Activity CCT 22 keeps activity-only and mixed phrases, rejects bad data and downgrades") {
  const char* path="build/tests/activity22.cct";
  hit(0,0); hit(0,6); hit(1,1); hit(1,10);
  auto& e=p.phrases[1].evolve;
  e.velocity=0; e.activity=75; e.duration=3; e.recovery=4;
  REQUIRE(projectSave(&p,path)==0);
  EvolveRig other;
  REQUIRE(projectLoad(&other.p,path)==0);
  auto& loaded=other.p.phrases[1].evolve;
  CHECK(loaded.activity==75);
  CHECK(loaded.velocity==0);
  CHECK(loaded.timing==0);
  CHECK(loaded.duration==3);
  CHECK(loaded.recovery==4);
  CHECK(loaded.selected(1)); CHECK(loaded.selected(10)); CHECK_FALSE(loaded.selected(4));
  CHECK(other.p.phrases[0].evolve.activity==0);
  std::ifstream in(path);
  const std::string text(std::istreambuf_iterator<char>(in),{});
  in.close();
  REQUIRE(text.find("Module 22.0")!=std::string::npos);
  const auto pos=text.find("## AMBR evolve 1 ");
  REQUIRE(pos!=std::string::npos);
  const auto end=text.find('\n',pos);
  for (auto bad:{""," 0"," 0 0"," 31 50"," 0 101"," 0 -1"," 0 0100"," 4 8 extra"}) {
    std::ofstream(path)<<std::string(text).replace(end-5,5,bad);
    CHECK(projectLoad(&other.p,path)!=0);
  }
  e.velocity=22; e.timing=18;
  p.phrases[0].evolve.timing=30;
  REQUIRE(projectSave(&p,path)==0);
  REQUIRE(projectLoad(&other.p,path)==0);
  CHECK(loaded.velocity==22); CHECK(loaded.timing==18); CHECK(loaded.activity==75);
  e.activity=0; e.timing=0;
  REQUIRE(projectSave(&p,path)==0);
  REQUIRE(projectLoad(&other.p,path)==0);
  CHECK(loaded.activity==0);
  CHECK(other.p.phrases[0].evolve.timing==30);
  std::ifstream legacy(path);
  std::string header;
  std::getline(legacy,header);
  CHECK(header.find("Module 21.0")!=std::string::npos);
  legacy.close(); std::remove(path);
}

TEST_CASE("Evolve Activity plays the same survivors with Timing, Velocity, Swing, Cycle, chops and Drift") {
  auto render=[](int block,DriftSettings d,int velocity,int timing) {
    EvolveRig x;
    auto& a=x.p.instruments[0].chip.sample;
    a.frameCount=128;
    a.slice=sampleEncodeSlice(sliceModeEqual,4);
    x.hit(0,0); x.hit(0,2); x.hit(0,3,false);
    auto& ph=x.p.phrases[0];
    ph.cycle=4; ph.continueCycle=true;
    ph.evolve.velocity=velocity; ph.evolve.timing=timing; ph.evolve.activity=100;
    ph.rows[0].note=49; ph.rows[2].note=50;
    ph.rows[2].timing=-2;
    x.p.grooveSettings.global=57;
    x.p.grooveSettings.drift[0]=d;
    x.begin();
    x.ticks(101,block);
    return evolveOnsets(x.ticks(96,block));
  };
  for (auto drift:{DriftSettings{},DriftSettings{12,0,35},
       DriftSettings{17,1,0,DriftSettings::Behind,0,DriftSettings::Hold},
       DriftSettings{14,1,0,DriftSettings::Ahead,0,DriftSettings::Hold}}) {
    CAPTURE(int(drift.direction)); CAPTURE(drift.amount);
    const auto fixed=render(250,drift,0,0);
    REQUIRE(fixed.size()==8);
    const auto moving=render(117,drift,25,30);
    REQUIRE(moving.size()==8);
    CHECK(moving==render(250,drift,25,30));
    for (int i=0;i<8;i+=2) CHECK(moving[i]==fixed[i]);
  }
}

TEST_CASE_FIXTURE(EvolveRig,"Evolve Activity does not replay a resting early attack across a Chain boundary") {
  p.instruments[0].chip.sample.frameCount=32;
  hit(0,0); hit(0,8);
  p.phrases[0].rows[0].volume=60;
  p.phrases[0].rows[0].timing=-2;
  p.phrases[0].evolve.velocity=0;
  p.phrases[0].evolve.activity=100;
  p.chains[0].rows[1].phrase=0;
  begin();
  ticks(96);
  const auto hits=evolveOnsets(ticks(96));
  REQUIRE(hits.size()==1);
  CHECK(hits[0]>=48*250);
  CHECK(hits[0]<49*250);
  CHECK(s->playbackState.tracks[0].liveStep==8);
}
}

namespace {
TEST_CASE_FIXTURE(EvolveRig,"Evolve Activity uses stored volumes even when the louder hit is temporarily softer") {
  hit(0,0); hit(0,4);
  auto& ph=p.phrases[0];
  ph.rows[4].volume=60;
  ph.evolve.velocity=75;
  ph.evolve.activity=50;
  EvolveGroup group;
  group.prepare(p,0);
  REQUIRE(evolveMultiplier(ph.evolve,group,0,96)*100<evolveMultiplier(ph.evolve,group,4,96)*60);
  CHECK_FALSE(group.rests(ph.evolve,0,96));
  CHECK(group.rests(ph.evolve,4,96));
  begin();
  ticks(97);
  CHECK(gain()==doctest::Approx(.1));
  ticks(24);
  CHECK(s->playbackState.tracks[0].liveStep==0);
  ph.rows[4].volume=120;
  REQUIRE(chipnomadQueueProjectRefresh(s.get()));
  ticks(96);
  CHECK(s->playbackState.tracks[0].liveStep==4);
  CHECK(s->playbackState.tracks[0].note.volume==120);
}
}

namespace {
TEST_CASE_FIXTURE(EvolveRig,"Evolve Activity starts fresh after a natural song end") {
  p.tracksCount=1;
  hit(0,0); hit(0,8);
  auto& ph=p.phrases[0];
  ph.rows[0].volume=60;
  ph.evolve.velocity=0;
  ph.evolve.activity=100;
  chipnomadInitChips(s.get(),8000,nullptr);
  for (int pass=0;pass<2;++pass) {
    CAPTURE(pass);
    REQUIRE(chipnomadQueuePlaybackStartSong(s.get(),0,0,0));
    const auto onsets=evolveOnsets(ticks(96));
    REQUIRE(!onsets.empty());
    CHECK(onsets.front()<250);
    float buffer[500];
    chipnomadRender(s.get(),buffer,250);
    REQUIRE(!playbackTransportIsPlaying(&s->playbackState));
  }
}

TEST_CASE_FIXTURE(EvolveRig,"Evolve Follow Velocity chooses the peak winner, then reverses after recovery") {
  hit(0,0); hit(0,8);
  auto& ph=p.phrases[0];
  ph.rows[8].volume=60;
  auto& e=ph.evolve;
  e.activity=50; e.velocity=75; e.recovery=1;
  EvolveGroup group;
  group.prepare(p,0);
  CHECK_FALSE(group.rests(e,0,96));
  CHECK(group.rests(e,8,96));
  e.activityMode=1;
  for (unsigned i=0;i<4;i++) {
    const unsigned start=i*192;
    const int rest=i%2 ? 8:0, keep=8-rest;
    for (unsigned j=0;j<=96;++j) {
      CHECK(group.rests(e,rest,start+j)==(j>=48));
      CHECK(group.rests(e,rest,start+192-j)==(j>=48));
      CHECK_FALSE(group.rests(e,keep,start+j));
      CHECK_FALSE(group.rests(e,keep,start+192-j));
    }
  }
  e.recovery=0;
  CHECK(group.rests(e,0,288));
  CHECK(group.rests(e,0,500000));
  e.bypass=1;
  CHECK_FALSE(group.rests(e,0,96));
  e.bypass=0;
  e.velocity=10;
  CHECK(group.rests(e,8,96));
  e.velocity=0;
  CHECK(group.rests(e,8,96));
  e.velocity=75;
  CHECK(group.rests(e,0,96));
  e.activityMode=0;
  CHECK(group.rests(e,8,96));
}

TEST_CASE_FIXTURE(EvolveRig,"Evolve Follow Velocity protects the strongest projected hits over a 128 step selection") {
  auto& ph=p.phrases[0];
  ph.length=128;
  for (int i=0;i<128;++i) {
    hit(0,i,i%5!=1);
    ph.rows[i].volume=1+(i*59)%127;
  }
  ph.rows[7].fx[0]={fxPAN,42};
  auto& e=ph.evolve;
  e.velocity=85; e.activityMode=1; e.recovery=2;
  EvolveGroup group;
  for (int cycle:{0,23,128}) {
    ph.cycle=cycle;
    group.prepare(p,0);
    REQUIRE(group.count>=2);
    for (unsigned lap=0;lap<4;lap++) for (int amount:{1,30,50,75,100}) {
      e.activity=amount;
      const unsigned peak=288*lap+96;
      for (unsigned offset:{0u,24u,48u,72u,96u}) {
        int resting=0;
        float low=128, high=0;
        for (int i=0;i<128;++i) {
          const bool rest=group.rests(e,i,peak-offset);
          CHECK(rest==group.rests(e,i,peak+offset*2));
          if (i%5==1 || i==7 || (cycle && i>=cycle)) {
            CHECK_FALSE(rest);
            continue;
          }
          const float target=ph.rows[i].volume*evolveMultiplier(e,group,i,peak);
          if (rest) { high=std::max(high,target); ++resting; }
          else low=std::min(low,target);
        }
        CHECK(high<=low);
        CHECK(resting==int(std::lround(evolveRestCount(group.count,amount)*(96-offset)/96.)));
      }
    }
  }
}

TEST_CASE_FIXTURE(EvolveRig,"Evolve Follow Velocity switches live without changing the saved phrase or resetting the clock") {
  p.instruments[0].chip.sample.frameCount=32;
  hit(0,0); hit(0,8);
  auto& ph=p.phrases[0];
  ph.rows[8].volume=60;
  auto& e=ph.evolve;
  e.activity=50; e.velocity=75;
  begin();
  ticks(96);
  // Original keeps the first attack at 10% gain. Measure it at the same
  // fraction of its envelope as the undamped attack in the bypassed pass.
  const float quietThreshold=.00125f*evolveFloor(e.velocity);
  auto listen=[&](bool follow,bool bypass) {
    auto draft=ph;
    draft.evolve.activityMode=follow;
    draft.evolve.bypass=bypass;
    REQUIRE(chipnomadQueueRhythmPreview(s.get(),0,draft,p.grooveSettings));
    auto attacks=evolveOnsets(ticks(96,117),follow || bypass ? .00125f:quietThreshold);
    CHECK(read().percent==100);
    CHECK_FALSE(e.activityMode);
    return attacks;
  };
  const auto dry=listen(true,true);
  REQUIRE(dry.size()==2);
  const auto original=listen(false,false);
  REQUIRE(original.size()==1);
  CHECK(std::abs(original[0]-dry[0])<=1);
  auto linked=listen(true,false);
  REQUIRE(linked.size()==1);
  CHECK(std::abs(linked[0]-dry[1])<=1);
  CHECK(s->playbackState.tracks[0].liveStep==8);
  CHECK(gain()==1.f);
  REQUIRE(chipnomadQueueProjectRefresh(s.get()));
  CHECK(evolveOnsets(ticks(96),quietThreshold)==original);
  CHECK(ph.rows[0].volume==100);
  CHECK(ph.rows[8].volume==60);
}

TEST_CASE_FIXTURE(EvolveRig,"Evolve CCT 23 keeps mixed Follow Velocity settings and falls back to CCT 22") {
  const char* path="build/tests/velocity23.cct";
  hit(0,0); hit(0,8); hit(1,0); hit(1,8);
  p.phrases[0].evolve.activity=25;
  auto& e=p.phrases[1].evolve;
  e.activity=50; e.activityMode=1; e.timing=12; e.recovery=2;
  REQUIRE(projectSave(&p,path)==0);
  EvolveRig other;
  REQUIRE(projectLoad(&other.p,path)==0);
  CHECK_FALSE(other.p.phrases[0].evolve.activityMode);
  auto& loaded=other.p.phrases[1].evolve;
  CHECK(loaded.followsVelocity());
  CHECK(loaded.activity==50);
  CHECK(loaded.timing==12);
  CHECK(loaded.recovery==2);
  CHECK(loaded.selected(8));
  std::ifstream in(path);
  const std::string text(std::istreambuf_iterator<char>(in),{});
  in.close();
  REQUIRE(text.find("Module 23.0")!=std::string::npos);
  const auto pos=text.find("## AMBR evolve 1 ");
  REQUIRE(pos!=std::string::npos);
  const auto end=text.find('\n',pos);
  REQUIRE(text.substr(end-8,8)==" 12 50 1");
  for (auto bad:{" 12 50"," 12 50 0"," 12 50 2"," 12 50 01"," 12 0 1"," 12 50 1 x"," 31 50 1"," 12 101 1"}) {
    std::ofstream(path)<<std::string(text).replace(end-8,8,bad);
    CHECK(projectLoad(&other.p,path)!=0);
  }
  e.activityMode=0;
  REQUIRE(projectSave(&p,path)==0);
  REQUIRE(projectLoad(&other.p,path)==0);
  CHECK_FALSE(loaded.activityMode);
  std::ifstream legacy(path);
  std::string header;
  std::getline(legacy,header);
  CHECK(header.find("Module 22.0")!=std::string::npos);
  legacy.close(); std::remove(path);
}
}

namespace {
TEST_CASE_FIXTURE(EvolveRig,"Evolve Freeze uses the exact tick, direction and cycle on every eligible row") {
  auto& ph=p.phrases[0];
  ph.length=128;
  for (int i=0;i<128;++i) hit(0,i,i%5!=1);
  ph.rows[12].fx[0]={fxPAN,42};
  auto& e=ph.evolve;
  e.activity=65; e.activityMode=1; e.velocity=80; e.timing=30;
  e.duration=3; e.recovery=4;
  EvolveGroup live,held;
  live.prepare(p,0); held.prepare(p,0);
  for (unsigned capture:{0u,1u,386u,768u,1150u,1536u,2671u,UINT32_MAX}) {
    auto freeze=e;
    freeze.frozen=1; freeze.frozenTick=capture;
    for (unsigned t:{0u,41u,768u,3072u,9876543u}) {
      bool a=false,b=false;
      CHECK(evolveCycle(freeze,t)==evolveCycle(e,capture));
      CHECK(evolveProgress(freeze,t,a)==evolveProgress(e,capture,b));
      CHECK(a==b);
      for (int i=0;i<128;++i) {
        CHECK(evolveMultiplier(freeze,held,i,t)==evolveMultiplier(e,live,i,capture));
        CHECK(evolveTimingMs(freeze,held,i,t)==evolveTimingMs(e,live,i,capture));
        CHECK(held.rests(freeze,i,t)==live.rests(e,i,capture));
      }
    }
  }
}

TEST_CASE_FIXTURE(EvolveRig,"Evolve Freeze holds Follow Velocity, survives transport restart and resumes from return") {
  p.instruments[0].chip.sample.frameCount=32;
  hit(0,0); hit(0,8);
  auto& ph=p.phrases[0];
  ph.rows[8].volume=60;
  auto& e=ph.evolve;
  e.velocity=75; e.activity=50; e.activityMode=1; e.recovery=1;
  begin(); ticks(121);
  const auto point=read();
  REQUIRE(point.ticks==120);
  REQUIRE(point.returning);
  REQUIRE(point.percent==75);
  auto draft=ph;
  draft.evolve.frozen=1; draft.evolve.frozenTick=point.ticks;
  REQUIRE(chipnomadQueueRhythmPreview(s.get(),0,draft,p.grooveSettings));
  ticks(71);
  for (int block:{250,117}) {
    const auto heard=evolveOnsets(ticks(96,block));
    REQUIRE(heard.size()==1);
    CHECK(heard[0]>=48*250);
    CHECK(heard[0]<49*250);
    CHECK(read().ticks==120);
    CHECK(read().returning);
    CHECK(read().percent==75);
  }
  CHECK_FALSE(e.frozen);
  draft.evolve.bypass=1;
  REQUIRE(chipnomadQueueRhythmPreview(s.get(),0,draft,p.grooveSettings));
  CHECK(evolveOnsets(ticks(96)).size()==2);
  CHECK(read().ticks==120);
  draft.evolve.bypass=0;
  ph=draft;
  REQUIRE(chipnomadQueueProjectRefresh(s.get()));
  ticks(96);
  CHECK(read().ticks==120);
  chipnomadQueuePlaybackStop(s.get());
  REQUIRE(chipnomadQueuePlaybackStartSong(s.get(),0,0,1));
  ticks(1);
  CHECK(read().ticks==120);
  CHECK(read().returning);
  draft.evolve.frozen=0; draft.evolve.frozenTick=0;
  REQUIRE(chipnomadQueueRhythmPreview(s.get(),0,draft,p.grooveSettings));
  ticks(1);
  CHECK(read().ticks==121);
  CHECK(read().returning);
  ph=draft;
  REQUIRE(chipnomadQueueProjectRefresh(s.get()));
  ticks(71);
  CHECK(read().ticks==192);
  CHECK(read().percent==0);
  CHECK_FALSE(read().returning);
  ticks(96);
  CHECK(read().percent==100);
  CHECK(read().ticks==288);
  CHECK(ph.rows[0].volume==100);
  CHECK(ph.rows[8].volume==60);
}

TEST_CASE("Evolve Freeze Unfreeze restores both clocks on Cancel and keeps audition time on Apply") {
  for (bool full:{false,true}) for (bool apply:{false,true}) {
    EvolveRig x;
    x.hit(0,0); x.hit(0,8); x.hit(1,0);
    auto& p=x.p;
    p.chains[0].rows[1].phrase=p.chains[1].rows[1].phrase=0;
    p.phrases[0].evolve.duration=2;
    x.begin(); x.ticks(121);
    auto draft=p.phrases[0];
    auto preview=[&] {
      return full ? chipnomadAuditionPhrase(x.s.get(),0,draft,&p.grooveSettings)
                  : chipnomadQueueRhythmPreview(x.s.get(),0,draft,p.grooveSettings);
    };
    for (int i=0;i<2;++i) {
      draft.evolve.frozen=1; draft.evolve.frozenTick=x.read(1).ticks;
      REQUIRE(preview());
      x.ticks(12,117);
      CHECK(x.read().ticks==24+i*4);
      draft=p.phrases[0];
      REQUIRE(preview());
      x.ticks(4,512);
      CHECK(x.read(1).ticks==28+i*4);
    }
    REQUIRE((apply ? chipnomadQueueEvolveApply(x.s.get(),0):chipnomadQueueProjectRefresh(x.s.get())));
    x.ticks(1);
    CHECK(x.read().ticks==(apply ? 33:153));
    CHECK(x.read(1).ticks==(apply ? 33:57));
  }
}

TEST_CASE_FIXTURE(EvolveRig,"Evolve Cancel restores only active time across an intervening phrase and a restart") {
  hit(0,0); hit(1,0);
  p.chains[0].rows[1].phrase=1;
  begin(); ticks(73);
  auto draft=p.phrases[0];
  draft.evolve.frozen=1; draft.evolve.frozenTick=72;
  auto preview=[&] { REQUIRE(chipnomadQueueRhythmPreview(s.get(),0,draft,p.grooveSettings)); };
  preview(); ticks(65);
  draft=p.phrases[0]; draft.evolve.select(4,true);
  preview(); ticks(60);
  REQUIRE(chipnomadQueueProjectRefresh(s.get()));
  ticks(1);
  CHECK(read().ticks==102);
  draft.evolve.frozen=1; draft.evolve.frozenTick=102;
  preview(); ticks(2);
  chipnomadQueuePlaybackStop(s.get());
  REQUIRE(chipnomadQueuePlaybackStartSong(s.get(),0,0,1));
  ticks(8);
  draft=p.phrases[0];
  preview(); ticks(3);
  REQUIRE(chipnomadQueueProjectRefresh(s.get()));
  ticks(1);
  CHECK(read().ticks==11);
}

TEST_CASE_FIXTURE(EvolveRig,"Evolve Pitch changed follows track and quantization in live and frozen views") {
  hit(0,0,false);
  auto& ph=p.phrases[0];
  auto& e=ph.evolve;
  e.seed=1; e.pitchCents=100; e.semitones=1; e.pitchMode=EvolveSettings::Together; e.select(0,true);
  ph.rows[0].note=49;
  p.chains[1].rows[0].phrase=0;
  p.scaleApply=1; p.scaleMode=0; p.scalePreset=scaleMajor; p.scaleRoot=0;
  p.instruments[0].transposeEnabled=1;
  p.instruments[0].chip.sample.rootMidi=60;
  p.grooveSettings.pitchKey={0,EvolveKey::Custom,1};
  for (bool frozen:{false,true}) {
    touch::EvolveMarks view;
    PlaybackStatus status{};
    e.frozen=frozen; e.frozenTick=frozen ? 96:0;
    status.transportPlaying=!frozen;
    status.evolve[0]=status.evolve[1]={1,100,false,96};
    p.scaleTracksMask=2;
    for (int t:{0,1,0,1}) {
      view.update(p,0,t,status,1);
      CHECK(view.changed.has(0)==(t==0));
    }
    p.scaleTracksMask=0;
    view.update(p,0,1,status,1);
    CHECK(view.changed.has(0));
  }
}

TEST_CASE_FIXTURE(EvolveRig,"Evolve Rest follows inherited volume and instrument through gaps, bars and Cycle") {
  auto& ph=p.phrases[0];
  for (int r:{0,4,8,12}) hit(0,r);
  auto& e=ph.evolve;
  e.activity=100; e.frozen=1; e.frozenTick=96; e.velocity=0;
  for (int r:{0,8,12}) e.protect(r,true);
  touch::EvolveMarks marks;
  PlaybackStatus stopped{};
  Phrase copy{};
  for (int kind:{0,1,2}) {
    ph.rows[8].instrument=kind==1 ? EMPTY_VALUE_8:0;
    ph.rows[8].volume=kind==2 ? EMPTY_VALUE_16:100;
    marks.update(p,0,0,stopped,kind);
    CHECK(marks.resting.has(4)==(kind==0));
    REQUIRE(renderFrozenPhrase(p,0,e,copy));
    CHECK(bool(copy.rows[4].dynamics.rest)==(kind==0));
  }
  ph.rows[8].volume=100;
  e.protect(4,true); e.protect(12,false);
  hit(1,1,false); p.phrases[1].rows[1].volume=EMPTY_VALUE_16;
  p.chains[0].rows[1].phrase=1;
  p.chains[1].rows[0].phrase=0;
  for (int t:{0,1}) {
    marks.update(p,0,t,stopped,4,0,0,0);
    CHECK(marks.resting.has(12)==(t==1));
    REQUIRE(renderFrozenPhrase(p,0,e,copy,0,nullptr,t,nullptr,0,0));
    CHECK(bool(copy.rows[12].dynamics.rest)==(t==1));
  }
  ph.cycle=8;
  e.protect(4,false);
  marks.update(p,0,0,stopped,5,0,0,0);
  CHECK_FALSE(marks.resting.has(4));
  REQUIRE(renderFrozenPhrase(p,0,e,copy,0,nullptr,0,nullptr,0,0));
  CHECK(copy.rows[4].dynamics.rest); // first pass rests, final pass supplies next bar
}

TEST_CASE("Evolve Freeze cancel preserves independent clocks for shared phrases with either preview path") {
  for (bool full:{false,true}) {
    EvolveRig x;
    x.hit(0,0); x.hit(0,8); x.hit(1,0);
    auto& p=x.p;
    p.chains[0].rows[1].phrase=0;
    p.chains[1].rows[1].phrase=0;
    p.phrases[0].evolve.duration=2;
    x.begin(); x.ticks(121);
    REQUIRE(x.read().ticks==120);
    REQUIRE(x.read(1).ticks==24);
    auto draft=p.phrases[0];
    draft.evolve.frozen=1; draft.evolve.frozenTick=x.read(1).ticks;
    auto preview=[&] {
      return full ? chipnomadAuditionPhrase(x.s.get(),0,draft,&p.grooveSettings)
                  : chipnomadQueueRhythmPreview(x.s.get(),0,draft,p.grooveSettings);
    };
    REQUIRE(preview());
    x.ticks(12);
    CHECK(x.read().ticks==24); CHECK(x.read(1).ticks==24);
    REQUIRE(chipnomadQueueProjectRefresh(x.s.get()));
    x.ticks(1);
    CHECK(x.read().ticks==133); CHECK(x.read(1).ticks==37);
    REQUIRE(preview());
    x.ticks(10);
    p.phrases[0]=draft;
    REQUIRE(chipnomadQueueProjectRefresh(x.s.get()));
    x.ticks(10);
    CHECK(x.read().ticks==24); CHECK(x.read(1).ticks==24);
    p.phrases[0].evolve.frozen=0; p.phrases[0].evolve.frozenTick=0;
    REQUIRE(chipnomadQueueProjectRefresh(x.s.get()));
    x.ticks(1);
    CHECK(x.read().ticks==25); CHECK(x.read(1).ticks==25);
  }
}

TEST_CASE_FIXTURE(EvolveRig,"Evolve Freeze CCT 24 preserves zero and late captures and rejects malformed snapshots") {
  const char* path="build/tests/freeze24.cct";
  hit(0,0); hit(0,8); hit(1,0); hit(1,8);
  auto& e=p.phrases[1].evolve;
  e.frozen=1;
  EvolveRig other;
  const auto& loaded=other.p.phrases[1].evolve;
  for (unsigned t:{0u,143u,3228765u,UINT32_MAX}) {
    e.frozenTick=t;
    REQUIRE(projectSave(&p,path)==0);
    REQUIRE(projectLoad(&other.p,path)==0);
    CHECK(loaded.frozen);
    CHECK(loaded.frozenTick==t);
    CHECK_FALSE(other.p.phrases[0].evolve.frozen);
  }
  std::ifstream in(path);
  const std::string text(std::istreambuf_iterator<char>(in),{});
  in.close();
  REQUIRE(text.find("Module 24.0")!=std::string::npos);
  const auto pos=text.find("## AMBR evolve 1 ");
  REQUIRE(pos!=std::string::npos);
  const auto end=text.find('\n',pos);
  REQUIRE(text.substr(end-11,11)==" 4294967295");
  for (auto bad:{""," -"," -1"," +1"," 4294967296"," 01000000000"," 1 1"," x"," - 0"}) {
    std::ofstream(path)<<std::string(text).replace(end-11,11,bad);
    CHECK(projectLoad(&other.p,path)!=0);
  }
  e.velocity=0; e.timing=25; e.frozenTick=115;
  auto& mixed=p.phrases[0].evolve;
  mixed.activity=50; mixed.activityMode=1;
  REQUIRE(projectSave(&p,path)==0);
  REQUIRE(projectLoad(&other.p,path)==0);
  CHECK(loaded.frozenTick==115);
  CHECK(other.p.phrases[0].evolve.followsVelocity());
  e.frozen=0; e.frozenTick=0;
  REQUIRE(projectSave(&p,path)==0);
  REQUIRE(projectLoad(&other.p,path)==0);
  CHECK_FALSE(loaded.frozen);
  std::ifstream legacy(path);
  std::string header;
  std::getline(legacy,header);
  CHECK(header.find("Module 23.0")!=std::string::npos);
  legacy.close(); std::remove(path);
}
}

namespace {
TEST_CASE_FIXTURE(EvolveRig,"Evolve Save as Phrase maps the frozen draft to editable rows and preserves the source") {
  auto& ph=p.phrases[0];
  ph.length=128; ph.cycle=117; ph.continueCycle=true;
  for (int i=0;i<128;i++) hit(0,i);
  ph.rows[0].swing=62;
  ph.rows[0].noteEQ.hz[1]=760;
  ph.rows[0].timing=-2;
  ph.rows[1].fx[1]={fxPAN,77};
  ph.rows[2].volume=EMPTY_VALUE_16;
  ph.rows[3].note=NOTE_OFF;
  ph.rows[4].volume=1;
  EvolveSettings draft=ph.evolve;
  ph.evolve={};
  draft.select(5,false);
  draft.velocity=87; draft.activity=50; draft.activityMode=1;
  draft.timing=29; draft.duration=1; draft.recovery=2;
  draft.frozen=1; draft.frozenTick=2*384+313;
  const auto before=ph;
  auto& dest=p.phrases[6];
  REQUIRE(renderFrozenPhrase(p,0,draft,dest));
  CHECK(std::memcmp(&before,&ph,sizeof(ph))==0);
  CHECK_FALSE(dest.evolve.enabled());
  CHECK_FALSE(dest.evolve.frozen);
  CHECK_FALSE(dest.evolve.any());
  CHECK(dest.steps()==128); CHECK(dest.cycle==117); CHECK(dest.continueCycle);
  EvolveGroup group;
  group.prepare(p,0,draft);
  int rests=0;
  for (int i=0;i<128;++i) {
    auto& row=dest.rows[i];
    const auto& original=ph.rows[i];
    if (!group.position[i]) {
      CHECK(std::memcmp(&row,&original,sizeof(row))==0);
      continue;
    }
    const auto amount=evolveMultiplier(draft,group,i,0);
    CHECK(row.note==original.note);
    CHECK(row.instrument==original.instrument);
    CHECK(row.swing==original.swing);
    CHECK(row.timing==original.timing);
    CHECK(std::memcmp(&row.noteEQ,&original.noteEQ,sizeof(row.noteEQ))==0);
    CHECK(std::abs(row.trim()-amount)<=.000008f);
    CHECK(row.volume>=1); CHECK(row.volume<=127);
    CHECK(std::abs(row.dynamics.micros*.001f-evolveTimingMs(draft,group,i,0))<.00051f);
    CHECK(bool(row.dynamics.rest)==group.rests(draft,i,0));
    rests+=row.dynamics.rest;
  }
  CHECK(rests>0);
  touch::Batch b;
  b.op=touch::BatchOp::timing; b.single=true; b.mask=1; b.delta=0;
  b.apply(dest.rows,p.pitchTable.length,dest.steps());
  CHECK(dest.rows[0].dynamics.micros==0);
  CHECK(dest.rows[0].timing==0);
  dest.rows[0].setLevel(99);
  CHECK_FALSE(dest.rows[0].hasTrim());
  CHECK(dest.rows[0].volume==99);
  touch::clearNote(dest.rows[6]);
  CHECK_FALSE(dest.rows[6].dynamics.any());
  CHECK(std::memcmp(&before,&ph,sizeof(ph))==0);
}

TEST_CASE("Evolve Save as Phrase matches actual frozen onsets and amplitude through repeated loops") {
  auto run=[](bool copy,bool inherited,int block) {
    EvolveRig x;
    x.p.instruments[0].chip.sample.frameCount=32;
    x.p.tracksCount=1;
    auto& ph=x.p.phrases[0];
    for (int i=0;i<16;i+=2) x.hit(0,i);
    if (inherited) ph.rows[4].volume=EMPTY_VALUE_16;
    ph.rows[2].volume=45;
    ph.rows[6].timing=1;
    ph.rows[10].timing=-1;
    auto& e=ph.evolve;
    e.frozen=1; e.frozenTick=324;
    e.duration=0; e.recovery=1;
    e.activity=50; e.velocity=75; e.timing=20; e.activityMode=1;
    if (copy) {
      REQUIRE(touch::saveEvolvedPhrase(x.p,0,0,0,0,e)==touch::UniqueResult::changed);
      REQUIRE(x.p.chains[0].rows[0].phrase!=0);
    }
    x.begin();
    return x.ticks(96*4,block);
  };
  for (bool inherited:{true,false}) {
    auto a=run(false,inherited,250);
    auto b=run(true,inherited,119);
    const auto hits=evolveOnsets(a,.0002f);
    REQUIRE(hits.size()>=16);
    CHECK(hits==evolveOnsets(b,.0002f));
    float diff=0;
    for (size_t i=0;i<a.size();i++) diff=std::max(diff,std::abs(a[i]-b[i]));
    CHECK(diff<.00002f);
  }
}

TEST_CASE_FIXTURE(EvolveRig,"Evolve Save as Phrase CCT 25 loads with and without a frozen source and validates values") {
  const char* path="build/tests/phrase25.cct";
  for (int i=0;i<16;i+=2) hit(0,i);
  auto& ph=p.phrases[0];
  auto& e=ph.evolve;
  e.frozen=1; e.frozenTick=96; e.timing=20; e.activity=75;
  ph.rows[0].timing=2; ph.rows[0].swing=57; ph.rows[0].noteEQ.hz[0]=100;
  auto& dest=p.phrases[2];
  REQUIRE(renderFrozenPhrase(p,0,e,dest));
  EvolveRig other;
  for (bool withOriginal:{true,false}) {
    if (!withOriginal) e={};
    REQUIRE(projectSave(&p,path)==0);
    REQUIRE(projectLoad(&other.p,path)==0);
    CHECK(bool(other.p.phrases[0].evolve.frozen)==withOriginal);
    auto& copy=other.p.phrases[2];
    CHECK_FALSE(copy.evolve.enabled());
    for (int i=0;i<16;++i) {
      auto& a=dest.rows[i]; auto& b=copy.rows[i];
      CHECK(a.volume==b.volume);
      CHECK(a.note==b.note); CHECK(a.instrument==b.instrument);
      CHECK(a.timing==b.timing); CHECK(a.swing==b.swing);
      CHECK(a.noteEQ.hz[0]==b.noteEQ.hz[0]);
      CHECK(a.dynamics.input==b.dynamics.input);
      CHECK(a.dynamics.gain==b.dynamics.gain);
      CHECK(a.dynamics.micros==b.dynamics.micros);
      CHECK(a.dynamics.rest==b.dynamics.rest);
    }
  }
  std::ifstream in(path);
  const std::string text(std::istreambuf_iterator<char>(in),{});
  in.close();
  REQUIRE(text.find("Module 25.0")!=std::string::npos);
  const auto pos=text.find(" hit=");
  REQUIRE(pos!=std::string::npos);
  const auto end=text.find(" timing=",pos);
  REQUIRE(end!=std::string::npos);
  for (auto bad:{"1,2","30001,0,0,0","-30001,0,0,0","0,100,65536,0","0,0,0,2",
                 "0,0,0,0","0,1,1,0","0,0,1,0","0,128,1000,1","1,0,0,0x"}) {
    std::ofstream(path)<<std::string(text).replace(pos+5,end-pos-5,bad);
    CHECK(projectLoad(&other.p,path)!=0);
  }
  for (auto& row:dest.rows) row.dynamics={};
  REQUIRE(projectSave(&p,path)==0);
  std::ifstream legacy(path);
  std::string header;
  std::getline(legacy,header);
  CHECK(header.find("Module 25.0")==std::string::npos);
  legacy.close(); std::remove(path);
}

TEST_CASE_FIXTURE(EvolveRig,"Evolve Save as Phrase keeps the chosen eight-hit pattern in the copy only") {
  for (int i=0;i<16;i+=2) hit(0,i);
  auto& ph=p.phrases[0];
  auto draft=ph.evolve; ph.evolve={};
  draft.velocity=0; draft.activity=75; draft.duration=2; draft.recovery=3;
  draft.frozen=1; draft.frozenTick=192;
  auto& copy=p.phrases[1];
  REQUIRE(renderFrozenPhrase(p,0,draft,copy));
  int rests=0;
  for (int i=0;i<16;i+=2) {
    CHECK_FALSE(ph.rows[i].dynamics.rest);
    if (copy.rows[i].dynamics.rest) {
      CHECK(copy.rows[i].note==48);
      rests++;
    }
  }
  CHECK(rests==3);
  const auto before=copy;
  draft.bypass=1;
  CHECK_FALSE(renderFrozenPhrase(p,0,draft,copy));
  draft.bypass=0; draft.frozen=0;
  CHECK_FALSE(renderFrozenPhrase(p,0,draft,copy));
  CHECK(std::memcmp(&before,&copy,sizeof(copy))==0);
}
}

namespace {
TEST_CASE_FIXTURE(EvolveRig,"Evolve Save as Phrase switches live from a draft and can evolve the copy again") {
  p.tracksCount=1;
  p.instruments[0].chip.sample.frameCount=32;
  auto& ph=p.phrases[0];
  for (int i=0;i<16;i+=2) hit(0,i);
  auto draft=ph;
  ph.evolve={};
  auto& e=draft.evolve;
  e.velocity=75; e.timing=20; e.activity=50;
  e.frozen=1; e.frozenTick=96;
  begin();
  ticks(96);
  REQUIRE(chipnomadQueueRhythmPreview(s.get(),0,draft,p.grooveSettings));
  ticks(96);
  auto a=ticks(96);
  REQUIRE(touch::saveEvolvedPhrase(p,0,0,0,0,e)==touch::UniqueResult::changed);
  const int dest=p.chains[0].rows[0].phrase;
  REQUIRE(dest!=0);
  REQUIRE(dest<PROJECT_MAX_PHRASES);
  REQUIRE(chipnomadQueueProjectRefresh(s.get()));
  auto b=ticks(96);
  auto c=ticks(96);
  REQUIRE(evolveOnsets(a,.0002f).size()==4);
  CHECK(evolveOnsets(a,.0002f)==evolveOnsets(b,.0002f));
  CHECK(evolveOnsets(b,.0002f)==evolveOnsets(c,.0002f));
  CHECK_FALSE(ph.evolve.enabled());
  CHECK(ph.rows[0].volume==100);
  auto& copy=p.phrases[dest];
  REQUIRE(copy.rows[0].volume==10);
  auto first=copy;
  REQUIRE(touch::saveEvolvedPhrase(p,0,0,0,dest,e)==touch::UniqueResult::changed);
  const int next=p.chains[0].rows[0].phrase;
  REQUIRE(next!=dest); REQUIRE(next<PROJECT_MAX_PHRASES);
  auto& second=p.phrases[next];
  CHECK(second.rows[0].volume==1);
  CHECK(second.rows[0].dynamics.input==100);
  CHECK(second.rows[0].dynamics.micros==30000);
  CHECK(std::memcmp(&copy,&first,sizeof(first))==0);
  int muted=0;
  for (int i=0;i<16;i+=2) muted+=second.rows[i].dynamics.rest;
  CHECK(muted==6);
}
}

namespace {
TEST_CASE("Evolve Sample Start limits the target in source frames before the rise") {
  for (uint32_t rate:{8000,22050,44100,48000,96000,192000}) {
    const auto keep=(rate+199)/200;
    for (uint32_t n:{0u,keep-1,keep,keep+1,rate/50,rate/5,rate,UINT32_MAX}) {
      uint32_t previous=0;
      for (uint8_t ms=0;ms<=50;++ms) {
        const SampleStart start{ms,1};
        const auto end=start.offset(n,rate);
        CHECK(end>=previous);
        CHECK(end<=rate/20);
        CHECK(end<=n/4);
        CHECK(n-end>=std::min(n,keep));
        for (float f:{0.f,.25f,.5f,.75f,1.f}) {
          const SampleStart partial{ms,f};
          CHECK(partial.offset(n,rate)==uint32_t(std::lround(end*double(f))));
        }
        previous=end;
      }
    }
  }
  SampleStart full{50,1};
  CHECK(full.offset(100000,22050)==1102);
  CHECK(full.offset(100000,0)==0);
}

TEST_CASE_FIXTURE(EvolveRig,"Evolve Sample Start independently selects all 128 chops without reordering Activity") {
  auto& ph=p.phrases[0];
  ph.length=128;
  auto& a=p.instruments[0].chip.sample;
  a.slice=sampleEncodeSlice(sliceModeEqual,128);
  for (int length:{108,48}) {
    p.pitchTable.length=length;
    auto& e=ph.evolve;
    e.activity=65; e.velocity=75; e.activityMode=1;
    for (int i=0;i<128;i++) {
      REQUIRE(touch::writeChop(ph.rows[i],i,0,length));
      e.select(i,true);
    }
    EvolveGroup old,trial;
    e.startMs=0;
    old.prepare(p,0);
    e.startMs=20;
    trial.prepare(p,0);
    REQUIRE(old.count==length);
    REQUIRE(trial.count==old.count);
    for (int i=0;i<128;i++) {
      CHECK(trial.startPosition[i]==i+1);
      CHECK(old.position[i]==trial.position[i]);
      CHECK(old.rests(e,i,96)==trial.rests(e,i,96));
      CHECK(evolveMultiplier(e,trial,i,96)==evolveMultiplier(e,old,i,96));
      const auto shift=evolveSampleStart(e,trial,i,96);
      CHECK(shift.amountMs==20);
      CHECK(shift.fraction>=.25f); CHECK(shift.fraction<=1.f);
    }
    ph.cycle=3;
    trial.prepare(p,0);
    CHECK(trial.startPosition[2]==3);
    CHECK_FALSE(trial.startPosition[3]);
    ph.cycle=0;
    auto r=ph.rows[127];
    REQUIRE(touch::writeChop(r,1,0,length));
    CHECK(evolveStartEligible(p,r)); // SLI 0
    r.fx[1]={fxSLI,2};
    CHECK_FALSE(evolveStartEligible(p,r));
    r.fx[1]={fxSST,20};
    CHECK_FALSE(evolveStartEligible(p,r));
    r.fx[1]={fxRNS,0};
    CHECK_FALSE(evolveStartEligible(p,r));
  }
  auto& row=ph.rows[0];
  for (auto v:{0,99,101,500}) {
    a.speedPercent=v;
    CHECK_FALSE(evolveStartEligible(p,row));
  }
  a.speedPercent=100;
  a.loopMode=1; CHECK_FALSE(evolveStartEligible(p,row));
  a.loopMode=0; a.stretchMode=1; CHECK_FALSE(evolveStartEligible(p,row));
  a.stretchMode=0; a.start=254; a.end=0; CHECK_FALSE(evolveStartEligible(p,row));
}

TEST_CASE_FIXTURE(EvolveRig,"Evolve Sample Start follows a live draft, returns, freezes, bypasses and cancels") {
  hit(0,0,false); hit(0,8,false); hit(1,0,false);
  auto draft=p.phrases[0];
  auto& e=draft.evolve;
  e.select(0,true); e.select(8,true);
  e.startMs=20; e.recovery=1;
  begin(); ticks(96);
  auto send=[&] { REQUIRE(chipnomadQueueRhythmPreview(s.get(),0,draft,p.grooveSettings)); };
  auto cursor=[&](int t=0) { return s->sampleVoices[t][0]->playbackFrame(); };
  send();
  ticks(1);
  CHECK(cursor()==250);
  ticks(48);
  CHECK(read().lastStartPlusOne==26);
  CHECK(cursor()==270); // second hit, half rise at 25% depth
  ticks(48,117);
  CHECK(read().ticks==96);
  CHECK(read().lastStartPlusOne==201);
  CHECK(cursor()==410); // full 20 ms at 8 kHz
  CHECK(cursor(1)==250);
  CHECK(gain()==1.f);
  ticks(48); CHECK(cursor()==270);
  ticks(48); CHECK(cursor()==250);
  e.frozen=1; e.frozenTick=144;
  send(); ticks(96,83);
  CHECK(read().ticks==144); CHECK(read().returning);
  CHECK(cursor()==330);
  CHECK(read().lastStartPlusOne==101);
  e.startMs=10;
  send(); ticks(1);
  CHECK(cursor()==580); // dragging while a voice plays cannot seek it
  ticks(95);
  CHECK(cursor()==290);
  e.bypass=1;
  send(); ticks(96);
  CHECK(cursor()==250);
  CHECK_FALSE(read().lastStartPlusOne);
  e.bypass=0;
  send(); ticks(96);
  CHECK(cursor()==290);
  CHECK_FALSE(p.phrases[0].evolve.enabled());
  CHECK(p.chains[0].rows[0].phrase==0);
  REQUIRE(chipnomadQueueProjectRefresh(s.get()));
  ticks(96);
  CHECK(cursor()==250);
  CHECK_FALSE(read().phrasePlusOne);
}

TEST_CASE("Evolve Sample Start respects the final transposed slice, SLI 128 and trim in the engine") {
  for (bool copy:{false,true}) for (int kind:{0,1,2,3}) {
    CAPTURE(kind); CAPTURE(copy);
    EvolveRig x;
    x.hit(0,0,false);
    auto& sample=x.p.instruments[0].chip.sample;
    sample.trimFirst=17; sample.trimLast=705;
    auto& ph=x.p.phrases[0];
    auto& row=ph.rows[0];
    auto& e=ph.evolve;
    e.select(0,true);
    e.startMs=50; e.frozen=1; e.frozenTick=96;
    int first=17,length=688;
    if (kind==1 || kind==2) {
      sample.slice=sampleEncodeSlice(sliceModeLazy,128);
      for (int i=0;i<128;++i) sample.sliceBounds[i]=17+i*3;
      first=398; length=307;
      REQUIRE(touch::writeChop(row,127,0,x.p.pitchTable.length));
      if (kind==2) { // SLI 0 on the first, very short chop
        REQUIRE(touch::writeChop(row,0,0,x.p.pitchTable.length));
        first=17; length=3;
      }
    } else if (kind==3) {
      sample.slice=sampleEncodeSlice(sliceModeAuto,2);
      sample.sliceBounds[0]=17; sample.sliceBounds[1]=241;
      x.p.instruments[0].transposeEnabled=1;
      x.p.chains[0].rows[0].transpose=1;
      row.note=0;
      first=241; length=464;
    }
    if (copy) {
      REQUIRE(touch::saveEvolvedPhrase(x.p,0,0,0,0,e)==touch::UniqueResult::changed);
      auto& dest=x.p.phrases[x.p.chains[0].rows[0].phrase];
      CHECK_FALSE(dest.evolve.enabled());
      CHECK(dest.rows[0].dynamics.startMicros==(length<40 ? 0:length/4*125));
      CHECK_FALSE(row.dynamics.startMicros);
    }
    x.begin();
    float stereo[2]{};
    REQUIRE(chipnomadRender(x.s.get(),stereo,1)==1);
    const auto* v=x.s->sampleVoices[0][0];
    CHECK(v->playbackFrame()==first+(length<40 ? 0:length/4)+1);
    CHECK(v->playbackFrame()<first+length);
    CHECK(sample.trimFirst==17); CHECK(sample.trimLast==705);
  }
}

TEST_CASE("Evolve Sample Start preserves attack times across delayed Drift, Age, Cycle and different blocks") {
  auto run=[](int ms,int block,DriftSettings drift,bool copy=false) {
    EvolveRig x;
    x.hit(0,0,false); x.hit(0,1,false); x.hit(0,2,false);
    auto& a=x.p.instruments[0].chip.sample;
    a.age={70,0,0};
    auto& ph=x.p.phrases[0];
    ph.cycle=5; ph.continueCycle=true;
    auto& e=ph.evolve;
    e.select(0,true); e.select(1,true);
    e.startMs=ms; e.frozen=1; e.frozenTick=96;
    x.p.grooveSettings.drift[0]=drift;
    if (copy) REQUIRE(touch::saveEvolvedPhrase(x.p,0,0,0,0,e)==touch::UniqueResult::changed);
    x.begin();
    return x.ticks(226,block); // include the tail of the hit at tick 222
  };
  for (auto d:{DriftSettings{},DriftSettings{17,1,0,DriftSettings::Behind,0,DriftSettings::Hold},
              DriftSettings{14,1,0,DriftSettings::Ahead,0,DriftSettings::Hold}}) {
    auto dry=run(0,250,d);
    auto live=run(20,250,d);
    auto split=run(20,117,d);
    CHECK(bool(live==run(20,181,d,true)));
    // These test hits last up to 720 frames. The short-impulse helper
    // above counts sustained energy every 97 frames, so detect rising edges.
    auto edges=[](const std::vector<float>& audio) {
      std::vector<int> hits;
      int quiet=250;
      for (size_t i=0;i<audio.size();i+=2) {
        if (std::abs(audio[i])<=.00125f) { ++quiet; continue; }
        if (quiet>=250) hits.push_back(int(i/2));
        quiet=0;
      }
      return hits;
    };
    const auto onsets=edges(live);
    REQUIRE(onsets.size()==24);
    CHECK(onsets==edges(dry));
    CHECK(bool(live!=dry));
    CHECK(bool(live==split));
    for (int i=0;i<24;i++) {
      // Only selected hits end earlier. Verify even the delayed triggers.
      // At 8 kHz the second hit ends at 680 plus a 24-frame de-click tail.
      int frame=onsets[i]+(i%3==0 ? 640:712);
      REQUIRE(2*size_t(frame)<dry.size());
      CHECK(std::abs(dry[2*frame])>.00125f);
      CHECK((std::abs(live[2*frame])>.00125f)==(i%3==2));
    }
  }
}
}

namespace {
TEST_CASE_FIXTURE(EvolveRig,"Evolve Sample Start CCT 26 supports motion, freeze, a static copy alone and downgrade") {
  const char* path="build/tests/start26.cct";
  EvolveRig other;
  auto roundTrip=[&] {
    REQUIRE(projectSave(&p,path)==0);
    REQUIRE(projectLoad(&other.p,path)==0);
    std::ifstream in(path,std::ios::binary);
    return std::string(std::istreambuf_iterator<char>(in),{});
  };
  auto& ph=p.phrases[0];
  ph.length=128;
  hit(0,0,false); hit(0,127,false);
  auto& e=ph.evolve;
  e.select(0,true); e.select(127,true);
  e.startMs=50; e.seed=65535; e.recovery=1;
  auto& loaded=other.p.phrases[0].evolve;
  REQUIRE(roundTrip().find("Module 26.0")!=std::string::npos);
  REQUIRE(loaded.startMs==50);
  CHECK(loaded.selected(0)); CHECK(loaded.selected(127));
  CHECK(loaded.seed==65535); CHECK(loaded.recovery==1); CHECK_FALSE(loaded.frozen);
  auto& dest=p.phrases[2];
  e.frozen=1; e.frozenTick=96;
  REQUIRE(renderFrozenPhrase(p,0,e,dest));
  hit(1,0);
  p.phrases[1].evolve.frozen=1;
  auto& d=dest.rows[0];
  d.timing=-2; d.noteEQ.hz[0]=300;
  REQUIRE(roundTrip().find("Module 26.0")!=std::string::npos);
  CHECK(loaded.frozen); CHECK(loaded.frozenTick==96);
  CHECK(other.p.phrases[1].evolve.frozen);
  CHECK_FALSE(other.p.phrases[1].evolve.startMs);
  e={}; p.phrases[1].evolve={};
  REQUIRE(roundTrip().find("Module 26.0")!=std::string::npos);
  const auto& saved=other.p.phrases[2];
  CHECK_FALSE(saved.evolve.enabled());
  CHECK(saved.rows[0].dynamics.startMicros==22500);
  CHECK(saved.rows[127].dynamics.startMicros==5625);
  CHECK(saved.rows[0].timing==-2);
  CHECK(saved.rows[0].noteEQ.hz[0]==300);
  d.dynamics.startMicros=0;
  touch::clearNote(dest.rows[127]);
  d.dynamics.micros=-100;
  CHECK(roundTrip().find("Module 25.0")!=std::string::npos);
  CHECK_FALSE(other.p.phrases[2].rows[0].dynamics.startMicros);
  d.dynamics={};
  CHECK(roundTrip().find("Module 14.0")!=std::string::npos);
  std::remove(path);
}

TEST_CASE_FIXTURE(EvolveRig,"Evolve Sample Start rejects invalid CCT 26 fields without changing the open song") {
  // Plain text so the field validation itself is exercised, independent of ZIP CRC.
  p.instruments[0].chip.sample.frameCount=0;
  hit(0,0,false);
  auto& ph=p.phrases[0];
  ph.evolve.startMs=17; ph.evolve.select(0,true);
  ph.rows[0].dynamics.startMicros=50000;
  const char* path="build/tests/bad-start26.cct";
  REQUIRE(projectSave(&p,path)==0);
  std::ifstream in(path,std::ios::binary);
  const std::string text(std::istreambuf_iterator<char>(in),{});
  in.close();
  REQUIRE(text.find("# ChooChooTracker Module 26.0")==0);
  EvolveRig other;
  REQUIRE(projectLoad(&other.p,path)==0);
  const auto before=other.p.phrases[0];
  const auto hitPos=text.find(" hit=0,0,0,0,50000");
  const auto evolvePos=text.find(" 17 -",text.find("## AMBR evolve "));
  REQUIRE(hitPos!=std::string::npos); REQUIRE(evolvePos!=std::string::npos);
  auto invalid=[&](std::string bad) {
    std::ofstream(path,std::ios::binary)<<bad;
    CHECK(projectLoad(&other.p,path)!=0);
    CHECK(std::memcmp(&before,&other.p.phrases[0],sizeof(Phrase))==0);
  };
  for (auto v:{"-1","50001","999999","","0","1x","5,12"})
    invalid(std::string(text).replace(hitPos+13,5,v));
  for (auto v:{"-1","51","17x","001","","0"})
    invalid(std::string(text).replace(evolvePos+1,2,v));
  invalid(std::string(text).replace(text.find("26.0"),4,"25.0"));
  std::remove(path);
}

TEST_CASE_FIXTURE(EvolveRig,"Evolve Sample Start preserves existing offsets, caps new generations and clears on delete") {
  hit(0,0,false);
  auto& ph=p.phrases[0];
  auto& row=ph.rows[0];
  row.dynamics.startMicros=15000;
  EvolveSettings e{};
  e.select(0,true); e.startMs=20; e.frozen=1; e.frozenTick=48;
  auto& dest=p.phrases[2];
  REQUIRE(renderFrozenPhrase(p,0,e,dest));
  CHECK(dest.rows[0].dynamics.startMicros==18750);
  e.frozenTick=96;
  REQUIRE(renderFrozenPhrase(p,2,e,p.phrases[3]));
  CHECK(p.phrases[3].rows[0].dynamics.startMicros==22500);
  CHECK(row.dynamics.startMicros==15000);
  row.setLevel(76);
  ph.evolve=e; ph.evolve.bypass=1;
  begin(); ticks(1);
  CHECK(s->sampleVoices[0][0]->playbackFrame()==370);
  touch::clearNote(row);
  CHECK_FALSE(row.dynamics.any());
  touch::writeNote(row,48,0);
  CHECK_FALSE(row.dynamics.startMicros);
}

TEST_CASE("Evolve Sample Start and Pitch preserve the frozen result in WAV and stem export") {
  for (bool pitch:{false,true}) for (bool stems:{false,true}) {
    auto output=[&](int mode) {
      EvolveRig x;
      x.p.tracksCount=1;
      x.hit(0,0,false);
      auto& ph=x.p.phrases[0];
      if (mode) {
        ph.evolve.select(0,true); ph.evolve.startMs=20;
        if (pitch) ph.evolve.pitchCents=1200;
        ph.evolve.frozen=1; ph.evolve.frozenTick=96;
      }
      if (mode==2) REQUIRE(touch::saveEvolvedPhrase(x.p,0,0,0,0,ph.evolve)==touch::UniqueResult::changed);
      const char* base=stems ? "build/tests/start-stem":"build/tests/start.wav";
      const char* path=stems ? "build/tests/start-stem-01.wav":base;
      ExporterWAV out(base,&x.p,0,48000,16,1.f,stems);
      int guard=0;
      while (out.next()!=-1) REQUIRE(++guard<40);
      REQUIRE(out.finish()==0);
      InstrumentSample wav{};
      char error[128]{};
      REQUIRE(sampleLoadWav16(path,&wav,error,sizeof(error))==0);
      std::remove(path);
      std::unique_ptr<int16_t,decltype(&std::free)> pcm(wav.data,std::free);
      int last=-1;
      for (unsigned j=0;j<wav.frameCount;++j) if (pcm.get()[2*j]>40) last=int(j);
      REQUIRE(last>0);
      return last;
    };
    const int dry=output(0),frozen=output(1),copy=output(2);
    CHECK(std::abs(dry-frozen-(pitch ? 2640:960))<=1);
    CHECK(frozen==copy);
  }
}
}

namespace {
TEST_CASE_FIXTURE(EvolveRig,"Evolve Pitch limits, quantized direction, independent hits and recovery") {
  auto& ph=p.phrases[0];
  for (int i=0;i<5;++i) hit(0,i,false);
  auto& e=ph.evolve;
  for (int i=0;i<4;++i) e.select(i,true);
  e.pitchCents=1200;
  e.recovery=1;
  EvolveGroup group;
  group.prepare(p,0);
  REQUIRE(group.pitchCount==4);
  auto at=[&](int row,unsigned tick){return evolvePitch(e,group,row,tick);};
  CHECK(at(0,0)==0);
  CHECK(at(0,48)==600);
  CHECK(at(1,48)==-600);
  CHECK(at(0,96)==1200);
  CHECK(at(0,144)==600);
  CHECK(at(0,192)==0);
  CHECK(at(0,288)==-1200);
  CHECK(at(1,288)==1200);
  CHECK(at(4,96)==0);
  e.recovery=0;
  CHECK(at(1,5000)==-1200);
  e.pitchCents=37;
  CHECK(at(0,96)==37);
  e.pitchCents=700;
  e.semitones=1;
  for (int direction=0;direction<3;++direction) {
    e.pitchDirection=direction;
    for (int i=0;i<4;++i) for (int tick=0;tick<=96;++tick) {
      const auto cents=at(i,tick);
      CHECK(cents%100==0);
      CHECK(std::abs(cents)<=700);
      if (direction==1) CHECK(cents>=0);
      if (direction==2) CHECK(cents<=0);
      e.frozen=1;
      e.frozenTick=tick;
      CHECK(at(i,tick+123)==cents);
      e.frozen=0;
    }
  }
  e.bypass=1;
  CHECK(at(0,96)==0);
  e.bypass=0;
  ph.cycle=1;
  group.prepare(p,0);
  CHECK(group.pitchCount==1);
  CHECK(at(1,96)==0);
  e.frozen=1;
  e.frozenTick=96;
  ph.rows[0].dynamics.pitchCents=-900;
  REQUIRE(renderFrozenPhrase(p,0,e,p.phrases[7]));
  CHECK(p.phrases[7].rows[0].dynamics.pitchCents==-1200);
  CHECK(ph.rows[0].dynamics.pitchCents==-900);
  touch::clearNote(p.phrases[7].rows[0]);
  CHECK_FALSE(p.phrases[7].rows[0].dynamics.any());
}

TEST_CASE("Evolve Pitch changes the actual sample cursor, preserves chop and resets at the next attack") {
  for (int kind:{0,1,2,3,4,5}) for (bool copy:{false,true}) {
    CAPTURE(kind); CAPTURE(copy);
    EvolveRig x;
    x.hit(0,0,false); x.hit(0,1,false);
    auto& inst=x.p.instruments[0];
    auto& a=inst.chip.sample;
    auto& ph=x.p.phrases[0];
    auto& row=ph.rows[0];
    auto& e=ph.evolve;
    e.select(0,true);
    e.pitchCents=1200; e.frozen=1; e.frozenTick=96;
    e.pitchDirection=kind==1 ? EvolveSettings::Down:EvolveSettings::Up;
    double rate=kind==1 ? .5:2.;
    int first=0;
    if (kind==2) {
      a.slice=sampleEncodeSlice(sliceModeLazy,128);
      for (int i=0;i<128;++i) a.sliceBounds[i]=i*3;
      REQUIRE(touch::writeChop(row,127,0,x.p.pitchTable.length));
      first=381;
    }
    if (kind==3) {
      a.slice=sampleEncodeSlice(sliceModeAuto,2);
      a.sliceBounds[1]=241;
      inst.transposeEnabled=1;
      x.p.chains[0].rows[0].transpose=1;
      first=241;
      row.note=0;
    }
    if (kind==4) {
      row.fx[0]={fxSPT,uint8_t(-12)};
      rate=1.;
      CHECK(evolvePitchEligible(x.p,row));
      CHECK_FALSE(evolveStartEligible(x.p,row));
    }
    if (kind==5) {
      e.startMs=20;
      first=160;
      a.fineTune=25;
      rate*=std::exp2(25./1200.);
    }
    if (copy) {
      REQUIRE(touch::saveEvolvedPhrase(x.p,0,0,0,0,e)==touch::UniqueResult::changed);
      const auto& dest=x.p.phrases[x.p.chains[0].rows[0].phrase];
      CHECK_FALSE(dest.evolve.enabled());
      CHECK(dest.rows[0].dynamics.pitchCents==(kind==1 ? -1200:1200));
      CHECK(dest.rows[0].note==row.note);
      CHECK_FALSE(row.dynamics.pitchCents);
    }
    x.begin();
    float stereo[128]{};
    REQUIRE(chipnomadRender(x.s.get(),stereo,64)==64);
    auto cursor=[&]{return x.s->sampleVoices[0][0]->playbackFrame();};
    CHECK(cursor()==doctest::Approx(first+64*rate));
    if (kind<2) {
      // Cross the next tick without retriggering. The next unselected
      // note must then start at the clean, unshifted rate in the same slot.
      x.ticks(1);
      CHECK(cursor()==doctest::Approx(314*rate));
      x.ticks(5);
      CHECK(cursor()==64.);
    }
  }
}

TEST_CASE("Evolve Pitch with Cycle, Age and Drift is block independent including delayed playback") {
  auto run=[](int cents,int block,bool copy) {
    EvolveRig x;
    x.hit(0,0,false); x.hit(0,1,false); x.hit(0,2,false);
    auto& ph=x.p.phrases[0];
    ph.cycle=5; ph.continueCycle=true;
    auto& e=ph.evolve;
    e.select(0,true); e.select(1,true);
    e.pitchCents=cents; e.frozen=1; e.frozenTick=96;
    x.p.instruments[0].chip.sample.age={70,0,0};
    x.p.grooveSettings.drift[0]={17,1,0,DriftSettings::Behind,0,DriftSettings::Hold};
    if (copy) REQUIRE(touch::saveEvolvedPhrase(x.p,0,0,0,0,e)==touch::UniqueResult::changed);
    x.begin();
    return x.ticks(226,block);
  };
  auto live=run(700,250,false);
  CHECK(bool(live!=run(0,250,false)));
  CHECK(bool(live==run(700,117,false)));
  CHECK(bool(live==run(700,181,true)));
}
}

namespace {
TEST_CASE_FIXTURE(EvolveRig,"Evolve Pitch CCT 27 reloads mixed settings, signed static hits and downgrades") {
  const char* path="build/tests/pitch27.cct";
  EvolveRig other;
  auto roundTrip=[&] {
    REQUIRE(projectSave(&p,path)==0);
    REQUIRE(projectLoad(&other.p,path)==0);
    std::ifstream in(path,std::ios::binary);
    return std::string(std::istreambuf_iterator<char>(in),{});
  };
  auto& ph=p.phrases[0];
  ph.length=128;
  hit(0,0,false); hit(0,127,false);
  auto& e=ph.evolve;
  e.select(0,true); e.select(127,true);
  e.pitchCents=1100; e.semitones=1; e.pitchDirection=EvolveSettings::Down;
  e.seed=65535; e.frozen=1; e.frozenTick=96;
  auto& loaded=other.p.phrases[0].evolve;
  REQUIRE(roundTrip().find("Module 27.0")!=std::string::npos);
  CHECK(loaded.pitchCents==1100);
  CHECK(loaded.pitchDirection==2);
  CHECK(loaded.semitones==1);
  CHECK(loaded.frozenTick==96);
  CHECK(loaded.selected(127));
  hit(1,0,false);
  auto& start=p.phrases[1].evolve;
  start.startMs=50; start.select(0,true);
  REQUIRE(renderFrozenPhrase(p,0,e,p.phrases[4]));
  auto& a=p.phrases[4].rows[0];
  auto& b=p.phrases[4].rows[127];
  a.dynamics.startMicros=2000;
  b.dynamics.pitchCents=321;
  b.timing=-2;
  e={};
  REQUIRE(roundTrip().find("Module 27.0")!=std::string::npos);
  CHECK(other.p.phrases[4].rows[0].dynamics.pitchCents==-1100);
  CHECK(other.p.phrases[4].rows[0].dynamics.startMicros==2000);
  CHECK(other.p.phrases[4].rows[127].dynamics.pitchCents==321);
  CHECK(other.p.phrases[4].rows[127].timing==-2);
  CHECK(other.p.phrases[1].evolve.startMs==50);
  start={};
  REQUIRE(roundTrip().find("Module 27.0")!=std::string::npos);
  a.dynamics.pitchCents=b.dynamics.pitchCents=0;
  REQUIRE(roundTrip().find("Module 26.0")!=std::string::npos);
  CHECK_FALSE(other.p.phrases[4].rows[127].dynamics.pitchCents);
  a.dynamics.startMicros=0;
  REQUIRE(roundTrip().find("Module 14.0")!=std::string::npos);
  std::remove(path);
}

TEST_CASE_FIXTURE(EvolveRig,"Evolve Pitch rejects invalid targets and static offsets without modifying the song") {
  const char* path="build/tests/bad-pitch27.cct";
  p.instruments[0].chip.sample.frameCount=0;
  hit(0,0,false);
  auto& ph=p.phrases[0];
  ph.evolve.pitchCents=800;
  ph.evolve.pitchDirection=1; ph.evolve.semitones=1; ph.evolve.select(0,true);
  ph.rows[0].dynamics.pitchCents=-1200;
  REQUIRE(projectSave(&p,path)==0);
  std::ifstream in(path,std::ios::binary);
  const std::string text(std::istreambuf_iterator<char>(in),{});
  REQUIRE(text.find("# ChooChooTracker Module 27.0")==0);
  auto pitch=text.find("800 1 1 -",text.find("## AMBR evolve "));
  auto fixed=text.find("-1200",text.find(" hit="));
  REQUIRE(pitch!=std::string::npos);
  REQUIRE(fixed!=std::string::npos);
  EvolveRig other;
  REQUIRE(projectLoad(&other.p,path)==0);
  const auto before=other.p.phrases[0];
  auto invalid=[&](size_t pos,size_t length,const char* value) {
    std::ofstream(path,std::ios::binary)<<std::string(text).replace(pos,length,value);
    CHECK(projectLoad(&other.p,path)!=0);
    CHECK(std::memcmp(&before,&other.p.phrases[0],sizeof(Phrase))==0);
  };
  for (auto v:{"-1201","1201","0x20","","-","1.5","888888"}) invalid(fixed,5,v);
  for (auto v:{"800 3 0","800 1 2","701 1 1","80011","0 1 1","-50 0 0","1201 1 0","0 0 0"})
    invalid(pitch,7,v);
  invalid(text.find("27.0"),4,"26.0");
  std::remove(path);
}
}

namespace {
TEST_CASE_FIXTURE(EvolveRig,"Evolve Pitch draft changes the next hit only and keeps other tracks intact") {
  hit(0,0,false); hit(1,0,false);
  auto draft=p.phrases[0];
  auto& e=draft.evolve;
  e.select(0,true);
  e.pitchCents=1200; e.frozen=1; e.frozenTick=96;
  begin(); ticks(96);
  auto send=[&] { REQUIRE(chipnomadQueueRhythmPreview(s.get(),0,draft,p.grooveSettings)); };
  auto cursor=[&](int t=0) { return s->sampleVoices[t][0]->playbackFrame(); };
  e.pitchDirection=EvolveSettings::Down;
  send(); ticks(1);
  CHECK(cursor()==125);
  CHECK(cursor(1)==250);
  e.pitchDirection=EvolveSettings::Up;
  send(); ticks(1);
  CHECK(cursor()==250);
  ticks(95,87);
  CHECK(cursor()==500);
  CHECK(cursor(1)==250);
  e.bypass=1;
  send(); ticks(96);
  CHECK(cursor()==250);
  e.bypass=0;
  send(); ticks(96);
  CHECK(cursor()==500);
  CHECK_FALSE(p.phrases[0].evolve.enabled());
  REQUIRE(chipnomadQueueProjectRefresh(s.get()));
  ticks(96);
  CHECK(cursor()==250);
}
}

#include "interaction.h"
namespace {
TEST_CASE_FIXTURE(EvolveRig,"Interaction resolves all track pairs in frame order") {
  auto& g=p.grooveSettings;
  REQUIRE(p.tracksCount==8);
  for (int a=0;a<8;++a) for (int b=0;b<8;++b) {
    CHECK(g.canInteract(b,a+1,8)==(a!=b));
    if (a==b) continue;
    g.interaction[b]={uint8_t(a+1),80,3};
    CHECK_FALSE(g.canInteract(a,b+1,8));
    for (int dt:{-1,0,1,480}) {
      InteractionEngine engine;
      engine.begin(p,1500);
      engine.collect(a,500,100,1,1);
      engine.collect(b,500+dt,100,.5f,.5f);
      float actual=.5f;
      engine.finish(g,[&](int t,float value){ CHECK(t==b); actual=value; });
      const double factor=dt<0 ? 1:1-.4*100/127*(1.-dt/72000.);
      CHECK(actual==doctest::Approx(.5*factor));
    }
    g.interaction[b]={};
  }
}
TEST_CASE_FIXTURE(EvolveRig,"Interaction accumulates once per onset and recovers in beats in both track orders") {
  int src=0;
  SUBCASE("forward") {}
  SUBCASE("reverse") { src=1; }
  const int dst=1-src;
  p.grooveSettings.interaction[dst]={uint8_t(src+1),80,3};
  for (int i=0;i<4;i++) { hit(src,i,false); hit(dst,i,false); }
  hit(dst,7,false);hit(dst,11,false);
  begin();
  int now=0;
  double m=0;
  for (int i:{0,1,2,3,7,11}) {
    ticks(i*6+1-now,113);
    now=i*6+1;
    if (i<4) { m*=.875; m+=50./127*(1-m); }
    const double factor=1.-.8*m*(i==11 ? 0:i==7 ? .5:1.);
    CHECK(gain(src)==doctest::Approx(1));
    CHECK(gain(dst)==doctest::Approx(factor));
    CHECK(chipnomadGetPlaybackStatus(s.get())->interactionLevel[dst]==int(factor*100+.5)+1);
    CHECK(p.phrases[dst].rows[i].volume==100);
  }
  chipnomadQueuePlaybackStop(s.get());
  float stop[500]{};
  chipnomadRender(s.get(),stop,250);
  CHECK(chipnomadGetPlaybackStatus(s.get())->interactionLevel[dst]==0);
  REQUIRE(chipnomadQueuePlaybackStartSong(s.get(),0,0,1));
  ticks(1);
  CHECK(gain(dst)==doctest::Approx(1.-40./127));
}
TEST_CASE_FIXTURE(EvolveRig,"Interaction ignores muted sources, suppressed Activity, row FX and late attacks") {
  hit(0,0,false);hit(1,0,false);
  p.grooveSettings.interaction[1]={1,100,0};
  SUBCASE("source muted") {
    begin();
    uint8_t enabled[PROJECT_MAX_TRACKS]={0,1};
    REQUIRE(chipnomadQueueTrackEnabled(s.get(),enabled));
    ticks(1);
  }
  SUBCASE("skipped source") {
    hit(0,4,false); hit(1,4,false);
    auto& ph=p.phrases[0];
    ph.rows[4].volume=60;
    auto& e=ph.evolve;
    e.select(0,true); e.select(4,true); e.activity=50; e.frozen=1; e.frozenTick=96;
    begin();ticks(25);
    CHECK(s->playbackState.tracks[0].liveStep==0);
  }
  SUBCASE("earlier receiver") {
    // Row zero is a simultaneous transport launch. Test a scheduled
    // pair later in the phrase after the first pair has fully recovered.
    hit(0,2,false); hit(1,2,false);
    p.phrases[0].rows[2].dynamics.micros=10000;
    begin();ticks(14,53);
  }
  SUBCASE("non-slice FX") {
    p.phrases[0].rows[0].fx[0].command=fxVOL;
    p.phrases[0].rows[0].fx[0].value=60;
    begin();ticks(1);
  }
  CHECK(gain(1)==doctest::Approx(1));
}
TEST_CASE_FIXTURE(EvolveRig,"Interaction bypass and Cancel preserve history and Apply hands the preview over") {
  for(int i=0;i<6;i++) {hit(0,i,false);hit(1,i,false);}
  InteractionLink link{1,80,3};
  begin();
  chipnomadInteractionPreview(s.get(),1,link);
  ticks(1);CHECK(gain(1)==doctest::Approx(1.-40./127));
  chipnomadInteractionPreview(s.get(),1,link,true);
  ticks(6);CHECK(gain(1)==doctest::Approx(1));
  CHECK_FALSE(p.grooveSettings.interaction[1].source);
  p.grooveSettings.interaction[1]=link;
  chipnomadInteractionPreview(s.get(),1,link,false,true);
  REQUIRE(chipnomadQueueProjectRefresh(s.get()));
  ticks(6);CHECK(gain(1)==doctest::Approx(.429306).epsilon(.0001));
  chipnomadInteractionPreview(s.get(),1,{});
  ticks(6);CHECK(gain(1)==doctest::Approx(1));
  chipnomadInteractionPreview(s.get(),-1,{});
  ticks(6);CHECK(gain(1)<.38f);
  p.grooveSettings.interaction[1]={};
  REQUIRE(chipnomadQueueProjectRefresh(s.get()));
  ticks(6);CHECK(gain(1)==doctest::Approx(1));
}
TEST_CASE_FIXTURE(EvolveRig,"Interaction CCT 28 validates the graph, preserves Pitch and downgrades") {
  const char* path="build/tests/interaction28.cct";
  EvolveRig other;
  auto roundTrip=[&] {
    REQUIRE(projectSave(&p,path)==0);
    REQUIRE(projectLoad(&other.p,path)==0);
    std::ifstream in(path,std::ios::binary);
    return std::string(std::istreambuf_iterator<char>(in),{});
  };
  auto& g=p.grooveSettings;
  const auto original=roundTrip();
  g.interaction[1]={1,80,3};
  const auto file=roundTrip();
  REQUIRE(file.find("Module 28.0")!=std::string::npos);
  const std::string tag="## AMBR interaction 1 1 80 3";
  const auto pos=file.find(tag);
  REQUIRE(pos!=std::string::npos);
  for (auto bad:{"","1 2 80 3","1 9 80 3","8 1 80 3","1 1 101 3","1 1 80 5",
                 "1 1 80 3x","1 1 80 3\n## AMBR interaction 1 3 80 4",
                 "1 1 80 3\n## AMBR interaction 0 2 80 4","1 1 80 3\n## AMBR interaction 2 2 80 4"}) {
    auto copy=file;
    copy.replace(pos,tag.size(),*bad ? std::string("## AMBR interaction ")+bad:"");
    std::ofstream(path,std::ios::binary)<<copy;
    REQUIRE(projectLoad(&other.p,path)!=0);
    REQUIRE(other.p.grooveSettings.interaction[1]==g.interaction[1]);
  }
  g.interaction[1]={};
  REQUIRE(roundTrip()==original);
  CHECK_FALSE(other.p.grooveSettings.interaction[1].source);
  hit(0,0,false);
  p.phrases[0].rows[0].dynamics.pitchCents=-121;
  g.interaction[1]={1,100,4};g.interaction[7]={1,0,0};
  REQUIRE(roundTrip().find("Module 28.0")!=std::string::npos);
  CHECK(other.p.grooveSettings.interaction[7]==g.interaction[7]);
  CHECK(other.p.phrases[0].rows[0].dynamics.pitchCents==-121);
  g.interaction[1]=g.interaction[7]={};
  CHECK(roundTrip().find("Module 27.0")!=std::string::npos);
  std::remove(path);
}
}

#include "track_bounce.h"
#include "insert_fx.h"
namespace {
TEST_CASE("Interaction survives isolated WAV stems and live track bounce without source bleed") {
  auto measure=[](bool linked,bool bounce,bool activity=false) {
    EvolveRig x;
    x.p.tracksCount=2;
    x.hit(0,0,false); x.hit(1,0,false);
    if (activity) {
      x.hit(1,8,false);
      x.p.phrases[1].rows[0].volume=40;
    }
    if (linked) x.p.grooveSettings.interaction[1]={1,80,3,uint8_t(activity)};
    if (bounce) {
      x.begin();
      trackBounceStart(1);
      x.ticks(2);
      int16_t samples[1000]{};
      int n=trackBouncePop(samples,1000);
      trackBounceStop();
      REQUIRE(n>0);
      return int(*std::max_element(samples,samples+n));
    }
    ExporterWAV out("build/tests/interaction-stem",&x.p,0,48000,16,1.f,true);
    int guard=0;
    while (out.next()!=-1) REQUIRE(++guard<60);
    REQUIRE(out.finish()==0);
    std::remove("build/tests/interaction-stem-01.wav");
    const char* path="build/tests/interaction-stem-02.wav";
    InstrumentSample wav{};
    char error[128]{};
    REQUIRE(sampleLoadWav16(path,&wav,error,sizeof(error))==0);
    std::remove(path);
    std::unique_ptr<int16_t,decltype(&std::free)> pcm(wav.data,std::free);
    REQUIRE(wav.frameCount>0);
    if (activity) {
      REQUIRE(wav.frameCount>2000);
      auto* tail=wav.data+wav.channels*2000;
      CHECK(*std::max_element(tail,wav.data+wav.channels*wav.frameCount)>0);
      return int(*std::max_element(wav.data,tail));
    }
    return int(*std::max_element(wav.data,wav.data+wav.channels*wav.frameCount));
  };
  for (bool bounce:{true,false}) {
    CAPTURE(bounce);
    const int dry=measure(false,bounce),wet=measure(true,bounce);
    REQUIRE(dry>0);
    CHECK(double(wet)/dry==doctest::Approx(1.-40./127).epsilon(.005));
    CHECK(measure(false,bounce,true)>0);
    CHECK(measure(true,bounce,true)==0);
  }
}

TEST_CASE("Interaction combines with Evolve, Cycle, Age and Drift independently of render block size") {
  auto run=[](bool enabled,int block,bool bypass=false) {
    EvolveRig x;
    for (int t=0;t<2;t++) {
      auto& ph=x.p.phrases[t];
      ph.cycle=5; ph.continueCycle=true;
      for (int i=0;i<4;i++) x.hit(t,i);
    }
    x.p.instruments[0].chip.sample.age={70,0,0};
    auto& g=x.p.grooveSettings;
    g.drift[0]={17,1,0,DriftSettings::Behind,0,DriftSettings::Hold};
    g.links[1]={1,80};
    if (enabled) g.interaction[1]={1,80,3};
    x.begin();
    if (bypass) chipnomadInteractionPreview(x.s.get(),1,g.interaction[1],true);
    return x.ticks(205,block);
  };
  const auto dry=run(false,250);
  CHECK(bool(dry==run(true,250,true)));
  const auto wet=run(true,250);
  CHECK(bool(dry!=wet));
  CHECK(bool(wet==run(true,113)));
}
TEST_CASE_FIXTURE(EvolveRig,"Interaction handles chop 128 and preserves resolved Evolve input on both tracks") {
  for (int t=0;t<2;++t) hit(t,0,false);
  p.grooveSettings.interaction[1]={1,80,3};
  SUBCASE("chop 128 on both tracks") {
    auto& a=p.instruments[0].chip.sample;
    a.slice=sampleEncodeSlice(sliceModeAuto,128);
    for (int i=1;i<128;++i) a.sliceBounds[i]=i*5;
    for(int t=0;t<2;t++) p.phrases[t].rows[0].fx[0]={fxSLI,128};
    begin();ticks(1);
    CHECK(gain(1)==doctest::Approx(1.-40./127));
  }
  SUBCASE("source and target retain one copy of their own frozen trim") {
    for (int t=0;t<2;++t) {
      auto& row=p.phrases[t].rows[0];
      row.dynamics.input=100;row.dynamics.gain=32768;
      row.volume=row.dynamics.level();
    }
    begin();ticks(1);
    double trim=32768./65535;
    CHECK(gain(0)==doctest::Approx(trim));
    CHECK(gain(1)==doctest::Approx(trim*(1.-40./127*trim)));
  }
}
}

namespace {
TEST_CASE("Interaction Activity leaves tails, note EQ and Age as an empty row in both track orders") {
  auto run=[](int dst,bool linked,int block) {
    EvolveRig x;
    const int src=1-dst;
    auto& a=x.p.instruments[0].chip.sample;
    a.age={100,0,0};
    insertSelect(&x.p.trackInserts[dst][0],insertDistortion);
    a.frameCount=14000;
    free(a.data);
    a.data=static_cast<int16_t*>(malloc(a.frameCount*sizeof(int16_t)));
    REQUIRE(a.data);
    std::fill_n(a.data,a.frameCount,4096);
    x.hit(dst,0,false); x.hit(dst,8,false);
    x.hit(src,2,false);
    if (linked) {
      x.hit(dst,2,false);
      auto& row=x.p.phrases[dst].rows[2];
      row.volume=40;
      row.noteEQ.hz[0]=300;
      x.p.grooveSettings.interaction[dst]={uint8_t(src+1),100,3,1};
    }
    x.begin();
    auto out=x.ticks(30,block);
    auto& track=x.s->playbackState.tracks[dst];
    CHECK(track.liveStep==0);
    CHECK(track.note.volume==100);
    CHECK(track.soundingEQ.hz[0]!=300);
    CHECK(std::abs(out[2*5000])>.001f);
    if (linked) CHECK(chipnomadGetPlaybackStatus(x.s.get())->interactionDecision[dst]==InteractionLink::rest);
    x.ticks(19,block);
    CHECK(track.liveStep==8);
    CHECK(x.gain(dst)==doctest::Approx(1));
    return std::make_pair(out,x.s->sampleVoices[dst][0]->ageAtAttack());
  };
  for(int dst:{0,1}) {
    const auto reference=run(dst,false,250);
    CHECK(bool(reference==run(dst,true,250)));
    CHECK(bool(reference==run(dst,true,113)));
  }
}

TEST_CASE("Interaction Activity follows exact onset order without moving target timing") {
  for(int dst:{0,1}) for(int offset:{-125,0,125}) {
    EvolveRig x;
    const int src=1-dst;
    x.hit(src,2,false);x.hit(dst,2,false);x.hit(dst,6,false);
    x.p.phrases[dst].rows[2].volume=40;
    x.p.phrases[dst].rows[2].dynamics.micros=offset;
    x.p.grooveSettings.interaction[dst]={uint8_t(src+1),80,3,1};
    x.begin();
    x.ticks(14,79);
    const auto* reading=chipnomadGetPlaybackStatus(x.s.get());
    CHECK(reading->interactionDecision[dst]==(offset<0 ? InteractionLink::played:InteractionLink::rest));
    CHECK(x.s->playbackState.tracks[dst].liveStep==(offset<0 ? 2:-1));
    CHECK(x.s->playbackState.tracks[src].liveStep==2);
  }
}

TEST_CASE("Interaction Activity matches the study and Evolve cannot lose its last hit") {
  EvolveRig x;
  for (int i=0;i<8;i++) { x.hit(1,i,false); if (i<4) x.hit(0,i,false); }
  x.p.grooveSettings.interaction[1]={1,80,3,1};
  x.begin();
  for (int i=0;i<8;i++) {
    x.ticks(i ? 6:1);
    CHECK(x.s->playbackState.tracks[1].liveStep==i-i%2);
    CHECK(x.gain(1)==doctest::Approx(1));
    CHECK(chipnomadGetPlaybackStatus(x.s.get())->interactionDecision[1]==
          (i%2 ? InteractionLink::rest:InteractionLink::played));
  }
  EvolveRig y;
  for (int i=0;i<2;i++) { y.hit(0,i,false); y.hit(1,i); }
  auto& e=y.p.phrases[1].evolve;
  e.velocity=75;e.activity=50;e.activityMode=1;e.frozen=1;e.frozenTick=96;
  y.p.grooveSettings.interaction[1]={1,100,3,1};
  y.begin();
  for (int lap=0;lap<3;++lap) {
    y.ticks(lap ? 90:1);
    CHECK(y.s->playbackState.tracks[1].liveStep!=0);
    y.ticks(6);
    CHECK(y.s->playbackState.tracks[1].liveStep==1);
    CHECK(chipnomadGetPlaybackStatus(y.s.get())->interactionDecision[1]==InteractionLink::played);
  }
}
}

TEST_CASE_FIXTURE(EvolveRig,"Interaction Activity never consumes inherited state or changes independent tracks") {
  p.grooveSettings.interaction[1]={1,100,4,1};
  p.grooveSettings.interaction[2]={1,100,4,1};
  p.song[0][2]=2;
  chainClear(&p.chains[2]);p.chains[2].rows[0].phrase=2;
  phraseClear(&p.phrases[2]);
  for (int i=0;i<4;i++) hit(0,i,false);
  for (int t:{1,2}) {
    hit(t,0,false);hit(t,1,false);hit(t,3,false);
    p.phrases[t].rows[1].volume=40;
  }
  hit(1,2,false);
  p.phrases[1].rows[2].instrument=EMPTY_VALUE_8;
  p.phrases[1].rows[2].volume=EMPTY_VALUE_16;
  begin();ticks(7);
  CHECK(s->playbackState.tracks[1].liveStep==1);
  CHECK(s->playbackState.tracks[2].liveStep==0);
  ticks(6);
  CHECK(s->playbackState.tracks[1].note.volume==40);
  CHECK(s->playbackState.tracks[1].liveStep==2);
}

TEST_CASE_FIXTURE(EvolveRig,"Interaction Activity consumes an early rest across Chain boundaries once") {
  p.grooveSettings.interaction[1]={1,100,4,1};
  hit(0,15,false);
  hit(1,0,false);hit(1,8,false);
  p.phrases[1].rows[0].timing=-2;
  p.phrases[1].rows[0].volume=40;
  p.chains[1].rows[1].phrase=1;
  begin();ticks(95,81);
  auto& track=s->playbackState.tracks[1];
  CHECK(track.liveStep==8);
  CHECK(chipnomadGetPlaybackStatus(s.get())->interactionDecision[1]==InteractionLink::rest);
  ticks(3,81);
  CHECK(track.chainRow==1);
  CHECK(track.liveStep==8);
  CHECK(track.liveChain==0);
  ticks(47);
  CHECK(track.liveChain==1);
}

TEST_CASE("Interaction Activity respects late source timing, source rests, mute and trim") {
  for (int mode=0;mode<6;mode++) {
    CAPTURE(mode);
    EvolveRig x;
    x.p.grooveSettings.interaction[1]={1,80,3,1};
    x.hit(0,2,false);
    x.hit(1,2,false);x.hit(1,5,false);
    x.p.phrases[1].rows[2].volume=70;
    auto& row=x.p.phrases[0].rows[2];
    if (mode==1) row.dynamics.micros=10000;
    if (mode==2) row.dynamics.rest=1;
    if (mode==3) {
      row.dynamics.input=100;row.dynamics.gain=32768;
      row.volume=row.dynamics.level();
    }
    if (mode==4) {
      auto& e=x.p.phrases[0].evolve;
      e.select(2,true);e.velocity=75;e.frozen=1;e.frozenTick=96;
    }
    x.begin();
    if (mode==5) {
      uint8_t enabled[PROJECT_MAX_TRACKS]={0,1};
      REQUIRE(chipnomadQueueTrackEnabled(x.s.get(),enabled));
    }
    x.ticks(14,101);
    CHECK(x.s->playbackState.tracks[1].liveStep==(mode ? 2:-1));
    CHECK(chipnomadGetPlaybackStatus(x.s.get())->interactionDecision[1]==
          (mode ? InteractionLink::played:InteractionLink::rest));
  }
}

TEST_CASE("Interaction Activity handles chop 128, preview, bypass, cancel and apply") {
  EvolveRig x;
  auto& a=x.p.instruments[0].chip.sample;
  a.slice=sampleEncodeSlice(sliceModeAuto,128);
  for (int i=1;i<128;i++) a.sliceBounds[i]=i*5;
  for (int i=0;i<8;i++) {
    x.hit(0,i,false);x.hit(1,i,false);
    auto& row=x.p.phrases[1].rows[i];
    REQUIRE(touch::writeChop(row,(i%2) ? 127:0,0,x.p.pitchTable.length));
    row.volume=(i%2) ? 40:127;
  }
  x.begin();
  const InteractionLink link{1,100,3,1};
  chipnomadInteractionPreview(x.s.get(),1,link);
  x.ticks(7);
  auto& t=x.s->playbackState.tracks[1];
  REQUIRE(t.liveStep==0);
  chipnomadInteractionPreview(x.s.get(),1,link,true);
  x.ticks(12);CHECK(t.liveStep==3);
  chipnomadInteractionPreview(x.s.get(),-1,{});
  x.ticks(12);CHECK(t.liveStep==5);
  CHECK_FALSE(x.p.grooveSettings.interaction[1].source);
  x.p.grooveSettings.interaction[1]=link;
  chipnomadInteractionPreview(x.s.get(),1,link,false,true);
  REQUIRE(chipnomadQueueProjectRefresh(x.s.get()));
  x.ticks(12);CHECK(t.liveStep==6);
}

TEST_CASE("Interaction Activity with linked Drift, Age and Cycle is block independent") {
  auto run=[](int block,int mode) {
    EvolveRig x;
    auto& g=x.p.grooveSettings;
    for (int i=0;i<5;i++) {
      x.hit(0,i,false);x.hit(1,i,false);
      x.p.phrases[1].rows[i].volume=(i%2) ? 40:127;
    }
    x.p.phrases[1].cycle=5;x.p.phrases[1].continueCycle=true;
    x.p.instruments[0].chip.sample.age={70,0,0};
    g.drift[0]={17,1,0,DriftSettings::Behind,0,DriftSettings::Hold};
    g.links[1]={1,100};
    if (mode) g.interaction[1]={1,uint8_t(mode==2 ? 0:80),3,1};
    x.begin();
    if (mode==3) chipnomadInteractionPreview(x.s.get(),1,g.interaction[1],true);
    return x.ticks(205,block);
  };
  const auto dry=run(250,0);
  CHECK(bool(dry==run(250,2)));
  CHECK(bool(dry==run(250,3)));
  const auto wet=run(250,1);
  CHECK(bool(wet!=dry));
  CHECK(bool(wet==run(113,1)));
}

TEST_CASE_FIXTURE(EvolveRig,"Interaction Activity CCT 29 keeps mixed links and returns to the original bytes") {
  const char* path="build/tests/interaction29.cct";
  EvolveRig other;
  auto roundTrip=[&] {
    REQUIRE(projectSave(&p,path)==0);
    REQUIRE(projectLoad(&other.p,path)==0);
    std::ifstream in(path,std::ios::binary);
    return std::string(std::istreambuf_iterator<char>(in),{});
  };
  auto& g=p.grooveSettings;
  hit(0,0,false);hit(1,1,false);
  p.phrases[0].rows[0].dynamics.pitchCents=44;
  g.interaction[7]={1,60,2,0};
  const auto old=roundTrip();
  REQUIRE(old.find("Module 28.0")!=std::string::npos);
  g.interaction[1]={1,90,4,1};
  const auto active=roundTrip();
  CHECK(active.find("Module 29.0")!=std::string::npos);
  const std::string tag="## AMBR interaction 1 1 90 4 1";
  auto i=active.find(tag);
  REQUIRE(i!=std::string::npos);
  CHECK(other.p.grooveSettings.interaction[1]==g.interaction[1]);
  CHECK(other.p.grooveSettings.interaction[7]==g.interaction[7]);
  CHECK(other.p.phrases[0].rows[0].dynamics.pitchCents==44);
  for(auto suffix:{""," 2"," 0"," 1 0"," -1"," 10"," 1x"}) {
    auto copy=active;
    copy.replace(i+tag.size()-2,2,suffix);
    std::ofstream(path,std::ios::binary)<<copy;
    CHECK(projectLoad(&other.p,path)!=0);
    REQUIRE(other.p.grooveSettings.interaction[1]==g.interaction[1]);
  }
  g.interaction[1]={};
  CHECK(roundTrip()==old);
  CHECK_FALSE(other.p.grooveSettings.interaction[1].source);
  CHECK_FALSE(other.p.grooveSettings.interaction[7].activity);
  g.interaction[7]={};
  CHECK(roundTrip().find("Module 27.0")!=std::string::npos);
  std::remove(path);
}

TEST_CASE_FIXTURE(EvolveRig,"Interaction Activity ranks up to 128 hits and protects a single Cycle hit") {
  p.grooveSettings.interaction[1]={1,100,4,1};
  auto& ph=p.phrases[1];
  ph.length=128;
  hit(0,0,false);
  for (int i=0;i<128;++i) hit(1,i,false);
  ph.rows[0].volume=20;
  ph.rows[127].volume=127;
  SUBCASE("one reachable hit, including an edited Cycle") {
    ph.cycle=1;
    begin();ticks(1);
    auto& t=s->playbackState.tracks[1];
    CHECK(t.liveStep==0);
    CHECK(chipnomadGetPlaybackStatus(s.get())->interactionDecision[1]==InteractionLink::needTwo);
    ph.cycle=0;
    REQUIRE(chipnomadQueueProjectRefresh(s.get()));
    // At 6 ticks the source memory can rest 47 of 128 positions.
    // The second hit is near the middle of the tie break, the fourth
    // near the last quarter (41 positions still rest at tick 18).
    ticks(6);
    CHECK(t.liveStep==1);
    CHECK(chipnomadGetPlaybackStatus(s.get())->interactionDecision[1]==InteractionLink::played);
    ticks(12);
    CHECK(t.liveStep==2);
    CHECK(chipnomadGetPlaybackStatus(s.get())->interactionDecision[1]==InteractionLink::rest);
  }
  SUBCASE("full phrase with multiple source wraps") {
    begin();ticks(1);
    CHECK(s->playbackState.tracks[1].liveStep==-1);
    ticks(6*127,113);
    CHECK(s->playbackState.tracks[1].liveStep==127);
    CHECK(chipnomadGetPlaybackStatus(s.get())->interactionDecision[1]==InteractionLink::played);
  }
}

#include "phrase_memory.h"
namespace {
void memoryOn(Phrase& ph) {
  auto& e=ph.evolve;
  e.memory=60; e.healing=2;
  for (int i=0;i<ph.steps();++i) if(ph.rows[i].instrument==0) e.select(i,true);
}
TEST_CASE_FIXTURE(EvolveRig,"Memory follows actual Activity rests by row on the same instrument") {
  for (int i:{0,8}) hit(1,i,false);
  memoryOn(p.phrases[1]);
  hit(0,8,false);
  phraseClear(&p.phrases[2]);
  for (int i=0;i<8;i++) {
    p.chains[0].rows[i].phrase=(i==4 || i==5) ? 0:2;
    p.chains[1].rows[i].phrase=1;
  }
  p.grooveSettings.interaction[1]={1,80,0,1};
  begin();
  for (int lap=0;lap<8;lap++) {
    CAPTURE(lap);
    ticks(lap ? 48:1,113);
    CHECK(gain(1)==doctest::Approx(1-.15*std::min(lap,4)));
    ticks(48,79);
    if(lap==4 || lap==5) {
      CHECK(s->playbackState.tracks[1].liveStep==0);
      CHECK(read(1).memoryRow==1);
    } else {
      CHECK(s->playbackState.tracks[1].liveStep==8);
      CHECK(gain(1)==doctest::Approx(1-.15*(lap>=6 ? lap-4:lap)));
      CHECK(read(1).memoryRow==9);
      if (lap==6) {
        CHECK(read(1).memoryLoad[0]==240);
        CHECK(read(1).memoryLoad[8]==120);
        CHECK(read(1).memoryLevel==70);
      }
    }
  }
  chipnomadQueuePlaybackStop(s.get());
  float stop[500]{};
  chipnomadRender(s.get(),stop,250);
  REQUIRE(chipnomadQueuePlaybackStartSong(s.get(),0,0,1));
  ticks(1);
  CHECK(gain(1)==doctest::Approx(1));
}

TEST_CASE("Memory respects Cycle reset seams, early starts and continued phase") {
  for (bool carry:{false,true}) for (int timing:{-2,0,2}) {
    CAPTURE(carry); CAPTURE(timing);
    EvolveRig x;
    auto& ph=x.p.phrases[0];
    ph.cycle=5; ph.continueCycle=carry;
    x.hit(0,0,false);
    ph.rows[0].timing=timing;
    memoryOn(ph);
    x.begin();
    int hits=0;
    for(int i=0;i<38;i++) {
      x.ticks(i ? 6:4,97);
      if ((carry ? i:i%16)%5==0) {
        CHECK(x.gain()==doctest::Approx(1.-.15*std::min(hits,4)));
        ++hits;
      }
    }
  }
}

TEST_CASE_FIXTURE(EvolveRig,"Memory stays independent per track and heals over other phrases") {
  hit(0,0,false);
  memoryOn(p.phrases[0]);
  phraseClear(&p.phrases[2]);
  for (int i=0;i<7;i++) {
    p.chains[0].rows[i].phrase=i==4 || i==5 ? 2:0;
    p.chains[1].rows[i].phrase=i==6 ? 0:2;
  }
  begin();ticks(6*96+1,119);
  CHECK(gain()==doctest::Approx(.7));
  CHECK(gain(1)==doctest::Approx(1));
}

TEST_CASE_FIXTURE(EvolveRig,"Memory previews are live and Bypass and Cancel preserve the saved history") {
  hit(0,0,false);
  memoryOn(p.phrases[0]);
  begin();ticks(1);
  auto draft=p.phrases[0];
  draft.evolve.memory=40; draft.evolve.bypass=1;
  REQUIRE(chipnomadQueueRhythmPreview(s.get(),0,draft,p.grooveSettings));
  ticks(96); CHECK(gain()==doctest::Approx(1));
  draft.evolve.bypass=0;
  REQUIRE(chipnomadQueueRhythmPreview(s.get(),0,draft,p.grooveSettings));
  ticks(96); CHECK(gain()==doctest::Approx(.8));
  REQUIRE(chipnomadQueueProjectRefresh(s.get()));
  ticks(96); CHECK(gain()==doctest::Approx(.55));
  p.phrases[0].evolve={};
  REQUIRE(chipnomadQueueProjectRefresh(s.get()));
  ticks(96); CHECK(gain()==doctest::Approx(1));
  memoryOn(p.phrases[0]);
  REQUIRE(chipnomadQueueProjectRefresh(s.get()));
  ticks(96); CHECK(gain()==doctest::Approx(1));
}
}

namespace {
TEST_CASE_FIXTURE(EvolveRig,"Memory CCT 30 saves frozen rows, mixed links and strictly validates the payload") {
  const char* path="build/tests/memory30.cct";
  EvolveRig other;
  auto roundTrip=[&] {
    REQUIRE(projectSave(&p,path)==0);
    REQUIRE(projectLoad(&other.p,path)==0);
    std::ifstream in(path,std::ios::binary);
    return std::string(std::istreambuf_iterator<char>(in),{});
  };
  auto& ph=p.phrases[0];
  ph.length=128;
  hit(0,0,false);hit(0,127,false);hit(1,1);
  p.phrases[1].evolve.frozen=1;
  memoryOn(ph);
  auto& e=ph.evolve;
  CHECK(roundTrip().find("Module 30.0")!=std::string::npos);
  CHECK(other.p.phrases[0].evolve.memory==60);
  CHECK(other.p.phrases[1].evolve.frozen);
  auto& g=p.grooveSettings;
  g.interaction[7]={1,60,2,0};
  g.interaction[1]={1,90,4,1};
  e={};
  auto base=roundTrip();
  CHECK(base.find("Module 29.0")!=std::string::npos);
  memoryOn(ph);
  e.frozen=1;e.heldLoad[0]=240;e.heldLoad[127]=15;
  const auto text=roundTrip();
  const auto& saved=other.p.phrases[0].evolve;
  CHECK(saved.frozen);
  CHECK(saved.heldLoad[0]==240);
  CHECK(saved.heldLoad[127]==15);
  CHECK(saved.healing==2);
  CHECK(other.p.grooveSettings.interaction[1]==g.interaction[1]);
  CHECK(other.p.grooveSettings.interaction[7]==g.interaction[7]);
  const std::string prefix=" 60 2 F000";
  auto i=text.find(prefix);
  REQUIRE(i!=std::string::npos);
  for(auto bad:{" 76 2 F000"," 60 5 F000"," 60 2 F100"," 60 2 F001"," 60 2 F00"," 60 2 G000"," 00 0 F000"}) {
    auto copy=text;
    copy.replace(i,prefix.size(),bad);
    std::ofstream(path,std::ios::binary)<<copy;
    CHECK(projectLoad(&other.p,path)!=0);
    CHECK(saved.heldLoad[127]==15);
  }
  e={};
  CHECK(roundTrip()==base);
  std::remove(path);
}

TEST_CASE_FIXTURE(EvolveRig,"Memory frozen chop 128 and Save as Phrase retain the last audible level") {
  auto& a=p.instruments[0].chip.sample;
  a.slice=sampleEncodeSlice(sliceModeAuto,128);
  for (int i=1;i<128;++i) a.sliceBounds[i]=i*5;
  auto& ph=p.phrases[0];
  hit(0,0,false);hit(0,1,false);
  ph.rows[0].fx[0]={fxSLI,128};
  memoryOn(ph);
  auto& e=ph.evolve;
  e.select(1,false);
  begin();ticks(193);
  CHECK(gain()==doctest::Approx(.7));
  const auto state=read();
  REQUIRE(state.memoryLoad[0]==120);
  e.frozen=1;
  std::copy_n(state.memoryLoad,PHRASE_STEPS,e.heldLoad);
  REQUIRE(chipnomadQueueProjectRefresh(s.get()));
  ticks(6);CHECK(gain()==doctest::Approx(1));
  ticks(90+192);CHECK(gain()==doctest::Approx(.7));
  Phrase printed;
  REQUIRE(renderFrozenPhrase(p,0,e,printed));
  CHECK_FALSE(printed.evolve.enabled());
  CHECK(printed.rows[0].trim()==doctest::Approx(.7).epsilon(.0001));
  CHECK(printed.rows[0].fx[0].value==128);
  CHECK(printed.rows[1].volume==100);
  CHECK(ph.rows[0].volume==100);
  e.frozen=0;
  REQUIRE(chipnomadQueueProjectRefresh(s.get()));
  ticks(96);CHECK(gain()==doctest::Approx(.7));
  ticks(96);CHECK(gain()==doctest::Approx(.55));
}

TEST_CASE("Memory linked Drift is independent of audio block boundaries and non-destructive") {
  auto run=[](int block,bool memory,bool bypass) {
    EvolveRig x;
    auto& g=x.p.grooveSettings;
    for (int t:{0,1}) {
      x.hit(t,0,false);
      auto& ph=x.p.phrases[t];
      ph.cycle=5;ph.continueCycle=true;
      if (memory) { memoryOn(ph);ph.evolve.bypass=bypass; }
    }
    g.drift[0]={17,1,0,DriftSettings::Behind,0,DriftSettings::Hold};
    g.links[1]={1,100};
    x.begin();
    auto audio=x.ticks(205,block);
    for(int t:{0,1}) {
      CHECK(x.gain(t)==doctest::Approx(memory && !bypass ? .4:1));
      CHECK(x.p.phrases[t].rows[0].volume==100);
    }
    return audio;
  };
  auto dry=run(250,false,false);
  CHECK(bool(dry==run(250,true,true)));
  auto wet=run(250,true,false);
  CHECK(bool(wet!=dry));
  CHECK(bool(wet==run(113,true,false)));
}
}

#include "phrase_memory.h"
namespace {
TEST_CASE("Memory retention is bounded, handles rollover and preserves distinct keys") {
  auto bank=std::make_unique<PhraseMemory>();
  Phrase ph{};
  phraseClear(&ph);ph.length=128;
  auto& e=ph.evolve;e.memory=75;e.healing=4;
  for (int i=0;i<128;++i) e.select(i,true);
  const uint64_t base=UINT32_MAX-129;
  for (int j=0;j<4;++j)
    CHECK(bank->trigger(0,0,ph,0,0,base+128*j)==doctest::Approx(1-.1875*j));
  CHECK(bank->trigger(0,0,ph,0,0,base+128*(3+16))==doctest::Approx(1.-.75/16));
  for (int i=0;i<16384;++i) {
    const auto at=base+32768+i;
    const int id=i/128;
    REQUIRE(bank->trigger(0,id,ph,i%128,i%128,at)==1.f);
  }
  for (int i=0;i<128;++i)
    CHECK(bank->trigger(0,127,ph,i,i,base+32768+16384+i)==doctest::Approx(.8125));
  bank->begin();
  CHECK(bank->trigger(0,127,ph,0,0,0)==1.f);
  CHECK(memoryTurns(ph,0,2176)==17);
  ph.cycle=5;ph.length=16;
  CHECK(memoryTurns(ph,10,6)==2);
  CHECK(memoryTurns(ph,15,1)==1);
}

TEST_CASE("Memory audio levels match in live track bounce and isolated WAV") {
  auto measure=[](bool bounce) {
    EvolveRig x;
    x.p.tracksCount=2;
    x.hit(1,0,false);
    auto& ph=x.p.phrases[1];ph.cycle=4;
    memoryOn(ph);
    if (bounce) {
      x.begin();
      trackBounceStart(1);
      x.ticks(96);
      std::vector<int16_t> pcm(48000);
      int n=trackBouncePop(pcm.data(),24000);
      trackBounceStop();
      REQUIRE(n==24000);
      return pcm;
    }
    ExporterWAV out("build/tests/memory-stem",&x.p,0,48000,16,1.f,true);
    int guard=0;
    while (out.next()!=-1) REQUIRE(++guard<60);
    REQUIRE(out.finish()==0);
    std::remove("build/tests/memory-stem-01.wav");
    const char* path="build/tests/memory-stem-02.wav";
    InstrumentSample wav{};
    char error[128]{};
    REQUIRE(sampleLoadWav16(path,&wav,error,sizeof(error))==0);
    std::remove(path);
    std::unique_ptr<int16_t,decltype(&std::free)> pcm(wav.data,std::free);
    REQUIRE(wav.frameCount>=144000);
    return std::vector<int16_t>(wav.data,wav.data+wav.channels*144000);
  };
  for (bool bounce:{true,false}) {
    CAPTURE(bounce);
    const auto pcm=measure(bounce);
    const int n=pcm.size()/4;
    const auto peak=*std::max_element(pcm.begin(),pcm.begin()+n);
    REQUIRE(peak>0);
    for (int i=1;i<4;i++) {
      auto a=pcm.begin()+n*i;
      CHECK(*std::max_element(a,a+n)/double(peak)==doctest::Approx(1-.15*i).epsilon(.005));
    }
  }
}

TEST_CASE("Memory Freeze Unfreeze chooses the right history even with identical final settings") {
  for (bool apply:{false,true}) {
    EvolveRig x;
    x.hit(0,0,false);
    auto& ph=x.p.phrases[0];
    memoryOn(ph);
    auto& clock=x.s->playbackState;
    auto bank=std::make_unique<PhraseMemory>();
    bank->begin();
    REQUIRE(bank->trigger(0,0,ph,0,0,0)==doctest::Approx(1));
    auto draft=ph;
    draft.evolve.frozen=1;
    draft.evolve.heldLoad[0]=240;
    bank->audition(0,ph,draft,clock);
    bank->audition(0,draft,ph,clock);
    bank->reconcile(x.p,x.p,-1,clock,apply ? 0:-1);
    CHECK(bank->trigger(0,0,ph,0,0,16)==doctest::Approx(apply ? .4:.85));
  }
}

TEST_CASE_FIXTURE(EvolveRig,"Memory Apply adopts auditioned hits, replacement resets only affected rows") {
  hit(0,0,false);hit(0,2,false);
  begin();ticks(13);
  auto draft=p.phrases[0];
  memoryOn(draft);
  REQUIRE(chipnomadQueueRhythmPreview(s.get(),0,draft,p.grooveSettings));
  ticks(96*2);
  CHECK(gain()==doctest::Approx(.85));
  p.phrases[0]=draft;
  REQUIRE(chipnomadQueueProjectRefresh(s.get()));
  ticks(96);
  CHECK(gain()==doctest::Approx(.7));
  p.phrases[0].rows[0].note++;
  REQUIRE(chipnomadQueueProjectRefresh(s.get()));
  ticks(84);
  CHECK(gain()==doctest::Approx(1));
  ticks(12);
  CHECK(gain()==doctest::Approx(.55));
}
}

namespace {
TEST_CASE("Memory Unfreeze hands each track one held value per row, even across a long rest") {
  for (bool audition:{false,true}) {
    EvolveRig x;
    x.hit(0,0,false); x.hit(0,8,false);
    auto& ph=x.p.phrases[0];
    ph.cycle=9; ph.continueCycle=true;
    memoryOn(ph);
    ph.evolve.frozen=1;
    ph.evolve.heldLoad[0]=240;
    ph.evolve.heldLoad[8]=120;
    auto& clock=x.s->playbackState;
    auto bank=std::make_unique<PhraseMemory>();
    bank->begin();
    CHECK(bank->trigger(0,0,ph,0,0,0)==doctest::Approx(.4));
    auto next=std::make_unique<Project>(x.p);
    auto& live=next->phrases[0];
    live.evolve.frozen=0;
    std::fill_n(live.evolve.heldLoad,PHRASE_STEPS,0);
    if (audition) bank->audition(0,ph,live,clock);
    else bank->reconcile(x.p,*next,-1,clock);
    EvolveReading reading{};
    reading.phrasePlusOne=1;
    bank->publish(0,*next,reading);
    CHECK(reading.memoryLoad[0]==240);
    CHECK(reading.memoryLoad[8]==120);
    CHECK(bank->trigger(0,0,live,8,8,8)==doctest::Approx(.7));
    if (audition) bank->reconcile(*next,*next,-1,clock);
    // Apply after the attack must not spend the same held value twice.
    CHECK(bank->trigger(0,0,live,8,1,17)==doctest::Approx(.55));
    // Missing attacks never consume the pending handoff on another track.
    CHECK(bank->trigger(1,0,live,8,8,8192)==doctest::Approx(.7));
    CHECK(bank->trigger(1,0,live,8,1,8201)==doctest::Approx(.55));
    auto edited=std::make_unique<Project>(*next);
    ++edited->phrases[0].rows[0].note;
    bank->reconcile(*next,*edited,-1,clock);
    CHECK(bank->trigger(1,0,edited->phrases[0],0,2,8202)==doctest::Approx(1));
    bank->begin();
    CHECK(bank->trigger(2,0,live,8,8,8)==doctest::Approx(1));
  }
}

TEST_CASE_FIXTURE(EvolveRig,"Memory displays the last attack until the next hit during a depth drag") {
  hit(0,0,false);
  memoryOn(p.phrases[0]);
  begin(); ticks(385);
  REQUIRE(read().memoryLevel==40);
  auto draft=p.phrases[0];
  draft.evolve.memory=10;
  REQUIRE(chipnomadQueueRhythmPreview(s.get(),0,draft,p.grooveSettings));
  ticks(1);
  CHECK(read().memoryLevel==40);
  CHECK(gain()==doctest::Approx(.4));
  ticks(95);
  CHECK(read().memoryLevel==90);
  CHECK(gain()==doctest::Approx(.9));
}

TEST_CASE_FIXTURE(EvolveRig,"Memory CCT 31 stores distinct source trim only while needed") {
  constexpr auto path="build/tests/memory31.cct";
  EvolveRig other;
  auto roundTrip=[&] {
    REQUIRE(projectSave(&p,path)==0);
    REQUIRE(projectLoad(&other.p,path)==0);
    std::ifstream in(path,std::ios::binary);
    return std::string(std::istreambuf_iterator<char>(in),{});
  };
  auto& ph=p.phrases[0];
  ph.length=128;
  hit(0,127,false);
  auto& row=ph.rows[127];
  row.timing=2;
  row.dynamics.pitchCents=80;
  const auto base=roundTrip();
  REQUIRE(base.find("Module 27.0")!=std::string::npos);
  memoryOn(ph);
  auto& e=ph.evolve;
  e.frozen=1; e.heldLoad[127]=240;
  Phrase copy;
  REQUIRE(renderFrozenPhrase(p,0,e,copy));
  ph=copy;
  const auto serial=roundTrip();
  CHECK(serial.find("Module 31.0")!=std::string::npos);
  auto& loaded=other.p.phrases[0].rows[127];
  CHECK(loaded.timing==2);
  CHECK(loaded.dynamics.pitchCents==80);
  CHECK(loaded.volume==40);
  CHECK(loaded.sourceTrim()==doctest::Approx(1));
  CHECK(loaded.trim()==doctest::Approx(.4));
  const std::string suffix=",65535 timing=";
  auto at=serial.find(suffix);
  REQUIRE(at!=std::string::npos);
  for (auto bad:{"",",",",65536",",000001",",0",",1",",26214",",-1",",42a"}) {
    auto text=serial;
    text.replace(at,6,bad);
    std::ofstream(path,std::ios::binary)<<text;
    CHECK(projectLoad(&other.p,path)!=0);
    CHECK(loaded.dynamics.sourceGain==65535);
  }
  row.setLevel(100);
  CHECK(row.dynamics.sourceGain==0);
  CHECK(roundTrip()==base);
  std::remove(path);
}

TEST_CASE("Memory Save as Phrase preserves two Interaction receivers during playback") {
  for (bool reverse:{false,true}) for (bool previousTrim:{false,true}) {
    EvolveRig x;
    auto& p=x.p;
    p.tracksCount=3;
    const int source=reverse ? 2:0,velocity=1,activity=2-source;
    p.song[0][2]=2;
    chainClear(&p.chains[2]);
    p.chains[2].rows[0].phrase=2;
    phraseClear(&p.phrases[2]);
    for (int t:{0,1,2}) for (int row:{0,8}) x.hit(t,row,false);
    auto& ph=p.phrases[source];
    if (previousTrim) for (int row:{0,8}) {
      auto& r=ph.rows[row];
      r.dynamics.input=100; r.dynamics.gain=60000;
      r.volume=r.dynamics.level();
    }
    memoryOn(ph);
    auto& e=ph.evolve;
    e.frozen=1; e.heldLoad[0]=120; e.heldLoad[8]=240;
    p.grooveSettings.interaction[velocity]={uint8_t(source+1),80,0,0};
    p.grooveSettings.interaction[activity]={uint8_t(source+1),80,0,1};
    x.begin();
    x.ticks(49);
    const auto heard=x.gain(source),reply=x.gain(velocity);
    auto decision=[&] { return chipnomadGetPlaybackStatus(x.s.get())->interactionDecision[activity]; };
    REQUIRE(decision()==InteractionLink::rest);
    REQUIRE(touch::saveEvolvedPhrase(p,0,source,0,source,e)==touch::UniqueResult::changed);
    const int dest=p.chains[source].rows[0].phrase;
    REQUIRE(dest!=source);
    REQUIRE(chipnomadQueueProjectRefresh(x.s.get()));
    x.ticks(96,117);
    CHECK(x.gain(source)==doctest::Approx(heard).epsilon(.0001));
    CHECK(x.gain(velocity)==doctest::Approx(reply).epsilon(.0001));
    CHECK(decision()==InteractionLink::rest);
    auto& printed=p.phrases[dest];
    auto second=e;
    second.velocity=75; second.frozenTick=96; second.duration=0;
    Phrase again;
    REQUIRE(renderFrozenPhrase(p,dest,second,again));
    EvolveGroup group;
    group.prepare(p,dest,second);
    for (int row:{0,8}) {
      const auto v=evolveMultiplier(second,group,row,second.frozenTick);
      CHECK(std::abs(again.rows[row].sourceTrim()-ph.rows[row].trim()*v)<.00002f);
      CHECK(std::abs(again.rows[row].trim()-printed.rows[row].trim()*v*second.memoryGain(second.heldLoad[row]/240.f))<.00002f);
    }
  }
}
}

namespace {
TEST_CASE_FIXTURE(EvolveRig,"Evolve Velocity movement is repeatable, bounded and stable at Recovery Off") {
  for (int i=0;i<16;i+=2) hit(0,i);
  auto& e=p.phrases[0].evolve;
  e.duration=2; e.recovery=3;
  for (auto mode:{EvolveSettings::Rotate,EvolveSettings::Wander,EvolveSettings::Random}) {
    CAPTURE(mode);
    e.velocityMode=mode;
    EvolveGroup group;
    group.prepare(p,0);
    for (int v:{1,10,25,50,75,100}) {
      e.velocity=v;
      for (int row=0;row<16;row+=2) {
        const auto level=[&](unsigned tick) { return evolveMultiplier(e,group,row,tick); };
        CHECK(level(0)==1.f);
        CHECK(level(768)==1.f);
        for (unsigned tick:{24u,95u,191u,383u,384u,450u,512u,767u,1120u,0xffffffffu}) {
          const auto gain=level(tick);
          CHECK(gain<=1.f);
          CHECK(gain>=velocityFloor(v,mode));
          auto held=e;
          held.frozen=true;
          held.frozenTick=tick;
          CHECK(evolveMultiplier(held,group,row,19)==gain);
          held.bypass=1;
          CHECK(evolveMultiplier(held,group,row,19)==1.f);
        }
        if (mode==EvolveSettings::Random) {
          CHECK(level(192)==level(576));
          CHECK(level(384)!=level(1152));
          CHECK(level(192)==doctest::Approx(std::pow(level(384),.75f)));
        }
        auto hold=e; hold.recovery=0;
        CHECK(evolveMultiplier(hold,group,row,384)==evolveMultiplier(hold,group,row,0xffffffffu));
      }
    }
    if (mode==EvolveSettings::Rotate) {
      CHECK(evolveMultiplier(e,group,0,384)==doctest::Approx(.01f));
      CHECK(evolveMultiplier(e,group,2,384)==1.f);
      CHECK(evolveMultiplier(e,group,2,1152)==doctest::Approx(.01f));
    }
    if (mode==EvolveSettings::Wander) {
      bool diverged=false;
      for (int tick=1;tick<384;++tick) {
        bool up=false,down=false;
        for (int row=0;row<16;row+=2) {
          const float delta=evolveMultiplier(e,group,row,tick)-evolveMultiplier(e,group,row,tick-1);
          CHECK(std::abs(delta)<.08f);
          up|=delta>.001f;
          down|=delta<-.001f;
        }
        diverged|=up && down;
      }
      CHECK(diverged);
    }
  }
}

TEST_CASE_FIXTURE(EvolveRig,"Evolve new Velocity reaches all chops while Timing and Activity keep their ordinals") {
  auto& ph=p.phrases[0];
  ph.length=128;
  auto& a=p.instruments[0].chip.sample;
  a.slice=sampleEncodeSlice(sliceModeEqual,128);
  auto& e=ph.evolve;
  e.velocity=75; e.timing=20; e.activity=50; e.seed=177;
  for (int i=0;i<128;++i) {
    REQUIRE(touch::writeChop(ph.rows[i],i,0,108));
    e.select(i,true);
  }
  EvolveGroup old;
  old.prepare(p,0);
  REQUIRE(old.velocityCount==108);
  CHECK(evolveMultiplier(e,old,127,96)==1.f);
  for (auto mode:{EvolveSettings::Rotate,EvolveSettings::Wander,EvolveSettings::Random}) {
    e.velocityMode=mode;
    EvolveGroup group;
    group.prepare(p,0);
    REQUIRE(group.velocityCount==128);
    REQUIRE(group.count==108);
    for (int i=0;i<128;++i) {
      CHECK(group.velocityPosition[i]==i+1);
      CHECK(group.position[i]==old.position[i]);
      CHECK(evolveTimingMs(e,group,i,96)==evolveTimingMs(e,old,i,96));
      CHECK(group.rests(e,i,96)==old.rests(e,i,96));
    }
    ph.cycle=109;
    group.prepare(p,0);
    CHECK(group.velocityCount==109);
    CHECK(evolveMultiplier(e,group,127,96)==1.f);
    ph.cycle=0;
  }
  auto r=ph.rows[127];
  REQUIRE(touch::writeChop(r,3,0,108));
  CHECK(evolveVelocityEligible(p,r));
  r.fx[1]={fxSLI,2};
  CHECK_FALSE(evolveVelocityEligible(p,r));
  r.fx[1]={fxPRO,127};
  CHECK_FALSE(evolveVelocityEligible(p,r));
}

TEST_CASE_FIXTURE(EvolveRig,"Evolve Follow Velocity ranks new patterns at their peak and respects frozen Memory") {
  for (int i=0;i<16;i+=2) hit(0,i);
  auto& e=p.phrases[0].evolve;
  e.activityMode=1; e.activity=50; e.recovery=1; e.memory=60;
  EvolveGroup group;
  group.prepare(p,0);
  for (unsigned cycle:{0,1,7}) for (auto mode:{EvolveSettings::Rotate,EvolveSettings::Wander,EvolveSettings::Random}) {
    e.velocityMode=mode;
    e.frozen=true; e.frozenTick=cycle*192+96;
    float strongestRest=0,weakestHit=1;
    int kept=0;
    for (int row=0;row<16;row+=2) {
      e.heldLoad[row]=120;
      const auto v=evolveMultiplier(e,group,row,0);
      if (group.rests(e,row,0)) strongestRest=std::max(strongestRest,v);
      else { weakestHit=std::min(weakestHit,v); ++kept; }
    }
    CHECK(kept==4);
    CHECK(strongestRest<=weakestHit);
    Phrase printed;
    REQUIRE(renderFrozenPhrase(p,0,e,printed));
    for (int row=0;row<16;row+=2) {
      auto& r=printed.rows[row];
      const float v=evolveMultiplier(e,group,row,0);
      CHECK(bool(r.dynamics.rest)==group.rests(e,row,0));
      CHECK(std::abs(r.sourceTrim()-v)<.00002f);
      CHECK(std::abs(r.trim()-.7f*v)<.00002f);
    }
  }
}

TEST_CASE_FIXTURE(EvolveRig,"Evolve Velocity CCT 32 persists mode and held state, rejects bad modes and downgrades") {
  const char* path="build/tests/velocity32.cct";
  EvolveRig other;
  hit(0,0); hit(1,0);
  auto& e=p.phrases[0].evolve;
  e.frozen=1; e.frozenTick=789; e.memory=60; e.healing=3; e.heldLoad[0]=120;
  auto save=[&] {
    REQUIRE(projectSave(&p,path)==0);
    REQUIRE(projectLoad(&other.p,path)==0);
    std::ifstream in(path,std::ios::binary);
    return std::string(std::istreambuf_iterator<char>(in),{});
  };
  const auto original=save();
  REQUIRE(original.find("Module 30.0")!=std::string::npos);
  for (auto mode:{EvolveSettings::Rotate,EvolveSettings::Wander,EvolveSettings::Random}) {
    e.velocityMode=mode;
    auto text=save();
    CHECK(text.find("Module 32.0")!=std::string::npos);
    const auto& loaded=other.p.phrases[0].evolve;
    CHECK(loaded.velocityMode==mode);
    CHECK(loaded.seed==e.seed);
    CHECK(loaded.frozenTick==789);
    CHECK(loaded.heldLoad[0]==120);
    CHECK(other.p.phrases[1].evolve.velocityMode==EvolveSettings::Classic);
    auto at=text.find(" 60 3 ",text.find("## AMBR evolve "));
    REQUIRE(at!=std::string::npos);
    for (auto bad:{"","0","4","11","-","x"}) {
      auto broken=text;
      broken.replace(at-1,1,bad);
      std::ofstream(path,std::ios::binary)<<broken;
      CHECK(projectLoad(&other.p,path)!=0);
      CHECK(loaded.velocityMode==mode);
    }
  }
  e.velocityMode=EvolveSettings::Classic;
  CHECK(save()==original);
  std::remove(path);
}

TEST_CASE("Evolve high chop Velocity reaches the sampler, saves and agrees with a printed copy") {
  for (auto mode:{EvolveSettings::Rotate,EvolveSettings::Random,EvolveSettings::Wander}) {
    EvolveRig x;
    auto& p=x.p;
    auto& ph=p.phrases[0];
    auto& a=p.instruments[0].chip.sample;
    a.slice=sampleEncodeSlice(sliceModeEqual,128);
    REQUIRE(touch::writeChop(ph.rows[0],127,0,p.pitchTable.length));
    auto& e=ph.evolve;
    e.velocity=75; e.velocityMode=mode; e.seed=21; e.select(0,true);
    e.frozen=1; e.frozenTick=96;
    EvolveGroup group;
    group.prepare(p,0);
    const float expected=evolveMultiplier(e,group,0,0);
    REQUIRE(expected<1.f);
    Phrase printed;
    REQUIRE(renderFrozenPhrase(p,0,e,printed));
    CHECK(printed.rows[0].fx[0].value==128);
    CHECK(std::abs(printed.rows[0].trim()-expected)<.00002f);
    CHECK_FALSE(printed.evolve.enabled());
    x.begin(); x.ticks(1);
    CHECK(x.gain()==doctest::Approx(expected));
    REQUIRE(chipnomadQueueRhythmPreview(x.s.get(),0,printed,p.grooveSettings));
    x.ticks(96);
    CHECK(x.gain()==doctest::Approx(expected).epsilon(.0003f));
  }
}
}

namespace {
using Timing=EvolveSettings;
static void extendedHit(EvolveRig& x,int id,int step,int amount,int direction,bool beats=false) {
  x.hit(id,step);
  x.p.instruments[0].chip.sample.frameCount=32;
  auto& e=x.p.phrases[id].evolve;
  e.velocity=0; e.timing=amount; e.timingBeats=beats; e.timingDirection=direction;
  e.timingMode=Timing::Together; e.frozen=1; e.frozenTick=96;
}
TEST_CASE_FIXTURE(EvolveRig,"Evolve Timing 30 combinations preserve bounds, direction, phase and tempo") {
  for (int i=0;i<16;i+=2) hit(0,i);
  auto& ph=p.phrases[0];
  auto& e=ph.evolve;
  e.duration=0;e.recovery=1;
  for (int mode=1;mode<=5;++mode) for (int side=0;side<=2;++side) for (int beats=0;beats<2;++beats) {
    CAPTURE(mode);CAPTURE(side);CAPTURE(beats);
    e.timingMode=mode;e.timingDirection=side;e.timingBeats=beats;e.timing=beats ? 6:250;
    EvolveGroup group;
    group.prepare(p,0);
    float biggest=0;
    for (unsigned tick:{0u,37u,80u,96u,123u,170u,192u,250u,288u}) for (int row=0;row<16;++row) {
      const auto ms=evolveTimingMs(e,group,row,tick,32);
      CHECK(std::abs(ms)<=(beats ? 750.f:250.f));
      if (side==Timing::Ahead) CHECK(ms<=0.f);
      if (side==Timing::Behind) CHECK(ms>=0.f);
      if (row%2 || tick%192==0) CHECK(ms==0.f);
      if (mode==Timing::Together && !(row%2)) CHECK(ms==evolveTimingMs(e,group,0,tick,32));
      CHECK(evolveTimingMs(e,group,row,tick,64)==doctest::Approx(ms*(beats ? .5f:1.f)));
      auto held=e;held.frozen=1;held.frozenTick=tick;
      CHECK(evolveTimingMs(held,group,row,17,32)==ms);
      auto bypass=e;bypass.bypass=1;
      CHECK(evolveTimingMs(bypass,group,row,tick,32)==0.f);
      biggest=std::max(biggest,std::abs(ms));
    }
    CHECK(biggest>(beats ? 375:125));
    auto hold=e;hold.recovery=0;
    CHECK(evolveTimingMs(hold,group,2,96)==evolveTimingMs(hold,group,2,55555));
  }
}
TEST_CASE("Evolve extended Timing moves real attacks across steps without moving the next note") {
  for (int direction:{Timing::Ahead,Timing::Behind}) for (int bpm:{80,120}) for (int beats:{0,1}) {
    for (int block:{117,250}) {
      CAPTURE(direction);CAPTURE(bpm);CAPTURE(beats);CAPTURE(block);
      EvolveRig x;
      x.p.tickRate=bpm*.4f;
      extendedHit(x,0,6,beats ? 6:250,direction,beats);
      x.hit(0,13,false);
      x.begin();
      const auto actual=evolveOnsets(x.ticks(bpm==80 ? 90:60,block));
      REQUIRE(actual.size()==2);
      const int beat=480000/bpm;
      CHECK(std::abs(actual[0]-(beat*3/2+(direction==Timing::Ahead ? -1:1)*(beats ? beat:2000)))<=1);
      CHECK(std::abs(actual[1]-beat*13/4)<=1);
    }
  }
}
TEST_CASE("Evolve Timing one beat crosses phrase and Chain boundaries in both directions") {
  for (bool early:{false,true}) for (bool printed:{false,true}) {
    CAPTURE(early);CAPTURE(printed);
    EvolveRig x;
    x.p.chains[0].rows[1].phrase=2;
    phraseClear(&x.p.phrases[2]);
    for (int id:{0,2}) {
      extendedHit(x,id,early ? 1:15,6,early ? Timing::Ahead:Timing::Behind,true);
      if (printed) {
        Phrase result;
        REQUIRE(renderFrozenPhrase(x.p,id,x.p.phrases[id].evolve,result));
        x.p.phrases[id]=result;
        CHECK(result.rows[early ? 1:15].dynamics.micros==(early ? -750000:750000));
      }
    }
    x.begin();
    const auto onsets=evolveOnsets(x.ticks(230,101));
    REQUIRE(onsets.size()>=2);
    const int first=early ? 78:114;
    CHECK(std::count(onsets.begin(),onsets.end(),first*250)==1);
    CHECK(std::count(onsets.begin(),onsets.end(),(first+96)*250)==1);
    CHECK(onsets.size()==(early ? 3:2));
  }
}
TEST_CASE("Evolve Timing crossings, exact collisions and unselected grid attacks stay audible") {
  for (int shift:{125,250}) {
    EvolveRig x;
    extendedHit(x,0,4,shift,Timing::Either);
    extendedHit(x,0,5,shift,Timing::Either);
    x.p.phrases[0].evolve.timingMode=Timing::Turn;
    x.hit(0,8,false);
    x.begin();
    auto got=evolveOnsets(x.ticks(60,103));
    REQUIRE(got.size()==3);
    CHECK(got[0]==7500-8*shift);
    CHECK(got[1]==6000+8*shift);
    CHECK(got[2]==12000);
  }
  EvolveRig y;
  extendedHit(y,0,4,5,Timing::Behind,true);
  y.hit(0,6,false);
  y.begin();
  const auto same=evolveOnsets(y.ticks(54));
  REQUIRE(same.size()==2);
  CHECK(same[0]==9000);
  CHECK(same[1]==9250);
}
TEST_CASE_FIXTURE(EvolveRig,"Evolve Timing CCT 33 lossless wide copies, strict validation and downgrade") {
  const char* path="build/tests/timing33.cct";
  EvolveRig other;
  extendedHit(*this,0,5,6,Timing::Ahead,true);
  hit(1,0);
  auto& e=p.phrases[0].evolve;
  p.phrases[1].evolve.timing=30;
  auto save=[&] {
    REQUIRE(projectSave(&p,path)==0);
    REQUIRE(projectLoad(&other.p,path)==0);
    std::ifstream in(path,std::ios::binary);
    return std::string(std::istreambuf_iterator<char>(in),{});
  };
  for (int mode=1;mode<=5;++mode) {
    e.timingMode=mode;
    auto text=save();
    CHECK(text.find("Module 33.0")!=std::string::npos);
    auto& loaded=other.p.phrases[0].evolve;
    CHECK(loaded.timingMode==mode);
    CHECK(loaded.timingBeats==1);
    CHECK(loaded.timingDirection==Timing::Ahead);
    CHECK(other.p.phrases[1].evolve.timingMode==0);
    auto start=text.find(" "+std::to_string(mode)+" 1 1 0 0 ",text.find("## AMBR evolve "));
    REQUIRE(start!=std::string::npos);
    for (const char* bad:{"6 1 1","0 1 1","2 3 1","2 0 2","- 1 1"}) {
      auto broken=text;
      broken.replace(start+1,5,bad);
      std::ofstream(path,std::ios::binary)<<broken;
      CHECK(projectLoad(&other.p,path)!=0);
      CHECK(loaded.timingMode==mode);
    }
  }
  Phrase result;
  REQUIRE(renderFrozenPhrase(p,0,e,result));
  p.phrases[0]=result;
  REQUIRE(save().find("Module 33.0")!=std::string::npos);
  CHECK(other.p.phrases[0].rows[5].dynamics.micros==-750000);
  CHECK(other.p.phrases[0].rows[5].dynamics.wideTiming==1);
  p.phrases[0].rows[5].dynamics={};
  CHECK(save().find("Module 21.0")!=std::string::npos);
  std::remove(path);
}
}

namespace {
TEST_CASE("Evolve extended Timing all 30 settings match rendered attacks and frozen copies") {
  for (int mode=1;mode<=5;++mode) for (int side=0;side<=2;++side) for (int beats=0;beats<2;++beats) {
    CAPTURE(mode);CAPTURE(side);CAPTURE(beats);
    std::vector<int> reference;
    for (bool print:{false,true}) {
      EvolveRig x;
      auto& ph=x.p.phrases[0];
      auto& e=ph.evolve;
      for (int i:{4,12}) extendedHit(x,0,i,beats ? 5:213,side,beats);
      e.timingMode=mode;
      e.frozenTick=78;
      EvolveGroup group;
      group.prepare(x.p,0);
      if (!print) {
        for (int i:{4,12}) reference.push_back(i*1500+int(std::lround(8*evolveTimingMs(e,group,i,0,32))));
      } else {
        Phrase result;
        REQUIRE(renderFrozenPhrase(x.p,0,e,result));
        ph=result;
      }
      x.begin();
      const auto hits=evolveOnsets(x.ticks(96,print ? 250:71));
      REQUIRE(hits.size()==reference.size());
      for (unsigned i=0;i<hits.size();++i) CHECK(std::abs(hits[i]-reference[i])<=1);
    }
  }
}

TEST_CASE("Evolve extended Timing combines with Cycle, Swing, Microtiming and Drift") {
  auto run=[](DriftSettings drift,int block,bool bypass) {
    EvolveRig x;
    extendedHit(x,0,2,110,Timing::Behind);
    auto& ph=x.p.phrases[0];
    ph.rows[2].timing=-2;
    ph.evolve.bypass=bypass;
    ph.cycle=5;ph.continueCycle=true;
    x.p.grooveSettings.global=60;
    x.p.grooveSettings.drift[0]=drift;
    x.begin();
    // Source tick 190 belongs to the seventh attack. Ahead Drift can
    // place it to either side of that boundary. Include the whole hit.
    return evolveOnsets(x.ticks(208,block));
  };
  for (auto drift:{DriftSettings{},DriftSettings{12,0,35},
       DriftSettings{17,1,0,DriftSettings::Behind,0,DriftSettings::Hold},
       DriftSettings{14,1,0,DriftSettings::Ahead,0,DriftSettings::Hold}}) {
    CAPTURE(drift.amount);
    const auto wet=run(drift,103,false);
    const auto dry=run(drift,250,true);
    REQUIRE(wet.size()==7);
    REQUIRE(wet.size()==dry.size());
    CHECK(wet==run(drift,250,false));
    for (unsigned i=0;i<wet.size();++i) CHECK(std::abs((wet[i]-dry[i])-880)<40);
  }
}

TEST_CASE_FIXTURE(EvolveRig,"Evolve extended Timing live preview and Bypass keep the transport running") {
  p.instruments[0].chip.sample.frameCount=32;
  hit(0,6,false);
  auto draft=p.phrases[0];
  auto& e=draft.evolve;
  e.select(6,true);e.timing=5;e.timingBeats=1;e.timingMode=Timing::Together;
  e.timingDirection=Timing::Behind;e.frozen=1;e.frozenTick=96;
  begin();
  auto previous=evolveOnsets(ticks(96));
  REQUIRE(previous.size()==1);
  auto listen=[&] {
    REQUIRE(chipnomadQueueRhythmPreview(s.get(),0,draft,p.grooveSettings));
    const auto hits=evolveOnsets(ticks(96,111));
    REQUIRE(hits.size()==1);
    return hits.front();
  };
  CHECK(listen()==previous.front()+3000);
  e.timingDirection=Timing::Ahead;
  CHECK(listen()==previous.front()-3000);
  e.bypass=1;
  CHECK(listen()==previous.front());
  REQUIRE(chipnomadQueueProjectRefresh(s.get()));
  CHECK(evolveOnsets(ticks(96))==previous);
  CHECK_FALSE(p.phrases[0].evolve.enabled());
}
}

namespace {
TEST_CASE("Evolve extended Timing high chops retain a half beat after Freeze, print and Save As") {
  for (int direction:{Timing::Ahead,Timing::Behind}) for (bool print:{false,true}) {
    EvolveRig x;
    auto& p=x.p;
    auto& ph=p.phrases[0];
    auto& a=p.instruments[0].chip.sample;
    a.slice=sampleEncodeSlice(sliceModeEqual,128);
    REQUIRE(touch::writeChop(ph.rows[6],127,0,p.pitchTable.length));
    auto& e=ph.evolve;
    e.select(6,true);
    e.timing=5;e.timingBeats=1;e.timingMode=Timing::Together;
    e.timingDirection=direction;e.frozen=1;e.frozenTick=96;
    auto& row=ph.rows[6];
    const int sign=direction==Timing::Ahead ? -1:1;
    if (print) {
      Phrase copy;
      REQUIRE(renderFrozenPhrase(p,0,e,copy));
      ph=copy;
      REQUIRE(row.dynamics.micros==sign*375000);
      CHECK(row.fx[0].value==128);
      const char* path="build/tests/high-timing.cct";
      REQUIRE(projectSave(&p,path)==0);
      EvolveRig loaded;
      REQUIRE(projectLoad(&loaded.p,path)==0);
      CHECK(loaded.p.phrases[0].rows[6].dynamics.micros==sign*375000);
      CHECK(loaded.p.phrases[0].rows[6].fx[0].value==128);
      std::remove(path);
    }
    x.begin();
    const auto onsets=evolveOnsets(x.ticks(95,117),.00001f);
    REQUIRE(onsets.size()==1);
    CHECK(std::abs(onsets[0]-(9000+sign*3000))<=1);
  }
}
}

namespace {
TEST_CASE_FIXTURE(EvolveRig,"Evolve Pitch scale targets and frozen copies agree in every movement") {
  using E=EvolveSettings;
  auto& ph=p.phrases[0];
  auto& e=ph.evolve;
  for (int i:{0,2,4,6}) { hit(0,i,false); e.select(i,true); }
  p.instruments[0].chip.sample.rootMidi=65;
  p.instruments[0].transposeEnabled=1;
  e.seed=23; e.pitchCents=1200; e.recovery=1;
  for (int mode=1;mode<=5;++mode) for (int direction=0;direction<3;++direction)
    for (int scale=0;scale<=7;++scale) for (int transpose:{-3,1}) {
      CAPTURE(mode); CAPTURE(scale); CAPTURE(direction); CAPTURE(transpose);
      auto& key=p.grooveSettings.pitchKey;
      key={2,uint8_t(scale),uint16_t(scale==EvolveKey::Custom ? 129:0)};
      e.pitchMode=mode; e.pitchDirection=direction;
      EvolveGroup g;
      g.prepare(p,0,e,transpose);
      REQUIRE(g.pitchCount==4);
      bool moved=false;
      for (unsigned tick:{0u,37u,80u,96u,121u,202u,288u}) {
        EvolveSettings frozen=e;
        frozen.frozen=1; frozen.frozenTick=tick;
        Phrase printed;
        REQUIRE(renderFrozenPhrase(p,0,frozen,printed,transpose));
        for (int i:{0,2,4,6}) {
          const int cents=evolvePitch(e,g,i,tick);
          moved|=cents!=0;
          CHECK(printed.rows[i].dynamics.pitchCents==cents);
          CHECK(printed.rows[i].note==48);
          CHECK(ph.rows[i].dynamics.pitchCents==0);
          CHECK(std::abs(cents)<=1200);
          if (direction==E::Up) CHECK(cents>=0);
          if (direction==E::Down) CHECK(cents<=0);
          if (mode==E::Together) CHECK(cents==evolvePitch(e,g,0,tick));
          if (scale) {
            CHECK(cents%100==0);
            CHECK((key.degrees()&(1u<<((65+transpose-key.root+cents/100)%12)))!=0);
          }
        }
      }
      CHECK(moved);
    }
}

TEST_CASE_FIXTURE(EvolveRig,"Evolve Pitch honors the actual sample, local override, sparse keys and shared interval") {
  using E=EvolveSettings;
  hit(0,0,false); hit(0,1,false);
  auto& ph=p.phrases[0];
  auto& e=ph.evolve;
  e.pitchCents=700; e.pitchMode=E::Together;
  e.select(0,true); e.select(1,true);
  ph.rows[1].note=50;
  auto& a=p.instruments[0].chip.sample;
  a.rootMidi=60;
  p.grooveSettings.pitchKey={0,EvolveKey::Custom,1};
  EvolveGroup g;
  g.prepare(p,0);
  CHECK(g.pitch.blocked==2);
  CHECK(evolvePitch(e,g,0,96)==0);
  CHECK(evolvePitch(e,g,1,96)==0);
  e.ownKey=1; e.pitchKey={0,EvolveKey::Major,0};
  g.prepare(p,0);
  CHECK(evolvePitch(e,g,0,96)==700);
  CHECK(evolvePitch(e,g,1,96)==700);
  e.pitchKey={};
  g.prepare(p,0);
  CHECK(evolvePitch(e,g,0,48)==350);
  e.ownKey=0; e.pitchMode=E::Turn;
  a.fineTune=25;
  ph.rows[0].dynamics.pitchCents=20;
  ph.rows[1].fx[0]={fxSPT,uint8_t(-3)};
  g.prepare(p,0);
  CHECK(evolvePitch(e,g,0,96)==-45);
  CHECK(evolvePitch(e,g,1,96)==300);
  a.rootMidi=0;
  p.grooveSettings.pitchKey={5,EvolveKey::Custom,1<<4};
  g.prepare(p,0);
  CHECK(g.pitch.relative==2);
  CHECK(evolvePitch(e,g,0,96)==400);
  CHECK(evolvePitch(e,g,1,96)==400);
  ph.rows[0].dynamics.pitchCents=1000;
  g.prepare(p,0);
  CHECK(evolvePitch(e,g,0,96)==0);
  CHECK(g.pitch.blocked==1);
  e.pitchMode=E::Legacy;
  g.prepare(p,0);
  CHECK(evolvePitch(e,g,0,96)==700);
}

TEST_CASE("Evolve Pitch live and printed audio reaches G from F with Chain transpose or chop 128") {
  for (bool copy:{false,true}) for (bool chop:{false,true}) {
    CAPTURE(copy); CAPTURE(chop);
    EvolveRig x;
    x.hit(0,0,false);
    auto& p=x.p;
    auto& inst=p.instruments[0];
    auto& a=inst.chip.sample;
    auto& row=p.phrases[0].rows[0];
    auto& e=p.phrases[0].evolve;
    inst.transposeEnabled=1;
    p.chains[0].rows[0].transpose=1;
    a.rootMidi=65;
    e.pitchMode=EvolveSettings::Together; e.pitchDirection=EvolveSettings::Up;
    e.pitchCents=700; e.frozen=1; e.frozenTick=96; e.select(0,true);
    int first=0;
    if (chop) {
      a.slice=sampleEncodeSlice(sliceModeLazy,128);
      for (int i=0;i<128;++i) a.sliceBounds[i]=i*3;
      REQUIRE(touch::writeChop(row,127,0,p.pitchTable.length));
      first=381;
    }
    const EvolveKey key{0,EvolveKey::Custom,1<<7};
    if (copy) {
      REQUIRE(touch::saveEvolvedPhrase(p,0,0,0,0,e,&key)==touch::UniqueResult::changed);
      const auto& d=p.phrases[p.chains[0].rows[0].phrase].rows[0];
      CHECK(d.dynamics.pitchCents==(chop ? 200:100));
      CHECK(d.note==row.note);
      CHECK(d.fx[0].value==row.fx[0].value);
      CHECK(p.grooveSettings.pitchKey.scale==0);
    } else p.grooveSettings.pitchKey=key;
    x.begin();
    float stereo[128]{};
    REQUIRE(chipnomadRender(x.s.get(),stereo,64)==64);
    CHECK(x.s->sampleVoices[0][0]->playbackFrame()==doctest::Approx(first+64*std::exp2(2./12.)));
  }
}

TEST_CASE_FIXTURE(EvolveRig,"Evolve Pitch project preview retunes linked hits on the next attack and leaves local keys alone") {
  for (int id:{0,1}) {
    auto& e=p.phrases[id].evolve;
    for (int i:{0,1,2}) { hit(id,i,false); e.select(i,true); }
    e.pitchMode=EvolveSettings::Together; e.pitchDirection=EvolveSettings::Up;
    e.pitchCents=700; e.frozen=1; e.frozenTick=96;
    if (id) { e.ownKey=1; e.pitchKey={5,EvolveKey::Custom,1}; }
  }
  p.instruments[0].chip.sample.rootMidi=60;
  p.grooveSettings.pitchKey={2,EvolveKey::Custom,1};
  begin();
  float audio[128]{};
  REQUIRE(chipnomadRender(s.get(),audio,64)==64);
  auto check=[&](int global) {
    CHECK(s->sampleVoices[0][0]->playbackFrame()==doctest::Approx(64*std::exp2(global/12.)));
    CHECK(s->sampleVoices[1][0]->playbackFrame()==doctest::Approx(64*std::exp2(5./12.)));
  };
  check(2);
  auto preview=p.grooveSettings;
  preview.pitchKey.root=7;
  REQUIRE(chipnomadQueueRhythmPreview(s.get(),1,p.phrases[1],preview));
  ticks(6); check(7);
  REQUIRE(chipnomadQueueRhythmPreview(s.get(),1,p.phrases[1],p.grooveSettings));
  ticks(6); check(2);
}

TEST_CASE_FIXTURE(EvolveRig,"Evolve Pitch CCT 34 validates both keys, custom masks and legacy downgrade") {
  const char* path="build/tests/pitch34.cct";
  EvolveRig other;
  hit(0,0,false); hit(1,0);
  auto& e=p.phrases[0].evolve;
  e.select(0,true); e.pitchCents=700;
  e.ownKey=1; e.pitchKey={5,EvolveKey::Custom,129};
  p.grooveSettings.pitchKey={2,EvolveKey::Minor,0};
  auto save=[&] {
    REQUIRE(projectSave(&p,path)==0);
    REQUIRE(projectLoad(&other.p,path)==0);
    std::ifstream in(path,std::ios::binary);
    return std::string(std::istreambuf_iterator<char>(in),{});
  };
  for (int mode=1;mode<=5;++mode) {
    e.pitchMode=mode;
    auto text=save();
    CHECK(text.find("Module 34.0")!=std::string::npos);
    CHECK(other.p.grooveSettings.pitchKey==p.grooveSettings.pitchKey);
    auto& loaded=other.p.phrases[0].evolve;
    CHECK(loaded.pitchMode==mode);
    CHECK(loaded.ownKey==1);
    CHECK(loaded.pitchKey==e.pitchKey);
    CHECK(other.p.phrases[1].evolve.pitchMode==0);
    auto reject=[&](std::string from,std::string bad) {
      const auto at=text.find(from);
      REQUIRE(at!=std::string::npos);
      auto broken=text;
      broken.replace(at,from.size(),bad);
      std::ofstream(path,std::ios::binary)<<broken;
      CHECK(projectLoad(&other.p,path)!=0);
      CHECK(loaded.pitchMode==mode);
      CHECK(loaded.pitchKey==e.pitchKey);
    };
    for (const char* bad:{"12 3 0","2 7 0","0 8 0","2 3 1","2 3 -1","2 3 0 1"})
      reject("## AMBR key 2 3 0",std::string("## AMBR key ")+bad);
    for (const char* bad:{"6 1 5 7 129","1 0 5 7 129","0 1 5 7 129","1 1 5 7 0","1 1 5 7 4096"})
      reject(" "+std::to_string(mode)+" 1 5 7 129 ",std::string(" ")+bad+" ");
  }
  e.pitchMode=0; e.ownKey=0; e.pitchKey={};
  CHECK(save().find("Module 34.0")!=std::string::npos);
  p.grooveSettings.pitchKey={};
  CHECK(save().find("Module 34.0")==std::string::npos);
  CHECK(other.p.phrases[0].evolve.pitchMode==0);
  std::remove(path);
}
}

namespace {
TEST_CASE_FIXTURE(EvolveRig,"Evolve Pitch follows each Chain occurrence of the same phrase in the audio engine") {
  hit(0,0,false);
  auto& ph=p.phrases[0];
  ph.length=4;
  auto& e=ph.evolve;
  e.select(0,true);
  e.pitchMode=EvolveSettings::Together; e.pitchDirection=EvolveSettings::Up;
  e.pitchCents=700; e.frozen=1; e.frozenTick=96;
  p.instruments[0].chip.sample.rootMidi=60;
  p.instruments[0].transposeEnabled=1;
  p.grooveSettings.pitchKey={7,EvolveKey::Custom,1};
  for (int i=0;i<3;++i) {
    p.chains[0].rows[i].phrase=0;
    p.chains[0].rows[i].transpose=i*2;
  }
  begin();
  float audio[128]{};
  REQUIRE(chipnomadRender(s.get(),audio,64)==64);
  for (int i=0;i<3;++i) {
    if (i) ticks(24);
    CHECK(s->sampleVoices[0][0]->playbackFrame()==doctest::Approx(64*std::exp2(7./12.)));
  }
}

TEST_CASE_FIXTURE(EvolveRig,"Evolve Pitch keeps all 128 hits, respects Cycle and restores project-only keys") {
  auto& ph=p.phrases[0];
  ph.length=128;
  auto& e=ph.evolve;
  e.pitchMode=EvolveSettings::Turn; e.pitchCents=1200;
  p.instruments[0].chip.sample.rootMidi=60;
  p.grooveSettings.pitchKey={0,EvolveKey::MinorPent,0};
  for (int i=0;i<128;i++) { hit(0,i,false); e.select(i,true); }
  EvolveGroup group;
  group.prepare(p,0);
  CHECK(group.pitchCount==128);
  CHECK(evolvePitch(e,group,0,96)==1200);
  CHECK(evolvePitch(e,group,127,96)==-1200);
  ph.cycle=12;
  group.prepare(p,0);
  CHECK(group.pitchCount==12);
  CHECK(evolvePitch(e,group,127,96)==0);
  e={};
  auto path="build/tests/key34.cct";
  REQUIRE(projectSave(&p,path)==0);
  EvolveRig other;
  REQUIRE(projectLoad(&other.p,path)==0);
  CHECK(other.p.grooveSettings.pitchKey==p.grooveSettings.pitchKey);
  CHECK_FALSE(other.p.phrases[0].evolve.enabled());
  std::remove(path);
}
}

namespace {
TEST_CASE_FIXTURE(EvolveRig,"Evolve cuts share a bounded source window across motions, tempos and SLI 128") {
  using namespace sampleMotion;
  using P=StartPattern;
  CHECK(duration(480,true,800,48000,48000)==18000);
  CHECK(duration(480,true,1200,48000,48000)==12000);
  CHECK(duration(150000,false,800,48000,48000)==7200);
  CHECK(duration(480,true,800,48000,4)==4);
  hit(0,0,false);
  auto& ph=p.phrases[0];
  auto& row=ph.rows[0];
  auto& a=p.instruments[0].chip.sample;
  auto& e=ph.evolve;
  e.select(0,true);
  auto get=[&](uint64_t grid){return resolve(a,row,0,e,1,1,0,96,grid,p.tickRate);};
  e.range={100000,900000,10000,P::Whole,2,100,0,1};
  const auto original=get(1);
  REQUIRE(original.valid());
  CHECK(original==get(1));
  CHECK_FALSE(original==get(2));
  e.range.eachHit=0;
  CHECK(get(1)==get(2));
  for (int i=1;i<=5;++i) {
    e.range.motion=i;
    for (unsigned j=0;j<128;++j) {
      auto cut=resolve(a,row,0,e,j+1,128,j,j,123,p.tickRate);
      REQUIRE(cut.valid());
      CHECK(cut.first>=72);
      CHECK(cut.last<=648);
      CHECK(cut.last-cut.first==80);
    }
  }
  e.range={0,5000,0,P::Current,5,100,1,0};
  CHECK(get(0).first==360);
  e.range={0,45000,0,P::Current,5,100,0,0};
  CHECK(get(0).first==360);
  CHECK(get(0).last==720);
  e.range={1,128,0,P::Chops,5,100,0,0};
  CHECK_FALSE(get(0).valid());
  a.slice=sampleEncodeSlice(sliceModeEqual,128);
  REQUIRE(touch::writeChop(row,127,0,p.pitchTable.length));
  CHECK(originalIndex(a,p.instruments[0],row,p.pitchTable.length,0)==127);
  auto last=get(0);
  REQUIRE(last.valid());
  CHECK(sliceAt(a,last.first)==127);
  CHECK(last.last==720);
  e.frozen=1;
  CHECK_FALSE(get(0).valid());
  row.dynamics.held=last;
  CHECK(get(1)==last);
  a.data[0]++;
  CHECK_FALSE(get(1).valid());
}

TEST_CASE_FIXTURE(EvolveRig,"Evolve Free Chop is heard, reported, frozen and written as an independent fixed Phrase") {
  hit(0,0,false);
  auto& ph=p.phrases[0];
  auto& e=ph.evolve;
  e.select(0,true);
  e.range={500000,1000000,20000,StartPattern::Whole,2,100,0,1};
  begin();
  auto samples=ticks(1);
  const auto now=read();
  REQUIRE(now.pattern==e.range);
  REQUIRE(now.cutRevision>0);
  auto heard=now.cuts[0];
  CHECK(heard.first==360);
  CHECK(heard.last==520);
  CHECK(std::any_of(samples.begin(),samples.end(),[](float v){return std::abs(v)>.001f;}));
  CHECK_FALSE(s->sampleVoices[0][0]->active());
  EvolveSettings frozen=e;
  frozen.frozen=1;
  frozen.frozenTick=96;
  Phrase copy{};
  REQUIRE(renderFrozenPhrase(p,0,frozen,copy,0,nullptr,0,now.cuts));
  CHECK(copy.rows[0].dynamics.cut==heard);
  CHECK_FALSE(copy.evolve.enabled());
  CHECK_FALSE(ph.rows[0].dynamics.cut.valid());
}

TEST_CASE_FIXTURE(EvolveRig,"Evolve CCT 35 saves active, frozen and printed windows, validates and downgrades") {
  const char* path="build/tests/cut35.cct";
  EvolveRig other;
  hit(0,0,false);
  hit(1,0,false);
  auto& ph=p.phrases[0];
  auto& e=ph.evolve;
  e.select(0,true);
  e.range={0,1000000,480,StartPattern::Whole,2,100,1,1};
  auto save=[&] {
    REQUIRE(projectSave(&p,path)==0);
    REQUIRE(projectLoad(&other.p,path)==0);
    std::ifstream in(path,std::ios::binary);
    return std::string(std::istreambuf_iterator<char>(in),{});
  };
  CHECK(save().find("Module 35.0")!=std::string::npos);
  CHECK(other.p.phrases[0].evolve.range==e.range);
  const SampleCut fixed{50,510,4000000001u};
  p.phrases[1].rows[0].dynamics.cut=fixed;
  e.frozen=1;
  ph.rows[0].dynamics.held=fixed;
  const auto text=save();
  CHECK(other.p.phrases[0].rows[0].dynamics.held==fixed);
  CHECK(other.p.phrases[1].rows[0].dynamics.cut==fixed);
  auto reject=[&](const std::string& str,const std::string& bad) {
    auto broken=text;
    auto at=broken.find(str);
    REQUIRE(at!=std::string::npos);
    broken.replace(at,str.size(),bad);
    std::ofstream(path,std::ios::binary)<<broken;
    CHECK(projectLoad(&other.p,path)!=0);
    CHECK(other.p.phrases[1].rows[0].dynamics.cut==fixed);
  };
  reject("windows 2","windows 1");
  reject("50 510","510 50");
  reject("4000000001","4294967296");
  reject("1000000 480","1000001 480");
  e={};
  ph.rows[0].dynamics.held={};
  CHECK(save().find("Module 35.0")!=std::string::npos);
  p.phrases[1].rows[0].dynamics.cut={};
  CHECK(save().find("Module 35.0")==std::string::npos);
  std::remove(path);
}
}

TEST_CASE_FIXTURE(EvolveRig,"Evolve cuts hold both endpoints through live reconfiguration until retrigger") {
  auto& a=p.instruments[0].chip.sample;
  SampleVoice voice{};
  voice.init(8000);
  voice.configure(&a,0,1,100,0,255,0,16000,0);
  voice.noteOn({},0,{320,600,1});
  REQUIRE(voice.playbackFrame()==320);
  float pcm[1500]{};
  voice.render(pcm,100);
  CHECK(voice.playbackFrame()==420);
  voice.configure(&a,0,.7f,100,0,255,0,16000,0,-1,-1,-1,-1,-1,4,0);
  voice.render(pcm,100);
  CHECK(voice.active());
  CHECK(voice.playbackFrame()==520);
  voice.render(pcm,120);
  CHECK_FALSE(voice.active());
  voice.noteOn();
  CHECK(voice.playbackFrame()==0);
  // The new four-way split ends at 180. The existing 3 ms de-click
  // tail continues for 24 frames at 8 kHz without reading past that cut.
  voice.render(pcm,179);
  CHECK(voice.playbackFrame()==179);
  voice.render(pcm,26);
  CHECK_FALSE(voice.active());
}

#include "touch_onsets.h"
#include <thread>

namespace {
TEST_CASE("Evolve Transient finds isolated attacks including inverted stereo, silence and block edges") {
  using namespace touch::onsets;
  for (uint32_t rate:{8000u,44100u,48000u,96000u,192000u}) {
    const unsigned edge=std::min(262144u,rate*6);
    InstrumentSample a{};
    a.sampleRate=rate;
    a.channels=2;
    a.end=255;
    a.frameCount=edge+rate;
    std::vector<int16_t> pcm(2*a.frameCount,0);
    a.data=pcm.data();
    auto scan=[&] {
      std::vector<Peak> all;
      for (uint32_t i=0;i<a.frameCount;) {
        Chunk block(a,i);
        auto points=block.scan();
        all.insert(all.end(),points.begin(),points.end());
        i=block.end;
      }
      return bank(std::move(all),rate,1234);
    };
    CHECK(scan().count==0);
    const uint32_t hits[]={0,rate/2,edge,edge+rate/2};
    for (int j=0;j<4;++j) {
      auto frame=hits[j];
      pcm[2*frame]=j==3 ? 0:24000/(j+1);
      pcm[2*frame+1]=-24000/(j+1);
    }
    const auto b=scan();
    CAPTURE(rate);
    REQUIRE(b.count==4);
    for (int j=0;j<4;++j) CHECK(b.frame[j]==hits[j]);
    CHECK(b.strength[0]==100);
    CHECK(b.strength[3]<b.strength[0]);
  }
}

TEST_CASE_FIXTURE(EvolveRig,"Evolve Transient preserves trim, filters by strength, follows Natural boundaries and avoids repeats") {
  using namespace sampleMotion;
  hit(0,0,false);
  auto& ph=p.phrases[0];
  const auto& row=ph.rows[0];
  auto& a=p.instruments[0].chip.sample;
  auto& e=ph.evolve;
  e.select(0,true);
  e.range={100000,900000,10000,StartPattern::Whole,2,100,0,1,101,1};
  OnsetBank b{onsetSource(a),{16,80,200,288,520,655},{80,100,22,82,65,99},6};
  auto choose=[&](uint32_t step,uint32_t prev=UINT32_MAX){
    return resolve(a,row,0,e,1,1,0,96,step,32,nullptr,&b,prev);
  };
  auto& cfg=e.range;
  uint32_t out[128]{};
  const auto area=search(fromSample(a),cfg);
  REQUIRE(starts(b,cfg,area,80,out)==4);
  cfg.transient=1;
  CHECK(starts(b,cfg,area,80,out)==1);
  CHECK(choose(0).first==80);
  CHECK(choose(0).last==648);
  cfg.transient=66;
  CHECK(starts(b,cfg,area,80,out)==3);
  auto last=choose(0);
  for (uint32_t k=1;k<120;++k) {
    auto next=choose(k,last.first);
    CHECK(next.first!=last.first);
    CHECK(next.last==(next.first==80?288u:next.first==288?520u:648u));
    last=next;
  }
  cfg.eachHit=0;
  CHECK(choose(1)==choose(2,choose(1).first));
  for (int mode=1;mode<=5;++mode) {
    cfg.motion=mode;
    auto natural=choose(1);
    CHECK((natural.first==80 || natural.first==288 || natural.first==520));
    CHECK(natural.last<=648);
    cfg.natural=0;
    auto ms=choose(1);
    CHECK(ms.last-ms.first==80);
    cfg.natural=1;
  }
  cfg.motion=2;
  cfg.natural=0;
  b.source++;
  CHECK(choose(5)==resolve(a,row,0,e,1,1,0,96,5,32));
  e.bypass=1;
  CHECK_FALSE(choose(5).valid());
}

TEST_CASE_FIXTURE(EvolveRig,"Evolve Transient background analysis ignores changed audio and retains real chop boundaries") {
  hit(0,0,false);
  auto& a=p.instruments[0].chip.sample;
  auto& e=p.phrases[0].evolve;
  e.select(0,true);
  e.range={0,1000000,480,StartPattern::Whole,2,100,1,1,66,1};
  a.slice=sampleEncodeSlice(sliceModeEqual,4);
  std::fill_n(a.data,a.frameCount,0);
  a.data[201]=24000;
  touch::onsets::Scanner scanner;
  scanner.request(p);
  CHECK_FALSE(scanner.poll(p));
  a.data[0]=30000;
  scanner.request(p);
  const auto expected=sampleMotion::onsetSource(a);
  for (int i=0;i<2000 && !scanner.poll(p);++i)
    std::this_thread::sleep_for(std::chrono::milliseconds(1));
  REQUIRE(p.onsets[0].source==expected);
  REQUIRE(p.onsets[0].count==1);
  CHECK(p.onsets[0].frame[0]==0);
  CHECK(a.slice==sampleEncodeSlice(sliceModeEqual,4));
  CHECK(a.data[201]==24000);
}

TEST_CASE_FIXTURE(EvolveRig,"Evolve Transient plays the heard region, holds the last hit and prints a fixed copy") {
  hit(0,0,false);
  auto& e=p.phrases[0].evolve;
  auto& a=p.instruments[0].chip.sample;
  p.onsets[0]={sampleMotion::onsetSource(a),{140,370,605},{100,60,90},3};
  e.select(0,true);
  e.range={0,1000000,480,StartPattern::Whole,2,100,1,1,66,1};
  begin();
  ticks(1);
  const auto heard=read();
  REQUIRE(heard.cutRevision>0);
  CHECK(heard.cuts[0].first==140);
  CHECK(heard.cuts[0].last==370);
  // 230 source frames, then 24 de-click frames. The first 250-frame
  // block still has four tail frames pending, with the read head stopped.
  CHECK(s->sampleVoices[0][0]->playbackFrame()==370);
  ticks(1);
  CHECK_FALSE(s->sampleVoices[0][0]->active());
  EvolveSettings held=e;
  held.frozen=1;
  held.frozenTick=127;
  Phrase copy{};
  REQUIRE(renderFrozenPhrase(p,0,held,copy,0,nullptr,0,heard.cuts));
  CHECK(copy.rows[0].dynamics.cut==heard.cuts[0]);
  CHECK_FALSE(copy.evolve.enabled());
  CHECK_FALSE(p.phrases[0].rows[0].dynamics.cut.valid());
}

TEST_CASE_FIXTURE(EvolveRig,"Evolve Transient CCT 36 restores ranked peaks and frozen cuts, rejects damaged data and downgrades") {
  const char* path="build/tests/transient36.cct";
  EvolveRig other;
  hit(0,0,false);
  hit(1,0,false);
  auto& ph=p.phrases[0];
  auto& e=ph.evolve;
  e.select(0,true);
  e.range={0,1000000,480,StartPattern::Whole,2,100,1,1,66,1};
  p.phrases[1].evolve=e;
  p.phrases[1].evolve.range.transient=0;
  p.phrases[1].evolve.range.natural=0;
  e.frozen=1;
  const SampleCut fixed{50,510,4000000001u};
  ph.rows[0].dynamics.held=fixed;
  p.onsets[0]={4000000001u,{50,510},{100,55},2};
  auto save=[&] {
    REQUIRE(projectSave(&p,path)==0);
    REQUIRE(projectLoad(&other.p,path)==0);
    std::ifstream in(path,std::ios::binary);
    return std::string(std::istreambuf_iterator<char>(in),{});
  };
  auto text=save();
  REQUIRE(text.find("Module 36.0")!=std::string::npos);
  CHECK(other.p.onsets[0].frame[1]==510);
  CHECK(other.p.onsets[0].strength[1]==55);
  CHECK(other.p.phrases[0].evolve.range==e.range);
  CHECK(other.p.phrases[0].rows[0].dynamics.held==fixed);
  CHECK(other.p.phrases[1].evolve.range.transient==0);
  auto reject=[&](const std::string& str,const std::string& bad) {
    auto broken=text;
    auto at=broken.find(str);
    REQUIRE(at!=std::string::npos);
    broken.replace(at,str.size(),bad);
    std::ofstream(path,std::ios::binary)<<broken;
    CHECK(projectLoad(&other.p,path)!=0);
    CHECK(other.p.phrases[0].rows[0].dynamics.held==fixed);
  };
  reject("banks 1","banks 0");
  reject("510 55","50 55");
  reject("510 55","510 120");
  reject("480 66 1","480 0 1");
  reject("480 66 1","480 102 1");
  p.onsets[0].count=128;
  for (unsigned i=0;i<128;++i) {
    p.onsets[0].frame[i]=4000000000u+i;
    p.onsets[0].strength[i]=100;
  }
  save();
  CHECK(other.p.onsets[0].count==128);
  CHECK(other.p.onsets[0].frame[127]==4000000127u);
  e.range.transient=0;
  e.range.natural=0;
  CHECK(save().find("Module 35.0")!=std::string::npos);
  CHECK(other.p.onsets[0].source==0);
  std::remove(path);
}
}

namespace {
TEST_CASE_FIXTURE(EvolveRig,"Evolve Beat maps all six grids independently of song tempo, respects trim and fixed time") {
  using namespace sampleMotion;
  auto& a=p.instruments[0].chip.sample;
  a.frameCount=8*8000;
  free(a.data);
  a.data=static_cast<int16_t*>(calloc(a.frameCount,sizeof(int16_t)));
  auto whole=fromSample(a);
  BeatSource src{onsetSource(a),0,120000};
  StartPattern cfg{0,1000000,480,StartPattern::Whole,2,100,1,1,0,1,4};
  for (int unit:{1,2,4,8,16,32}) {
    cfg.grid=unit;
    auto g=BeatGrid::make(a,src,cfg,whole,800);
    REQUIRE(g.count()==64u/unit);
    CHECK(BeatGrid::make(a,src,cfg,whole,1600).count()==g.count());
    for (int mode=1;mode<=5;++mode) {
      U prev=UINT32_MAX;
      for (U j=0;j<64;++j) {
        Move m{mode,j%4,j%4,4,1,j/16,j*24,1.,false,mode==2,100};
        auto w=g.choose(0,m,prev);
        CHECK(w.valid());
        CHECK(w.length()==1000u*unit);
        CHECK(w.first%w.length()==0);
        CHECK(w.last<=a.frameCount);
        if (mode==2) CHECK(w.first!=prev);
        prev=w.first;
      }
    }
  }
  cfg.grid=4;
  src.first=1;
  CHECK(BeatGrid::make(a,src,cfg,whole,800).count()==16);
  CHECK(BeatGrid::make(a,src,cfg,whole,800).cell(15).last==64000);
  cfg.high=999900;
  CHECK(BeatGrid::make(a,src,cfg,whole,800).count()==15);
  cfg.low=100000;
  auto g=BeatGrid::make(a,src,cfg,whole,800);
  CHECK(g.cell(g.begin).first==8001);
  cfg.natural=0;
  CHECK(BeatGrid::make(a,src,cfg,whole,800).cell(2).length()==3000);
  CHECK(BeatGrid::make(a,src,cfg,whole,1600).cell(2).length()==1500);
  cfg.unit=0; cfg.length=175000;
  CHECK(BeatGrid::make(a,src,cfg,whole,800).cell(2).length()==1400);
  cfg.high=100001;
  CHECK_FALSE(BeatGrid::make(a,src,cfg,whole,800).count());
  cfg.high=1000000;
  src.source^=1;
  CHECK_FALSE(BeatGrid::make(a,src,cfg,whole,800).count());
  cfg.grid=3;
  CHECK_FALSE(cfg.valid());
  cfg.grid=4;
  cfg.transient=1;
  CHECK_FALSE(cfg.valid());
}

TEST_CASE_FIXTURE(EvolveRig,"Evolve Beat starts at the anchor, updates during playback and freezes heard frames") {
  auto& ph=p.phrases[0];
  auto& e=ph.evolve;
  auto& a=p.instruments[0].chip.sample;
  for (int i=0;i<4;i++) { hit(0,i,false); e.select(i,true); }
  e.range={0,1000000,480,StartPattern::Whole,2,100,1,1,0,1,1};
  e.beats[0]={sampleMotion::onsetSource(a),10,240000};
  begin();
  ticks(1);
  auto heard=read();
  REQUIRE(heard.cutRevision);
  CHECK(heard.cuts[0].first==10);
  CHECK(heard.cuts[0].last==510);
  auto draft=ph;
  draft.evolve.beats[0].first=80;
  REQUIRE(chipnomadQueueRhythmPreview(s.get(),0,draft,p.grooveSettings));
  ticks(7);
  auto next=read();
  CHECK(next.beatStamp!=heard.beatStamp);
  CHECK_FALSE(next.cuts[0].valid());
  CHECK(next.cuts[1].first==80);
  CHECK(next.cuts[1].last==580);
  CHECK(e.beats[0].first==10);
  auto held=draft.evolve;
  held.frozen=1;
  held.frozenTick=next.ticks;
  Phrase copy{};
  REQUIRE(renderFrozenPhrase(p,0,held,copy,0,nullptr,0,next.cuts));
  CHECK(copy.rows[1].dynamics.cut==next.cuts[1]);
  CHECK_FALSE(copy.evolve.enabled());
  CHECK_FALSE(ph.rows[1].dynamics.cut.valid());
}

TEST_CASE_FIXTURE(EvolveRig,"Evolve Beat CCT 37 stores independent sources, reads Transient and rejects malformed grids") {
  const char* path="build/tests/beat37.cct";
  EvolveRig other;
  for (int i=0;i<2;++i) {
    hit(i,0,false);
    auto& e=p.phrases[i].evolve;
    e.select(0,true);
    e.range={0,1000000,480,StartPattern::Whole,2,100,1,1,0,1,4};
    e.beats[0]={101u+unsigned(i),20,127350u+unsigned(i)};
  }
  auto& e=p.phrases[0].evolve;
  e.beats[127]={303,17,80000};
  e.frozen=1;
  p.phrases[0].rows[0].dynamics.held={21,60,101};
  auto save=[&] {
    REQUIRE(projectSave(&p,path)==0);
    REQUIRE(projectLoad(&other.p,path)==0);
    std::ifstream in(path,std::ios::binary);
    return std::string(std::istreambuf_iterator<char>(in),{});
  };
  auto text=save();
  REQUIRE(text.find("Module 37.0")!=std::string::npos);
  REQUIRE(text.find("## AMBR grids 3")!=std::string::npos);
  CHECK(other.p.phrases[0].evolve.beats[127].milliBpm==80000);
  CHECK(other.p.phrases[1].evolve.beats[0].milliBpm==127351);
  CHECK(other.p.phrases[0].rows[0].dynamics.held.first==21);
  const std::string marker="## AMBR grid 0 0 101 20 127350";
  for (auto bad:{"0 0 0 20 127350","0 0 101 20 500001","0 128 101 20 127350",
                 "0 0 101 20 0","0 0 101 4294967295 127350","0 127 101 20 127350"}) {
    auto broken=text;
    REQUIRE(broken.find(marker)!=std::string::npos);
    broken.replace(broken.find(marker),marker.size(),std::string("## AMBR grid ")+bad);
    std::ofstream(path,std::ios::binary)<<broken;
    CHECK(projectLoad(&other.p,path)!=0);
    CHECK(other.p.phrases[0].evolve.beats[0].milliBpm==127350);
  }
  e.range.grid=0;
  e.range.transient=66;
  p.onsets[0]={101,{50,150},{100,30},2};
  CHECK(save().find("Module 37.0")!=std::string::npos);
  CHECK(other.p.onsets[0].count==2);
  CHECK(other.p.phrases[1].evolve.beats[0].source==102);
  p.phrases[1].evolve={};
  CHECK(save().find("Module 36.0")!=std::string::npos);
  CHECK_FALSE(other.p.phrases[0].evolve.beats[0].valid());
  std::remove(path);
}
}

TEST_CASE_FIXTURE(EvolveRig,"Evolve Beat song tempo expires the old marker and resumes on the next usable hit") {
  auto& ph=p.phrases[0];
  auto& e=ph.evolve;
  auto& a=p.instruments[0].chip.sample;
  free(a.data);
  a.frameCount=4000;
  a.data=static_cast<int16_t*>(calloc(a.frameCount,sizeof(int16_t)));
  REQUIRE(a.data);
  std::fill_n(a.data,a.frameCount,2048);
  hit(0,0,false);
  e.select(0,true);
  e.range={0,1000000,960,StartPattern::Whole,2,100,1,1,0,0,4};
  e.beats[0]={sampleMotion::onsetSource(a),80,120000};
  p.tickRate=60;
  begin();
  ticks(1);
  REQUIRE(read().cuts[0].first==80);
  REQUIRE(read().cuts[0].last==3280);
  p.tickRate=32;
  REQUIRE(chipnomadQueueProjectRefresh(s.get()));
  ticks(3);
  CHECK_FALSE(read().cuts[0].valid());
  CHECK(read().cutRevision==0);
  ticks(108);
  CHECK_FALSE(read().cuts[0].valid());
  p.tickRate=72;
  REQUIRE(chipnomadQueueProjectRefresh(s.get()));
  ticks(65);
  CHECK(read().cuts[0].first==80);
  CHECK(read().cuts[0].last==2747);
}

TEST_CASE("Evolve Beat only moving song-relative lengths depend on project tempo") {
  EvolveSettings e{};
  e.range={0,1000000,480,StartPattern::Whole,2,100,1,1,0,0,4};
  auto depends=[&] { return sampleMotion::readingStamp(e,32)!=sampleMotion::readingStamp(e,60); };
  CHECK(depends());
  e.frozen=1;
  CHECK_FALSE(depends());
  e.frozen=0; e.range.natural=1;
  CHECK_FALSE(depends());
  e.range.grid=0; e.range.transient=50;
  CHECK_FALSE(depends());
  e.range.natural=0; e.range.unit=0;
  CHECK_FALSE(depends());
  e.range.unit=1;
  CHECK(depends());
  e.range.transient=0;
  CHECK(depends());
  e.range.scope=StartPattern::Current;
  CHECK_FALSE(depends());
}

TEST_CASE_FIXTURE(EvolveRig,"Evolve preview updates both tracks sharing a phrase when the selected row changes") {
  hit(0,0); hit(0,1,false);
  p.chains[1].rows[0].phrase=0;
  auto& e=p.phrases[0].evolve;
  e.velocityMode=EvolveSettings::Classic;
  e.frozen=1;
  e.frozenTick=96;
  begin();
  ticks(1);
  const float first=gain();
  REQUIRE(first<.5f);
  CHECK(gain(1)==first);
  auto draft=p.phrases[0];
  draft.evolve.select(0,false);
  draft.evolve.select(1,true);
  REQUIRE(chipnomadQueueRhythmPreview(s.get(),0,draft,p.grooveSettings));
  ticks(7);
  CHECK(gain()==first);
  CHECK(gain(1)==first);
  CHECK_FALSE(p.phrases[0].evolve.selected(1));
}

namespace {
TEST_CASE_FIXTURE(EvolveRig,"Evolve Activity matches Preview 32 study orders in both directions and frozen copies") {
  for (int i=0;i<16;i+=2) hit(0,i);
  auto& ph=p.phrases[0];
  auto& e=ph.evolve;
  e.seed=1123; e.activity=50; e.velocity=75; e.velocityMode=EvolveSettings::Rotate; e.recovery=1;
  EvolveGroup g;
  g.prepare(p,0);
  // Zero-based hit order in the first two study cycles, from first rest to last.
  const char* orders[][2]={{"73516240","73516240"},{"04267351","15370462"},
    {"34576021","62573014"},{"73516240","04627351"},{"76403215","76403125"},{"01726354","12037465"}};
  for (int m=0;m<6;++m) for (int pass=0;pass<2;++pass) for (int grow=0;grow<2;++grow) {
    e.activityMode=m; e.buildActivity=grow;
    const unsigned start=192*pass;
    e.frozen=0;
    for (int i=0;i<8;++i) {
      const int row=2*(orders[m][pass][i]-'0');
      CHECK(g.rests(e,row,start)==bool(grow && i<4));
      CHECK(g.rests(e,row,start+48)==bool(i<2));
      CHECK(g.rests(e,row,start+96)==bool(!grow && i<4));
      CHECK(g.rests(e,row,start+144)==bool(i<2));
      CHECK(g.restOrder[row]==i+1);
    }
    const auto sparse=start+(grow ? 0:96);
    e.protect(0,true); e.protect(8,true); e.frozen=1; e.frozenTick=sparse;
    Phrase copy{};
    REQUIRE(renderFrozenPhrase(p,0,e,copy));
    CHECK_FALSE(copy.evolve.enabled());
    int n=0;
    for (int i=0;i<16;i+=2) {
      const bool rest=g.rests(e,i,99999);
      CHECK(bool(copy.rows[i].dynamics.rest)==rest);
      CHECK_FALSE(ph.rows[i].dynamics.rest);
      if (i==0 || i==8) CHECK_FALSE(rest);
      n+=rest;
    }
    CHECK(n==4);
    e.protect(0,false); e.protect(8,false);
  }
}

TEST_CASE_FIXTURE(EvolveRig,"Evolve Activity counts protected source hits across Cycle, length and all 128 steps") {
  auto& ph=p.phrases[0];
  for (int i=0;i<16;++i) hit(0,i);
  auto& e=ph.evolve;
  e.activity=100; e.buildActivity=1;
  e.protect(0,true); e.protect(15,true);
  touch::LengthEdit edit{16,128,0};
  edit.repeat=true;
  REQUIRE(edit.apply(ph));
  REQUIRE(e.protectedHit(127));
  EvolveGroup g;
  for (int c:{0,1,5,16,35,65,112,128}) {
    ph.cycle=c; ph.continueCycle=1;
    g.prepare(p,0);
    for (int m=0;m<6;++m) {
      e.activityMode=m;
      for (int i=0;i<128;++i) {
        const bool reachable=!c || i<c;
        CHECK(e.protectedHit(i)==bool(i%16==0 || i%16==15));
        CHECK(g.rests(e,i,0)==bool(reachable && !e.protectedHit(i)));
        CHECK_FALSE(g.rests(e,i,4000000000u));
      }
    }
  }
  ph.cycle=0;
  edit={128,16,0}; edit.confirm=true;
  REQUIRE(edit.apply(ph));
  CHECK_FALSE(e.protectedHit(16));
  CHECK_FALSE(e.protectedHit(127));
  CHECK(e.protectedHit(15));
  e.remove(15);
  CHECK_FALSE(e.protectedHit(15));
  for (int i=0;i<15;++i) e.protect(i,true);
  g.prepare(p,0);
  for (int i=0;i<16;++i) CHECK_FALSE(g.rests(e,i,0));
}

TEST_CASE_FIXTURE(EvolveRig,"Evolve Activity Build changes live without restarting and Protect survives Freeze") {
  p.instruments[0].chip.sample.frameCount=32;
  for (int i=0;i<16;i+=2) hit(0,i,false);
  auto draft=p.phrases[0];
  auto& e=draft.evolve;
  for (int i=0;i<16;i+=2) e.select(i,true);
  e.activity=75; e.buildActivity=1; e.duration=4; e.activityMode=EvolveSettings::RestWave;
  e.protect(0,true); e.protect(8,true);
  begin();
  const auto dry=evolveOnsets(ticks(96));
  REQUIRE(dry.size()==8);
  auto listen=[&] {
    REQUIRE(chipnomadQueueRhythmPreview(s.get(),0,draft,p.grooveSettings));
    return evolveOnsets(ticks(96,117));
  };
  CHECK(listen()==std::vector<int>{dry[0],dry[4]});
  e.frozen=1; e.frozenTick=0;
  for (int m=0;m<6;++m) {
    if (m==EvolveSettings::FollowVelocity) continue;
    e.activityMode=m; e.activity=50;
    EvolveGroup group;
    group.prepare(p,0,e);
    std::vector<int> expected;
    for (int i=0;i<8;++i) if (!group.rests(e,2*i,0)) expected.push_back(dry[i]);
    CHECK(listen()==expected);
  }
  e.buildActivity=0;
  CHECK(listen()==dry);
  e.buildActivity=1; e.bypass=1;
  CHECK(listen()==dry);
  REQUIRE(chipnomadQueueProjectRefresh(s.get()));
  CHECK(evolveOnsets(ticks(96))==dry);
  CHECK_FALSE(p.phrases[0].evolve.enabled());
}

TEST_CASE_FIXTURE(EvolveRig,"Evolve Activity CCT 38 validates mode, Build and Protect and preserves older formats") {
  const char* path="build/tests/activity38.cct";
  EvolveRig other;
  auto& ph=p.phrases[0];
  ph.length=128;
  for (int i:{0,31,32,63,64,95,96,127}) hit(0,i);
  auto& e=ph.evolve;
  e.activity=75; e.velocity=0;
  auto save=[&] {
    REQUIRE(projectSave(&p,path)==0);
    REQUIRE(projectLoad(&other.p,path)==0);
    std::ifstream in(path,std::ios::binary);
    return std::string(std::istreambuf_iterator<char>(in),{});
  };
  const auto old=save();
  REQUIRE(old.find("Module 22.0")!=std::string::npos);
  for (int i:{0,63,64,127}) e.protect(i,true);
  e.buildActivity=1; e.activityMode=EvolveSettings::RestWave;
  const auto text=save();
  REQUIRE(text.find("Module 38.0")!=std::string::npos);
  const auto& loaded=other.p.phrases[0].evolve;
  CHECK(loaded.buildActivity==1);
  CHECK(loaded.activityMode==EvolveSettings::RestWave);
  for (int i=0;i<128;++i) CHECK(loaded.protectedHit(i)==e.protectedHit(i));
  const std::string key=" 75 5 1 1 2147483648 1 2147483648 ";
  REQUIRE(text.find(key)!=std::string::npos);
  for (auto bad:{" 75 6 1 1 0 0 0 "," 75 1 1 1 0 0 0 "," 75 2 2 0 0 0 0 ",
                 " 75 4 1 2 0 0 0 "," 75 3 1 4294967296 0 0 0 "," 75 0 0 0 0 0 0 ",
                 " 0 3 0 0 0 0 0 "," 75 3 0 0 -1 0 0 "}) {
    auto broken=text;
    broken.replace(broken.find(key),key.size(),bad);
    std::ofstream(path,std::ios::binary)<<broken;
    CHECK(projectLoad(&other.p,path)!=0);
    CHECK(loaded.protectedHit(127));
  }
  e.memory=60; e.healing=2; e.frozen=1; e.frozenTick=4000000000u; e.heldLoad[127]=240;
  e.range={0,1000000,480,StartPattern::Whole,2,100,1,1,0,1,4};
  e.beats[0]={101,20,127350};
  e.velocity=75; e.activityMode=EvolveSettings::FollowVelocity;
  REQUIRE(save().find("Module 38.0")!=std::string::npos);
  CHECK(loaded.followsVelocity());
  CHECK(loaded.beats[0].milliBpm==127350);
  CHECK(loaded.frozenTick==4000000000u);
  CHECK(loaded.heldLoad[127]==240);
  CHECK(loaded.protectedHit(127));
  e.range={}; e.beats[0]={}; e.velocity=e.memory=e.healing=e.frozen=e.activityMode=0;
  e.frozenTick=e.heldLoad[127]=0;
  e.buildActivity=0;
  REQUIRE(save().find("Module 38.0")!=std::string::npos);
  for (int i=0;i<128;++i) e.protect(i,false);
  CHECK(save()==old);
  CHECK_FALSE(loaded.hasProtection());
  CHECK_FALSE(loaded.buildActivity);
  std::remove(path);
}
}

namespace {
void enableFill(Phrase& ph,int extra=4) {
  auto& e=ph.evolve;
  e.velocity=0; e.seed=1123; e.activity=50;
  e.fill={StepMask{},uint8_t(extra),1,15,45};
  for (int i=0;i<ph.steps();++i) e.fill.range|=StepMask::single(i);
  e.duration=0; e.recovery=1;
}
float fillPeak(const std::vector<float>& audio,int step) {
  float peak=0;
  for (int i=step*1500;i<step*1500+220;i++) peak=std::max(peak,std::abs(audio[2*i]));
  return peak;
}
TEST_CASE_FIXTURE(EvolveRig,"Fill uses the written donor, protects barriers and includes the end of a long selection") {
  auto& ph=p.phrases[0];
  for (int i=0;i<16;i+=4) hit(0,i);
  enableFill(ph);
  auto& e=ph.evolve;
  evolveFill::Plan plan;
  plan.prepare(p,ph,e.fill.range);
  CHECK(plan.sources==4);
  CHECK(plan.count==12);
  int order=0;
  for (int row:{2,10,6,14,1,9,5,13,3,11,7,15}) CHECK(plan.rank[row]==++order);
  for (int tick=0;tick<=96;tick++) {
    CHECK(plan.active(e,tick)==plan.active(e,192-tick));
    CHECK(plan.active(e,tick)==(tick*4+48)/96);
  }
  e.fill.extra=12;
  ph.rows[1].fx[1].value=3;
  ph.rows[5].dynamics.rest=1;
  ph.rows[9].note=NOTE_OFF;
  ph.rows[13].noteEQ.q[1]=7;
  plan.prepare(p,ph,e.fill.range);
  CHECK(!plan.count);
  phraseClear(&ph); ph.length=128;
  hit(0,0); hit(0,64); enableFill(ph,127);
  e.fill.range^=StepMask::single(12);
  plan.prepare(p,ph,e.fill.range);
  CHECK(plan.count==74);
  CHECK_FALSE(plan.from[13]);
  CHECK(plan.from[127]==65);
  ph.cycle=12;
  plan.prepare(p,ph,e.fill.range);
  CHECK(plan.count==11);
  CHECK_FALSE(plan.from[127]);
  ph.cycle=0;
  p.instruments[0].chip.sample.slice=sampleEncodeSlice(sliceModeEqual,128);
  ph.rows[64].fx[2]={fxSLI,128};
  plan.prepare(p,ph,e.fill.range);
  PhraseRow dst{};
  REQUIRE(plan.resolve(ph,e,127,96,dst));
  CHECK(dst.fx[2].command==fxSLI);
  CHECK(dst.fx[2].value==128);
  CHECK(dst.hasTrim());
  CHECK(dst.dynamics.input==100);
  CHECK(dst.volume>=15);
  CHECK(dst.volume<=45);
  CHECK(ph.rows[127].note==EMPTY_VALUE_8);
  ph.rows[127].timing=-2;
  CHECK_FALSE(plan.resolve(ph,e,127,96,dst));
}

TEST_CASE_FIXTURE(EvolveRig,"Fill auditions under transport and cancels while protecting inherited volume") {
  auto& ph=p.phrases[0];
  p.instruments[0].chip.sample.frameCount=64;
  hit(0,0,false);
  ph.rows[2].note=48;
  auto draft=ph;
  draft.evolve.select(0,true);
  enableFill(draft,1);
  auto& e=draft.evolve;
  e.fill.low=e.fill.high=25;
  e.frozen=1; e.frozenTick=96;
  begin();
  const auto initial=ticks(96);
  REQUIRE(fillPeak(initial,2)>.001);
  auto preview=[&] {
    REQUIRE(chipnomadQueueRhythmPreview(s.get(),0,draft,p.grooveSettings));
    return ticks(96,117);
  };
  auto wet=preview();
  CHECK(fillPeak(wet,1)/fillPeak(initial,0)==doctest::Approx(.25).epsilon(.001));
  CHECK(fillPeak(wet,2)==doctest::Approx(fillPeak(initial,2)));
  CHECK(fillPeak(wet,3)<.0001f);
  e.fill.ghost=0;
  CHECK(fillPeak(preview(),1)==doctest::Approx(fillPeak(initial,0)));
  e.bypass=1;
  CHECK(fillPeak(preview(),1)<.0001f);
  e.bypass=0;
  CHECK(fillPeak(preview(),1)>.001f);
  REQUIRE(chipnomadQueueProjectRefresh(s.get()));
  CHECK(fillPeak(ticks(96),1)<.0001f);
  CHECK_FALSE(ph.evolve.enabled());
  CHECK(ph.rows[1].note==EMPTY_VALUE_8);
}

TEST_CASE("Fill and Ghost Notes match full and frozen copies, Cycle, Recovery and different render blocks") {
  auto render=[](int block,bool frozen,bool printed,int cycle,bool swing) {
    EvolveRig x;
    auto& ph=x.p.phrases[0];
    x.p.instruments[0].chip.sample.frameCount=64;
    for (int i=0;i<16;i+=4) x.hit(0,i);
    enableFill(ph,12);
    auto& e=ph.evolve;
    ph.cycle=cycle; ph.continueCycle=cycle!=0;
    e.frozen=frozen; e.frozenTick=frozen ? 96:0;
    if (swing) x.p.grooveSettings.global=62;
    if (printed) {
      auto original=ph;
      REQUIRE(touch::saveEvolvedPhrase(x.p,0,0,0,0,e)==touch::UniqueResult::changed);
      REQUIRE(!memcmp(&ph,&original,sizeof(ph)));
      const auto id=x.p.chains[0].rows[0].phrase;
      REQUIRE(id>0);
      REQUIRE_FALSE(x.p.phrases[id].evolve.enabled());
      CHECK(x.p.phrases[id].rows[1].hasTrim());
    }
    x.begin();
    return x.ticks(384,block);
  };
  for (int c:{0,11}) for (bool swing:{false,true}) {
    auto dynamic=render(250,false,false,c,swing);
    CHECK(dynamic==render(117,false,false,c,swing));
    if (!c && !swing) {
      int count=0;
      for (int i=0;i<16;++i) count+=fillPeak(dynamic,i)>.0001f;
      CHECK(count==10);
      for (int i=0;i<32;++i) CHECK(fillPeak(dynamic,i)==doctest::Approx(fillPeak(dynamic,i+32)));
    }
    auto real=render(64,true,false,c,swing);
    auto copy=render(512,true,true,c,swing);
    float delta=0.f;
    for (size_t i=0;i<real.size();i++) delta=std::max(delta,std::abs(real[i]-copy[i]));
    CHECK(delta<.00002f);
    CHECK(evolveOnsets(real,.0001f).size()==64);
  }
}

TEST_CASE_FIXTURE(EvolveRig,"Fill CCT 39 preserves Beat, Memory, mixed phrases, bounds and old formats") {
  const char* path="build/tests/fill39.cct";
  EvolveRig other;
  auto& ph=p.phrases[0];
  ph.length=128;
  for (int i:{0,64,126}) hit(0,i);
  hit(1,0);
  enableFill(ph,120);
  auto& e=ph.evolve;
  e.protect(0,true); e.frozen=1; e.frozenTick=4000000000u;
  e.memory=60; e.healing=2; e.heldLoad[64]=220;
  auto roundTrip=[&] {
    REQUIRE(projectSave(&p,path)==0);
    REQUIRE(projectLoad(&other.p,path)==0);
    std::ifstream in(path,std::ios::binary);
    return std::string(std::istreambuf_iterator<char>(in),{});
  };
  auto text=roundTrip();
  REQUIRE(text.find("Module 39.0")!=std::string::npos);
  const auto& loaded=other.p.phrases[0].evolve;
  REQUIRE(loaded.fill==e.fill);
  CHECK_FALSE(other.p.phrases[1].evolve.filling());
  CHECK(loaded.protectedHit(0));
  CHECK(loaded.heldLoad[64]==220);
  CHECK(loaded.frozenTick==e.frozenTick);
  const std::string needle=" 120 1 15 45 4294967295 4294967295 4294967295 4294967295 ";
  REQUIRE(text.find(needle)!=std::string::npos);
  for (auto bad:{" 128 1 15 45 1 0 0 0 "," 3 2 15 45 1 0 0 0 "," 3 0 15 9 1 0 0 0 ",
                 " 3 1 0 45 1 0 0 0 "," 1 1 15 100 1 0 0 0 "," 1 1 15 45 0 0 0 0 "}) {
    std::ofstream(path,std::ios::binary)<<std::string(text).replace(text.find(needle),needle.size(),bad);
    CHECK(projectLoad(&other.p,path)!=0);
    CHECK(loaded.fill==e.fill);
  }
  e.range={0,1000000,480,StartPattern::Whole,2,100,1,1,0,1,4};
  e.beats[0]={101,20,127350};
  roundTrip();
  CHECK(loaded.beats[0].milliBpm==127350);
  e.fill={};
  CHECK(roundTrip().find("Module 38.0")!=std::string::npos);
  CHECK_FALSE(loaded.filling());
  std::remove(path);
}
}

namespace {
TEST_CASE("Fill renders the same eight hits in frozen and printed WAVs and stems") {
  for (bool stems:{false,true}) {
    auto output=[&](bool printed) {
      EvolveRig x;
      x.p.tracksCount=1;
      x.p.instruments[0].chip.sample.frameCount=64;
      auto& ph=x.p.phrases[0];
      for (int i=0;i<16;i+=4) x.hit(0,i);
      enableFill(ph);
      ph.evolve.frozen=1; ph.evolve.frozenTick=96;
      ph.evolve.fill.low=ph.evolve.fill.high=25;
      if (printed) REQUIRE(touch::saveEvolvedPhrase(x.p,0,0,0,0,ph.evolve)==touch::UniqueResult::changed);
      const char* base=stems ? "build/tests/fill-stem":"build/tests/fill.wav";
      const char* path=stems ? "build/tests/fill-stem-01.wav":base;
      ExporterWAV out(base,&x.p,0,48000,16,1.f,stems);
      int guard=0;
      while (out.next()!=-1) REQUIRE(++guard<40);
      REQUIRE(out.finish()==0);
      InstrumentSample wav{};
      char error[128]{};
      REQUIRE(sampleLoadWav16(path,&wav,error,sizeof(error))==0);
      std::remove(path);
      std::unique_ptr<int16_t,decltype(&std::free)> pcm(wav.data,std::free);
      std::vector<int> peaks;
      int last=-48000;
      for (int i=0;i<int(wav.frameCount);++i) if (pcm.get()[2*i]>40) {
        if (i-last>4800) peaks.push_back(0);
        peaks.back()=std::max(peaks.back(),int(pcm.get()[2*i]));
        last=i;
      }
      REQUIRE(peaks.size()==8);
      for (int i=0;i<8;i+=2) CHECK(std::abs(4*peaks[i+1]-peaks[i])<=5);
      return peaks;
    };
    auto held=output(false),copy=output(true);
    for (int i=0;i<8;++i) CHECK(std::abs(held[i]-copy[i])<=2);
  }
}
}

namespace {
TEST_CASE("Fill preserves the attack grid on a shared phrase with directed Drift and an Interaction follower") {
  auto run=[](DriftSettings drift,int block,bool printed) {
    EvolveRig x;
    auto& ph=x.p.phrases[0];
    x.p.instruments[0].chip.sample.frameCount=64;
    for (int i=0;i<16;i+=4) x.hit(0,i);
    enableFill(ph);
    auto& e=ph.evolve;
    e.frozen=1; e.frozenTick=96;
    auto& g=x.p.grooveSettings;
    g.drift[0]=drift;
    g.global=58;
    g.interaction[1]={1,80,3};
    if (printed) {
      Phrase copy;
      REQUIRE(renderFrozenPhrase(x.p,0,e,copy));
      ph=copy;
    }
    x.p.chains[1].rows[0].phrase=0;
    x.begin();
    return x.ticks(384,block);
  };
  for (auto drift:{DriftSettings{},DriftSettings{12,0,35},
       DriftSettings{17,1,0,DriftSettings::Behind,0,DriftSettings::Hold},
       DriftSettings{14,1,0,DriftSettings::Ahead,0,DriftSettings::Hold}}) {
    CAPTURE(int(drift.direction)); CAPTURE(drift.amount);
    const auto live=run(drift,117,false);
    for (bool print:{false,true}) {
      auto ref=run(drift,250,print);
      float delta=0.f;
      for (size_t i=0;i<ref.size();++i) delta=std::max(delta,std::abs(ref[i]-live[i]));
      CHECK(delta<.00002f);
    }
  }
}
}

namespace {
void existingPattern(EvolveRig& x,int id=0) {
  auto& ph=x.p.phrases[id];
  for (int i=0;i<4;i++) {
    x.hit(id,i*4);
    ph.rows[i*4].note=48+i%3;
  }
  enableFill(ph);
  auto& e=ph.evolve;
  e.seed=1; e.fill.existing=1;
  e.frozen=1; e.frozenTick=96;
}
TEST_CASE_FIXTURE(EvolveRig,"Existing keeps all Fill ranks and changes only the borrowed sound") {
  auto& ph=p.phrases[0];
  existingPattern(*this);
  auto e=ph.evolve;
  auto original=ph;
  evolveFill::Plan repeat,plan;
  repeat.prepare(p,ph,e.fill.range);
  plan.prepareFor(p,ph,e);
  REQUIRE(plan.count==12);
  REQUIRE(plan.sources==4);
  // A,B,C,A with seed 1 in the offline study gives B,C,A,B.
  int notes[]={49,50,48,49};
  for (int i=0;i<16;++i) {
    CHECK(plan.rank[i]==repeat.rank[i]);
    if (i%4!=2) continue;
    PhraseRow r{},ref{};
    REQUIRE(plan.resolve(ph,e,i,96,r));
    REQUIRE(repeat.resolve(ph,e,i,96,ref));
    CHECK(r.note==notes[i/4]);
    CHECK(r.dynamics.gain==ref.dynamics.gain);
    CHECK(r.dynamics.input==100);
  }
  e.frozen=0;
  for (int amount=1;amount<=12;++amount) {
    e.fill.extra=amount;
    for (int t:{0,24,48,72,96,120,144,168,192}) {
      evolveFill::Plan changed;
      changed.prepareFor(p,ph,e);
      CHECK(!memcmp(changed.from,plan.from,sizeof(plan.from)));
      CHECK(changed.active(e,t)==repeat.active(e,t));
      CHECK(changed.active(e,t)==plan.active(e,t+192));
    }
  }
  e.fill.extra=4; e.fill.ghost=0;
  PhraseRow full{};
  REQUIRE(plan.resolve(ph,e,2,96,full));
  CHECK(full.note==49);
  CHECK(full.volume==100);
  CHECK_FALSE(full.hasTrim());
  CHECK(!memcmp(&ph,&original,sizeof(ph)));
  ph.rows[6].timing=-1;
  plan.prepareFor(p,ph,e);
  CHECK(!plan.from[6]);
  CHECK(!plan.from[7]);
  for (int i:{1,2,3,5}) CHECK(plan.from[i]<=5);
  for (int i:{9,10,11,13,14,15}) CHECK(plan.from[i]>=9);
  e.fill.range=StepMask(255);
  plan.prepareFor(p,ph,e);
  for (int i=8;i<16;i++) CHECK(!plan.from[i]);
  ph.cycle=4;
  plan.prepareFor(p,ph,e);
  REQUIRE(plan.count==3);
  for (int i=1;i<=3;i++) CHECK(plan.from[i]==1);
}

TEST_CASE_FIXTURE(EvolveRig,"Existing uses the saved source from the draft, live preview, Bypass and Cancel") {
  auto& ph=p.phrases[0];
  existingPattern(*this);
  auto& sample=p.instruments[0].chip.sample;
  sample.frameCount=64;
  auto& e=ph.evolve;
  e.fill.existing=0;
  e.fill.low=e.fill.high=25;
  ph.rows[4].volume=40;
  begin();
  const auto dry=ticks(96);
  const float base=fillPeak(dry,2);
  REQUIRE(base>.0001f);
  auto draft=ph;
  auto preview=[&] {
    REQUIRE(chipnomadQueueRhythmPreview(s.get(),0,draft,p.grooveSettings));
    return ticks(96,117);
  };
  draft.evolve.fill.existing=1;
  auto wet=preview();
  CHECK(fillPeak(wet,2)/base==doctest::Approx(.40).epsilon(.004));
  for (int i:{0,4,8,12}) CHECK(fillPeak(dry,i)==doctest::Approx(fillPeak(wet,i)).epsilon(.001));
  draft.evolve.bypass=1;
  CHECK(fillPeak(preview(),2)<.00001f);
  draft.evolve.bypass=0;
  draft.evolve.fill.ghost=0;
  CHECK(fillPeak(preview(),2)/base==doctest::Approx(1.6).epsilon(.006));
  REQUIRE(chipnomadQueueProjectRefresh(s.get()));
  CHECK(fillPeak(ticks(96),2)==doctest::Approx(base));
  CHECK_FALSE(ph.evolve.fill.existing);
  CHECK(ph.rows[2].note==EMPTY_VALUE_8);
}

TEST_CASE("Existing preserves instrument and volume before an inherited hit and next phrase") {
  auto heard=[](bool fill,bool across,bool ghost) {
    EvolveRig x;
    auto& p=x.p;
    auto& ph=p.phrases[0];
    p.instruments[0].chip.sample.frameCount=64;
    auto& inst=p.instruments[1];
    getInstrumentFunctions(InstrumentType::Sample).init(&inst);
    inst.volume=160;
    auto& a=inst.chip.sample;
    a.channels=1;a.sampleRate=8000;a.frameCount=64;
    a.attack=a.decay=a.release=0;a.sustain=255;
    a.data=static_cast<int16_t*>(malloc(64*sizeof(int16_t)));
    REQUIRE(a.data);
    std::fill_n(a.data,64,-4096);
    x.hit(0,0);x.hit(0,4);
    ph.rows[0].instrument=1;ph.rows[0].volume=40;
    p.song[0][1]=EMPTY_VALUE_16;
    if (across) {
      p.chains[0].rows[1].phrase=1;
      p.phrases[1].rows[0].note=48;
    } else ph.rows[8].note=48;
    if (fill) {
      enableFill(ph,14);
      auto& e=ph.evolve;
      e.frozen=1; e.frozenTick=96;
      e.fill.ghost=ghost; e.fill.existing=1;
      evolveFill::Plan a; a.prepareFor(p,ph,e);
      for (int i=5;i<(across?16:8);i++) CHECK(a.from[i]==5);
    } else ph.evolve={};
    x.begin();
    auto pcm=x.ticks(120,117);
    const int pos=across?16:8;
    const auto it=pcm.begin()+pos*3000;
    return *std::max_element(it,it+320);
  };
  for (bool across:{false,true}) {
    const float ref=heard(false,across,false);
    REQUIRE(ref>.0001f);
    for (bool ghost:{false,true}) CHECK(heard(true,across,ghost)==doctest::Approx(ref));
  }
}

TEST_CASE_FIXTURE(EvolveRig,"Existing CCT 40 saves mixed sources, rejects malformed flags and falls back to 39") {
  EvolveRig other;
  existingPattern(*this,0);
  existingPattern(*this,1);
  auto& a=p.phrases[0].evolve;
  auto& b=p.phrases[1].evolve;
  a.fill.existing=0;
  b.protect(0,true);
  b.range={0,1000000,480,StartPattern::Whole,2,100,1,1,0,1,4};
  b.beats[0]={101,20,127350};
  b.memory=40; b.healing=2; b.heldLoad[8]=192;
  const char* path="build/tests/existing40.cct";
  auto roundTrip=[&] {
    REQUIRE(projectSave(&p,path)==0);
    REQUIRE(projectLoad(&other.p,path)==0);
    std::ifstream in(path,std::ios::binary);
    return std::string(std::istreambuf_iterator<char>(in),{});
  };
  auto text=roundTrip();
  REQUIRE(text.find("Module 40.0")!=std::string::npos);
  const auto& loaded=other.p.phrases[1].evolve;
  CHECK(loaded.fill==b.fill);
  CHECK(loaded.frozenTick==96);
  CHECK(loaded.protectedHit(0));
  CHECK(loaded.heldLoad[8]==192);
  CHECK(loaded.beats[0].milliBpm==127350);
  CHECK(other.p.phrases[0].evolve.fill==a.fill);
  const std::string field=" 4 1 15 45 65535 0 0 0 1 ";
  const auto start=text.find(field);
  REQUIRE(start!=std::string::npos);
  for (auto v:{"2","-1","0","99999999999","x"}) {
    auto bad=text;
    bad.replace(start+field.size()-2,1,v);
    std::ofstream(path,std::ios::binary)<<bad;
    CHECK(projectLoad(&other.p,path)!=0);
    CHECK(loaded.fill==b.fill);
  }
  b.fill.existing=0;
  REQUIRE(roundTrip().find("Module 39.0")!=std::string::npos);
  CHECK(!loaded.fill.existing);
  a.fill.existing=1;
  REQUIRE(roundTrip().find("Module 40.0")!=std::string::npos);
  CHECK(!loaded.fill.existing);
  CHECK(other.p.phrases[0].evolve.fill.existing==1);
  std::remove(path);
}
}

namespace {
void existingChops(EvolveRig& x,bool printed,int cycle=0) {
  existingPattern(x);
  x.p.phrases[0].cycle=cycle;
  x.p.phrases[0].continueCycle=cycle!=0;
  auto& ph=x.p.phrases[0];
  auto& e=ph.evolve;
  e.fill.low=e.fill.high=25;
  auto& sample=x.p.instruments[0].chip.sample;
  sample.frameCount=256;
  sample.slice=sampleEncodeSlice(sliceModeEqual,4);
  for (int i=0;i<4;i++) std::fill_n(sample.data+64*i,64,2048<<(i%3));
  if (printed) {
    Phrase copy;
    REQUIRE(renderFrozenPhrase(x.p,0,e,copy));
    ph=copy;
  }
}
TEST_CASE("Existing two tracks with shared chops, Swing, Drift and Interaction match the frozen copy") {
  auto run=[](bool printed,int block,DriftSettings drift) {
    EvolveRig x;
    existingChops(x,printed,11);
    x.p.chains[1].rows[0].phrase=0;
    auto& g=x.p.grooveSettings;
    g.global=58;g.drift[0]=drift;g.interaction[1]={1,80,3};
    x.begin();
    return x.ticks(384,block);
  };
  for (auto drift:{DriftSettings{},DriftSettings{14,1,0,DriftSettings::Ahead,0,DriftSettings::Hold},
                   DriftSettings{17,1,0,DriftSettings::Behind,0,DriftSettings::Hold}}) {
    auto pcm=run(false,117,drift), ref=run(true,250,drift);
    float delta=0.f;
    for (size_t i=0;i<pcm.size();++i) delta=std::max(delta,std::abs(pcm[i]-ref[i]));
    CHECK(delta<.00002f);
  }
}
TEST_CASE("Existing plays a borrowed explicit chop 128 at the frozen gain in live and printed audio") {
  auto run=[](bool printed,int block) {
    EvolveRig x;
    existingPattern(x);
    auto& ph=x.p.phrases[0];
    ph.evolve.fill.low=ph.evolve.fill.high=25;
    auto& sample=x.p.instruments[0].chip.sample;
    sample.frameCount=8192;
    sample.slice=sampleEncodeSlice(sliceModeEqual,128);
    std::free(sample.data);
    sample.data=static_cast<int16_t*>(calloc(8192,sizeof(int16_t)));
    REQUIRE(sample.data);
    std::fill_n(sample.data+127*64,64,4096);
    for (int i=0;i<16;i+=4) ph.rows[i].note=0;
    ph.rows[4].fx[2]={fxSLI,128};
    ph.rows[8].fx[0]={fxSLI,0};
    if (printed) {
      Phrase copy;
      REQUIRE(renderFrozenPhrase(x.p,0,ph.evolve,copy));
      REQUIRE(copy.rows[2].fx[2].command==fxSLI);
      CHECK(copy.rows[2].fx[2].value==128);
      ph=copy;
    }
    x.begin();
    return x.ticks(192,block);
  };
  auto pcm=run(false,64),ref=run(true,512);
  REQUIRE(fillPeak(pcm,4)>.0001f);
  CHECK(fillPeak(pcm,2)/fillPeak(pcm,4)==doctest::Approx(.25).epsilon(.0001));
  CHECK(fillPeak(pcm,0)<.00001f);
  CHECK(fillPeak(pcm,8)<.00001f);
  CHECK(pcm==ref);
}
TEST_CASE("Existing WAV and stem export borrow the expected chops and match the printed phrase") {
  for (bool stems:{false,true}) {
    auto render=[&](bool printed) {
      EvolveRig x;
      x.p.tracksCount=1;
      existingChops(x,printed);
      const char* base=stems ? "build/tests/existing-stem":"build/tests/existing.wav";
      const char* path=stems ? "build/tests/existing-stem-01.wav":base;
      ExporterWAV out(base,&x.p,0,48000,16,1.f,stems);
      int guard=0;
      while (out.next()!=-1) REQUIRE(++guard<40);
      REQUIRE(out.finish()==0);
      InstrumentSample wav{};
      char error[128]{};
      REQUIRE(sampleLoadWav16(path,&wav,error,sizeof(error))==0);
      std::remove(path);
      std::unique_ptr<int16_t,decltype(&std::free)> pcm(wav.data,std::free);
      std::vector<int> peaks;
      int last=-48000;
      for (int i=0;i<int(wav.frameCount);++i) if (pcm.get()[2*i]>40) {
        if (i-last>4800) peaks.push_back(0);
        peaks.back()=std::max(peaks.back(),int(pcm.get()[2*i]));
        last=i;
      }
      REQUIRE(peaks.size()==8);
      // A +B B +C C +A A +B. Each ghost is relative to its own donor.
      int donor[]={2,4,0,2};
      for (int i=0;i<4;++i) CHECK(std::abs(4*peaks[2*i+1]-peaks[donor[i]])<=6);
      return peaks;
    };
    auto live=render(false),copy=render(true);
    for (int i=0;i<8;i++) CHECK(std::abs(live[i]-copy[i])<=2);
  }
}
}

namespace {
void mutationChops(EvolveRig& x,bool held=false) {
  existingChops(x,false);
  auto& ph=x.p.phrases[0];
  auto& e=ph.evolve;
  e.duration=2; e.recovery=0;
  e.frozen=held; e.frozenTick=held ? 576:0;
  e.fill.mutation=1; e.fill.every=2; e.fill.returnPercent=50;
}

TEST_CASE_FIXTURE(EvolveRig,"Mutation rotates only active extras after the rise, holds previous choices and returns") {
  mutationChops(*this);
  auto& ph=p.phrases[0];
  auto& e=ph.evolve;
  const auto original=ph;
  evolveFill::Plan plan;
  plan.prepareFor(p,ph,e);
  REQUIRE(plan.eligible==4);
  auto heard=[&](uint32_t t) {
    std::string notes;
    for(int i=0;i<16;++i) {
      PhraseRow out{};
      if (i%4!=2) { CHECK_FALSE(plan.resolve(ph,e,i,t,out)); continue; }
      REQUIRE(plan.resolve(ph,e,i,t,out));
      CHECK(out.volume==25);
      CHECK(out.instrument==0);
      notes+=char('A'+out.note-48);
    }
    return notes;
  };
  CHECK(heard(384)=="BCAB");
  CHECK(heard(575)=="BCAB");
  CHECK(heard(576)=="CCAB");
  CHECK(heard(768)=="CAAB");
  CHECK(heard(960)=="CABB");
  CHECK(heard(1152)=="CABC");
  CHECK(heard(1920)=="BCAB");
  CHECK(heard(576)=="CCAB");
  CHECK(!std::memcmp(&ph,&original,sizeof(ph)));
  e.frozen=1;e.frozenTick=768;
  CHECK(heard(0)=="CAAB");
  CHECK(heard(UINT32_MAX)=="CAAB");
  Phrase copy;
  REQUIRE(renderFrozenPhrase(p,0,e,copy));
  CHECK(copy.rows[2].note==50);
  CHECK(copy.rows[6].note==48);
  CHECK(copy.rows[10].volume==25);
  CHECK_FALSE(copy.evolve.enabled());
  e.bypass=1;
  PhraseRow out{};
  CHECK_FALSE(plan.resolve(ph,e,2,576,out));
  CHECK_FALSE(renderFrozenPhrase(p,0,e,copy));
}

TEST_CASE_FIXTURE(EvolveRig,"Mutation preserves ranks through Recovery, handles paired sounds, subsets and Cycle") {
  mutationChops(*this);
  auto& ph=p.phrases[0];
  auto& e=ph.evolve;
  evolveFill::Plan a;
  e.recovery=3;
  for (int back:{0,25,50,75,100}) for (int hits:{1,2,3,4}) for (int every:{1,2,4,8}) {
    e.fill.mutation=hits;e.fill.every=every;e.fill.returnPercent=back;
    a.prepareFor(p,ph,e);
    for (unsigned w=1;w<=16;w++) {
      const auto t=384+96*every*w;
      int changed=0,active=0;
      for (int i:{2,6,10,14}) {
        changed+=a.sourceAt(e,i,t)!=a.sourceAt(e,i,t-1);
        PhraseRow out{};
        active+=a.resolve(ph,e,i,t,out);
        if (back==100 && w%8==0) CHECK(a.sourceAt(e,i,t)==a.from[i]);
      }
      CHECK(changed==hits);
      CHECK(active==a.active(e,t));
    }
  }
  e.fill.range=StepMask(255);
  // Fill +4 still fills four gaps inside eight selected steps.
  a.prepareFor(p,ph,e);
  CHECK(a.eligible==4);
  e.fill.extra=2;e.fill.mutation=2;
  e.fill.returnPercent=0; e.fill.every=1;
  a.prepareFor(p,ph,e);
  REQUIRE(a.eligible==2);
  for (int i:{2,6}) {
    CHECK(a.sourceAt(e,i,480)!=a.from[i]);
    CHECK(a.sourceAt(e,i,576)==a.from[i]);
    CHECK(a.sourceAt(e,i,480)<=5);
  }
  CHECK(!a.sourceAt(e,10,576));
  ph.cycle=4;
  a.prepareFor(p,ph,e);
  CHECK(a.eligible==0);
  CHECK(a.sourceAt(e,2,UINT32_MAX)==1);
  ph.cycle=0;
  ph.rows[4].volume=40;
  ph.rows[8].instrument=EMPTY_VALUE_8;
  a.prepareFor(p,ph,e);
  CHECK(a.eligible==1);
  for (int i=5;i<=7;i++) CHECK(a.sourceAt(e,i,480)==5);
  e.fill.existing=0;
  a.prepareFor(p,ph,e);
  CHECK(a.targets.empty());
  CHECK(a.alternatives.empty());
  CHECK(a.sourceAt(e,2,480)==1);
}

TEST_CASE_FIXTURE(EvolveRig,"Mutation keeps active phrase time over chain wrap and each track starts independently") {
  mutationChops(*this);
  for (int i=0;i<8;i++) {
    p.chains[0].rows[i].phrase=0;
    p.chains[1].rows[i].phrase=i%2;
  }
  auto& ph=p.phrases[0];
  evolveFill::Plan plan;
  plan.prepareFor(p,ph,ph.evolve);
  begin();ticks(1);
  ticks(96*8,117);
  CHECK(read().ticks==768);
  CHECK(read(1).ticks==384);
  CHECK(ph.rows[plan.sourceAt(ph.evolve,2,read().ticks)-1].note==50);
  CHECK(ph.rows[plan.sourceAt(ph.evolve,2,read(1).ticks)-1].note==49);
  chipnomadQueuePlaybackStop(s.get());
  REQUIRE(chipnomadQueuePlaybackStartSong(s.get(),0,0,1));
  ticks(1);
  CHECK(read().ticks==0);
}

TEST_CASE_FIXTURE(EvolveRig,"Mutation live edits take effect without restarting, Bypass and Cancel restore the project") {
  mutationChops(*this,true);
  auto& ph=p.phrases[0];
  auto draft=ph;
  const auto frozen=ph.evolve.frozenTick;
  begin();
  auto base=ticks(96);
  auto peak=fillPeak(base,2);
  REQUIRE(peak>.0001f);
  auto preview=[&] {
    REQUIRE(chipnomadQueueRhythmPreview(s.get(),0,draft,p.grooveSettings));
    return ticks(96,117);
  };
  draft.evolve.fill.every=4;
  CHECK(fillPeak(preview(),2)/peak==doctest::Approx(.50).epsilon(.001));
  draft.evolve.fill.every=2;
  draft.evolve.fill.mutation=2;
  CHECK(fillPeak(preview(),6)/fillPeak(base,6)==doctest::Approx(.25).epsilon(.001));
  draft.evolve.bypass=1;
  CHECK(fillPeak(preview(),2)<.00001f);
  REQUIRE(chipnomadQueueProjectRefresh(s.get()));
  CHECK(fillPeak(ticks(96),2)==doctest::Approx(peak));
  CHECK(ph.evolve.frozenTick==frozen);
  CHECK(ph.evolve.fill.mutation==1);
}

TEST_CASE("Mutation plays live across bar boundaries and is sample-identical to printed chops") {
  auto run=[](bool printed,int block) {
    EvolveRig x;
    mutationChops(x);
    auto& p=x.p;auto& ph=p.phrases[0];
    for(int i=0;i<8;++i) p.chains[0].rows[i].phrase=0;
    if (printed) {
      // Print the two steady bars and first change, leaving the rise live.
      for (int i=4;i<8;i++) {
        auto held=ph.evolve;
        held.frozen=1;held.frozenTick=i*96;
        REQUIRE(renderFrozenPhrase(p,0,held,p.phrases[i]));
        p.chains[0].rows[i].phrase=i;
      }
    }
    x.begin();
    return x.ticks(8*96,block);
  };
  const auto live=run(false,117);
  const auto ref=run(true,250);
  CHECK(fillPeak(live,6*16+2)/fillPeak(live,5*16+2)==doctest::Approx(2.).epsilon(.0001));
  CHECK(live==ref);
}

TEST_CASE("Mutation frozen playback matches printed audio with Cycle, Swing, Drift and Interaction") {
  auto run=[](bool printed,int block,DriftSettings drift) {
    EvolveRig x;
    mutationChops(x,true);
    auto& ph=x.p.phrases[0];
    ph.cycle=11;ph.continueCycle=1;
    if (printed) {
      Phrase copy;
      REQUIRE(renderFrozenPhrase(x.p,0,ph.evolve,copy));
      ph=copy;
    }
    x.p.chains[1].rows[0].phrase=0;
    auto& g=x.p.grooveSettings;
    g.global=58;g.drift[0]=drift;g.interaction[1]={1,80,3};
    x.begin();
    return x.ticks(384,block);
  };
  for (auto drift:{DriftSettings{},DriftSettings{14,1,0,DriftSettings::Ahead,0,DriftSettings::Hold},
                   DriftSettings{17,1,0,DriftSettings::Behind,0,DriftSettings::Hold}}) {
    auto pcm=run(false,117,drift), ref=run(true,250,drift);
    float delta=0.f;
    for (size_t i=0;i<pcm.size();++i) delta=std::max(delta,std::abs(pcm[i]-ref[i]));
    CHECK(delta<.00002f);
  }
}
}

namespace {
TEST_CASE_FIXTURE(EvolveRig,"Mutation CCT 41 round-trips mixed sources and rejects invalid settings atomically") {
  EvolveRig other;
  mutationChops(*this,true);
  existingPattern(*this,1);
  existingPattern(*this,2);
  auto& ph=p.phrases[0];
  auto& e=ph.evolve;
  p.phrases[2].evolve.fill.existing=0;
  e.fill.mutation=3;e.fill.every=8;e.fill.returnPercent=75;
  const char* path="build/tests/mutation41.cct";
  auto roundTrip=[&] {
    REQUIRE(projectSave(&p,path)==0);
    REQUIRE(projectLoad(&other.p,path)==0);
    std::ifstream in(path,std::ios::binary);
    return std::string(std::istreambuf_iterator<char>(in),{});
  };
  auto text=roundTrip();
  REQUIRE(text.find("Module 41.0")!=std::string::npos);
  const auto& loaded=other.p.phrases[0].evolve;
  CHECK(loaded.frozenTick==576);
  for(int id=0;id<3;id++) CHECK(other.p.phrases[id].evolve.fill==p.phrases[id].evolve.fill);
  const std::string field=" 4 1 25 25 65535 0 0 0 1 3 8 75 ";
  const auto pos=text.find(field);
  REQUIRE(pos!=std::string::npos);
  for(auto v:{"0","-1 8 75","5 8 75","99999999999 8 75","3 0 75","3 3 75","3 8 10","3 8 101","3 x 75"}) {
    auto bad=text;
    bad.replace(pos+field.size()-7,6,v);
    std::ofstream(path,std::ios::binary)<<bad;
    CHECK(projectLoad(&other.p,path)!=0);
    CHECK(loaded.fill==e.fill);
  }
  e.fill.mutation=e.fill.every=e.fill.returnPercent=0;
  text=roundTrip();
  REQUIRE(text.find("Module 40.0")!=std::string::npos);
  CHECK_FALSE(loaded.fill.mutation);
  e.fill.existing=p.phrases[1].evolve.fill.existing=0;
  CHECK(roundTrip().find("Module 39.0")!=std::string::npos);
  CHECK_FALSE(loaded.fill.existing);
  std::remove(path);
}

TEST_CASE("Mutation live and printed explicit chop 128 keep the chosen slice and ghost gain") {
  auto run=[](bool printed,int block) {
    EvolveRig x;
    mutationChops(x,true);
    auto& ph=x.p.phrases[0];
    auto& sample=x.p.instruments[0].chip.sample;
    sample.frameCount=8192;
    sample.slice=sampleEncodeSlice(sliceModeEqual,128);
    std::free(sample.data);
    sample.data=static_cast<int16_t*>(calloc(8192,sizeof(int16_t)));
    REQUIRE(sample.data);
    std::fill_n(sample.data+127*64,64,4096);
    ph.rows[8].fx[1]={fxSLI,128};
    if (printed) {
      Phrase copy;
      REQUIRE(renderFrozenPhrase(x.p,0,ph.evolve,copy));
      REQUIRE(copy.rows[2].fx[1].command==fxSLI);
      CHECK(copy.rows[2].fx[1].value==128);
      ph=copy;
    }
    x.begin();
    return x.ticks(192,block);
  };
  auto pcm=run(false,64),ref=run(true,512);
  REQUIRE(fillPeak(pcm,8)>.0001f);
  CHECK(fillPeak(pcm,2)/fillPeak(pcm,8)==doctest::Approx(.25).epsilon(.0001));
  CHECK(fillPeak(pcm,0)<.00001f);
  CHECK(pcm==ref);
}

TEST_CASE("Mutation live WAV and stem export change the right sound at bar seven") {
  for (bool stems:{false,true}) {
    EvolveRig x;
    x.p.tracksCount=1;
    mutationChops(x);
    for(int i=0;i<8;i++) x.p.chains[0].rows[i].phrase=0;
    const char* base=stems ? "build/tests/mutation-stem":"build/tests/mutation.wav";
    const char* path=stems ? "build/tests/mutation-stem-01.wav":base;
    ExporterWAV out(base,&x.p,0,48000,16,1.f,stems);
    int guard=0;
    while (out.next()!=-1) REQUIRE(++guard<320);
    REQUIRE(out.finish()==0);
    InstrumentSample wav{};
    char error[128]{};
    REQUIRE(sampleLoadWav16(path,&wav,error,sizeof(error))==0);
    std::remove(path);
    std::unique_ptr<int16_t,decltype(&std::free)> pcm(wav.data,std::free);
    // Inspect the last four complete bars. The first four build up.
    std::vector<int> peaks;
    int last=-48000;
    for (int i=0;i<int(wav.frameCount);++i) if (pcm.get()[2*i]>40) {
      if (i-last>4800) peaks.push_back(0);
      peaks.back()=std::max(peaks.back(),int(pcm.get()[2*i]));
      last=i;
    }
    REQUIRE(peaks.size()>=48);
    auto full=peaks.end()-32;
    for(int bar=0;bar<4;bar++) {
      auto row=full+bar*8;
      CHECK(std::abs(4*row[1]-row[bar<2 ? 2:4])<=6);
      CHECK(std::abs(4*row[3]-row[4])<=6);
      CHECK(std::abs(4*row[5]-row[0])<=6);
      CHECK(std::abs(4*row[7]-row[2])<=6);
    }
    CHECK(full[17]>1.8*full[1]);
  }
}
}

namespace {
void scalePattern(EvolveRig& x,bool held=true) {
  auto& ph=x.p.phrases[0];
  for (int i=0;i<16;i+=4) x.hit(0,i);
  enableFill(ph);
  auto& s=x.p.instruments[0].chip.sample;
  s.rootMidi=45;
  x.p.instruments[0].transposeEnabled=1;
  for (unsigned j=0;j<s.frameCount;++j) s.data[j]=int16_t((j%64)*150);
  x.p.grooveSettings.pitchKey={9,EvolveKey::Minor,0};
  auto& e=ph.evolve;
  e.seed=2;e.duration=2;e.recovery=0;
  e.fill.low=e.fill.high=25;
  e.fill.scaleRange=5;e.fill.mutation=1;e.fill.every=2;e.fill.returnPercent=50;
  if (held) { e.frozen=1;e.frozenTick=384; }
}
void connectPattern(EvolveRig& rig,bool held=true) {
  scalePattern(rig,held);
  auto& ph=rig.p.phrases[0];
  auto& e=ph.evolve;
  e.seed=1;e.duration=0;
  e.fill.mutation=e.fill.every=e.fill.returnPercent=0;
  e.fill.scaleConnect=1;
  ph.rows[4].note=51; // A2 -> C3 -> A2 -> E3 with A2 mapped to C4
  ph.rows[12].note=55;
}

TEST_CASE_FIXTURE(EvolveRig,"Connect resolves passing notes both ways, larger leaps and a trailing Near") {
  connectPattern(*this);
  auto& ph=p.phrases[0];
  auto& e=ph.evolve;
  Phrase copy;
  REQUIRE(renderFrozenPhrase(p,0,e,copy));
  CHECK(copy.rows[2].dynamics.pitchCents==200);
  CHECK(copy.rows[6].dynamics.pitchCents==-100);
  CHECK(copy.rows[10].dynamics.pitchCents==200);
  CHECK(evolveFill::blank(ph.rows[2]));
  Phrase near;
  e.fill.scaleConnect=0;
  REQUIRE(renderFrozenPhrase(p,0,e,near));
  CHECK(near.rows[2].dynamics.pitchCents==-200);
  CHECK(copy.rows[14].dynamics.pitchCents==near.rows[14].dynamics.pitchCents);
  for (int i=0;i<16;++i) {
    CHECK(copy.rows[i].note==near.rows[i].note);
    CHECK(copy.rows[i].volume==near.rows[i].volume);
    CHECK(copy.rows[i].dynamics.gain==near.rows[i].dynamics.gain);
  }
  e.fill.scaleConnect=1;
  p.instruments[0].chip.sample.fineTune=-23;
  REQUIRE(renderFrozenPhrase(p,0,e,copy));
  CHECK(copy.rows[2].dynamics.pitchCents==223);
  CHECK(copy.rows[6].dynamics.pitchCents==-77);
  e.ownKey=1;e.pitchKey={9,EvolveKey::Custom,11};
  REQUIRE(renderFrozenPhrase(p,0,e,copy));
  CHECK(copy.rows[2].dynamics.pitchCents==123);
}

TEST_CASE_FIXTURE(EvolveRig,"Connect live preview changes pitch on the next loop and Cancel restores Near") {
  connectPattern(*this);
  auto& ph=p.phrases[0];
  ph.evolve.fill.scaleConnect=0;
  p.chains[1].rows[0].phrase=0;
  p.chains[1].rows[0].transpose=7;
  begin();ticks(12);
  float audio[128]{};
  REQUIRE(chipnomadRender(s.get(),audio,64)==64);
  auto check=[&](int t,int semitones) {
    CHECK(s->sampleVoices[t][0]->playbackFrame()==doctest::Approx(64*std::exp2(semitones/12.)));
  };
  check(0,-2);check(1,5);
  auto draft=ph;
  draft.evolve.fill.scaleConnect=1;
  REQUIRE(chipnomadQueueRhythmPreview(s.get(),0,draft,p.grooveSettings));
  ticks(96,117);check(0,2);check(1,8);
  REQUIRE(chipnomadQueueProjectRefresh(s.get()));
  ticks(96);check(0,-2);check(1,5);
  CHECK_FALSE(ph.evolve.fill.scaleConnect);
}

TEST_CASE("Connect Print with Euclid, Ghost and Accent reproduces the live signal") {
  EvolveRig live,copy;
  connectPattern(live,false);
  auto& e=live.p.phrases[0].evolve;
  e.fill.rhythm=FillSettings::Auto;
  e.velocity=100;e.velocityMode=EvolveSettings::AccentBeat;
  live.begin();
  auto& capture=*chipnomadPhrasePrint(live.s.get());
  REQUIRE(capture.request(0,0,0,2));
  const auto pcm=live.ticks(192,117);
  live.ticks(4);
  connectPattern(copy,false);
  auto& out=copy.p.phrases[0];
  REQUIRE(capture.read(out));
  CHECK_FALSE(out.evolve.enabled());
  CHECK(out.steps()==32);
  CHECK(out.rows[18].dynamics.pitchCents==200);
  CHECK(out.rows[22].dynamics.pitchCents==-100);
  CHECK(out.rows[18].trim()==doctest::Approx(.25*.2511886).epsilon(.0002));
  copy.begin();
  CHECK(pcm==copy.ticks(192,512));
}

TEST_CASE_FIXTURE(EvolveRig,"Connect CCT 45 preserves other modes, rejects incompatible flags and downgrades") {
  EvolveRig other;
  connectPattern(*this);
  auto& e=p.phrases[0].evolve;
  e.fill.rhythm=FillSettings::Auto;
  e.velocity=65;e.velocityMode=EvolveSettings::AccentBeat;
  p.phrases[1]=p.phrases[0];
  auto& second=p.phrases[1].evolve.fill;
  second.scaleConnect=0;second.scaleWide=1;second.scaleRelative=1;
  second.mutation=1;second.every=2;
  const char* path="build/tests/connect45.cct";
  auto save=[&] {
    REQUIRE(projectSave(&p,path)==0);
    REQUIRE(projectLoad(&other.p,path)==0);
    CHECK(other.p.phrases[0].evolve.fill==e.fill);
    CHECK(other.p.phrases[1].evolve.fill==second);
    std::ifstream in(path,std::ios::binary);
    return std::string(std::istreambuf_iterator<char>(in),{});
  };
  const auto text=save();
  REQUIRE(text.find("Module 45.0")!=std::string::npos);
  const std::string fields=" 65535 0 0 0 2 5 2 0 0 1 ";
  const auto pos=text.find(fields);
  REQUIRE(pos!=std::string::npos);
  for (const char* value:{"2 5 0 0 0 1","2 5 3 0 0 1","2 5 2 1 0 1","2 5 2 0 1 1 25 1"}) {
    auto bad=text;
    bad.replace(pos+13,11,value);
    std::ofstream(path,std::ios::binary)<<bad;
    CHECK(projectLoad(&other.p,path)!=0);
    CHECK(other.p.phrases[0].evolve.fill==e.fill);
  }
  auto old=text;
  old.replace(old.find("45.0"),4,"44.0");
  std::ofstream(path,std::ios::binary)<<old;
  CHECK(projectLoad(&other.p,path)!=0);
  e.fill.scaleConnect=0;
  CHECK(save().find("Module 44.0")!=std::string::npos);
  std::remove(path);
}

TEST_CASE_FIXTURE(EvolveRig,"Scale Fill uses the actual sample root independently of Pitch and protects originals") {
  scalePattern(*this);
  auto& ph=p.phrases[0];auto& e=ph.evolve;
  Phrase copy;
  REQUIRE(renderFrozenPhrase(p,0,e,copy));
  for (int i=0;i<16;i+=4) {
    CHECK(copy.rows[i].dynamics.pitchCents==0);
    CHECK(copy.rows[i+2].dynamics.pitchCents==(i%8 ? -200:200));
    CHECK(copy.rows[i+2].volume==25);
    CHECK(copy.rows[i+2].hasTrim());
    CHECK(evolveFill::blank(ph.rows[i+2]));
  }
  e.frozenTick=576;
  REQUIRE(renderFrozenPhrase(p,0,e,copy));
  CHECK(copy.rows[2].dynamics.pitchCents==-200);
  CHECK(copy.rows[6].dynamics.pitchCents==-200);
  e.fill.scaleWide=1;
  REQUIRE(renderFrozenPhrase(p,0,e,copy));
  CHECK(copy.rows[2].dynamics.pitchCents==-500);
  CHECK(copy.rows[10].dynamics.pitchCents==500);
  e.ownKey=1;e.pitchKey={9,EvolveKey::Custom,1};
  CHECK_FALSE(renderFrozenPhrase(p,0,e,copy));
  e.fill.scaleRange=12;
  REQUIRE(renderFrozenPhrase(p,0,e,copy));
  CHECK(std::abs(copy.rows[2].dynamics.pitchCents)==1200);
  e.pitchKey={};
  CHECK_FALSE(renderFrozenPhrase(p,0,e,copy));
  e.ownKey=0;
  auto& a=p.instruments[0].chip.sample;
  a.rootMidi=0;
  CHECK_FALSE(renderFrozenPhrase(p,0,e,copy));
  e.fill.scaleRelative=1;
  REQUIRE(renderFrozenPhrase(p,0,e,copy));
  CHECK(std::abs(copy.rows[2].dynamics.pitchCents)==1200);
  CHECK_FALSE(e.pitchCents);
}
TEST_CASE_FIXTURE(EvolveRig,"Scale Fill resolves transposed and quantized destinations and respects all 128 steps") {
  scalePattern(*this);
  auto& ph=p.phrases[0];auto& e=ph.evolve;
  auto& a=p.instruments[0].chip.sample;
  ph.length=128;ph.rows[126]=ph.rows[0];
  e.fill.range|=StepMask::single(126);e.fill.range|=StepMask::single(127);
  e.fill.extra=13;
  p.scaleApply=1;p.scaleMode=0;p.scaleTracksMask=2;p.scaleRoot=0;p.scalePreset=scaleMajor;
  for (int shift:{-5,0,1,7}) for(int track:{0,1}) for(int tune:{-23,0,32}) {
    a.fineTune=tune;
    Phrase copy;
    REQUIRE(renderFrozenPhrase(p,0,e,copy,shift,nullptr,track));
    auto index=track ? scaleQuantizeNote(48+shift,0,scalePresetMask(scaleMajor),p.pitchTable.length):48+shift;
    for (int i:{2,6,10,14,127}) {
      auto ct=copy.rows[i].dynamics.pitchCents;
      CHECK(std::abs(ct)<=500);
      CHECK(ct!=0);
      CHECK((ct+tune)%100==0);
      CHECK((p.grooveSettings.pitchKey.degrees()&(1<<((index+(ct+tune)/100)%12)))!=0);
    }
  }
  ph.cycle=8;
  ph.rows[0].volume=EMPTY_VALUE_16;
  ph.rows[6].timing=1;
  Phrase copy;
  REQUIRE(renderFrozenPhrase(p,0,e,copy));
  CHECK(evolveFill::blank(copy.rows[2]));
  CHECK(copy.rows[5].dynamics.pitchCents!=0);
  CHECK(copy.rows[6].timing==1);
  CHECK(evolveFill::blank(copy.rows[7]));
  CHECK(evolveFill::blank(copy.rows[127]));
}
TEST_CASE_FIXTURE(EvolveRig,"Scale Fill live pitch measured at two shared tracks, preview controls and Cancel") {
  scalePattern(*this);
  p.chains[1].rows[0].phrase=0;
  p.chains[1].rows[0].transpose=2;
  auto draft=p.phrases[0];
  auto groove=p.grooveSettings;
  begin();ticks(12);
  float audio[128]{};
  REQUIRE(chipnomadRender(s.get(),audio,64)==64);
  auto check=[&](int t,int semitones) {
    CHECK(s->sampleVoices[t][0]->playbackFrame()==doctest::Approx(64*std::exp2(semitones/12.)));
  };
  check(0,2);check(1,3);
  draft.evolve.fill.scaleWide=1;
  REQUIRE(chipnomadQueueRhythmPreview(s.get(),0,draft,groove));
  ticks(96,117);check(0,5);check(1,7);
  groove.pitchKey={9,EvolveKey::Custom,1u<<3};
  REQUIRE(chipnomadQueueRhythmPreview(s.get(),0,draft,groove));
  ticks(96);check(0,3);check(1,3);
  REQUIRE(chipnomadQueueProjectRefresh(s.get()));
  ticks(96);check(0,2);check(1,3);
}
TEST_CASE("Scale Fill live Mutation equals frozen copies over Chain changes and across different blocks") {
  auto run=[](bool printed,int block) {
    EvolveRig x;scalePattern(x,false);
    auto& p=x.p;auto& ph=p.phrases[0];
    for(int i=0;i<8;i++) {
      auto& slot=p.chains[0].rows[i];
      slot.phrase=0;slot.transpose=i%2 ? 2:0;
      if (printed && i>=4) {
        auto held=ph.evolve;
        held.frozen=1;held.frozenTick=i*96;
        REQUIRE(renderFrozenPhrase(p,0,held,p.phrases[i],slot.transpose,nullptr,0));
        slot.phrase=i;
      }
    }
    x.begin();
    return x.ticks(8*96,block);
  };
  auto live=run(false,117);
  CHECK(fillPeak(live,4*16+2)>.0001f);
  CHECK(live==run(true,512));
}
TEST_CASE("Scale Fill Relative keeps explicit chop 128 through Ghost, Swing, Pitch, Drift and printed audio") {
  auto run=[](bool printed,DriftSettings drift,int block) {
    EvolveRig x;scalePattern(x);
    auto& ph=x.p.phrases[0];
    auto& a=x.p.instruments[0].chip.sample;
    a.frameCount=8192;a.slice=sampleEncodeSlice(sliceModeEqual,128);
    std::free(a.data);a.data=static_cast<int16_t*>(calloc(8192,sizeof(int16_t)));
    REQUIRE(a.data);
    for(int i=0;i<64;i++) a.data[127*64+i]=i*240;
    ph.rows[0].fx[1]={fxSLI,128};
    auto& g=x.p.grooveSettings;g.global=58;g.drift[0]=drift;
    auto& e=ph.evolve;
    Phrase copy;
    CHECK_FALSE(renderFrozenPhrase(x.p,0,e,copy));
    e.fill.scaleRelative=1;
    e.pitchMode=EvolveSettings::Turn;e.pitchCents=300;
    REQUIRE(renderFrozenPhrase(x.p,0,e,copy));
    CHECK(copy.rows[2].note==48);
    CHECK(copy.rows[2].fx[1].value==128);
    CHECK(copy.rows[2].dynamics.pitchCents==200);
    if (printed) ph=copy;
    x.begin();return x.ticks(192,block);
  };
  for (auto drift:{DriftSettings{},DriftSettings{14,1,0,DriftSettings::Ahead,0,DriftSettings::Hold},
                   DriftSettings{17,1,0,DriftSettings::Behind,0,DriftSettings::Hold}}) {
    auto pcm=run(false,drift,117),ref=run(true,drift,512);
    if (!drift.amount) CHECK(fillPeak(pcm,2)>.0001f);
    CHECK(pcm==ref);
  }
}
TEST_CASE_FIXTURE(EvolveRig,"Scale Fill CCT 42 key without Pitch round trips, rejects invalid data, reverts to 41") {
  EvolveRig other;
  scalePattern(*this);
  auto& e=p.phrases[0].evolve;
  e.ownKey=1;e.pitchKey={3,EvolveKey::Custom,129};
  e.fill.scaleWide=1;e.fill.scaleRelative=1;
  existingPattern(*this,1);
  auto& m=p.phrases[1].evolve.fill;
  m.mutation=1;m.every=8;m.returnPercent=75;
  existingPattern(*this,2);p.phrases[2].evolve.fill.existing=0;
  const char* path="build/tests/scale42.cct";
  auto roundTrip=[&] {
    REQUIRE(projectSave(&p,path)==0);
    REQUIRE(projectLoad(&other.p,path)==0);
    std::ifstream in(path,std::ios::binary);
    return std::string(std::istreambuf_iterator<char>(in),{});
  };
  const auto text=roundTrip();
  REQUIRE(text.find("Module 42.0")!=std::string::npos);
  const auto& loaded=other.p.phrases[0].evolve;
  CHECK(loaded.ownKey==1);CHECK(loaded.pitchKey==e.pitchKey);
  CHECK_FALSE(loaded.pitchMode);CHECK_FALSE(loaded.pitchCents);
  for(int id=0;id<3;id++) CHECK(other.p.phrases[id].evolve.fill==p.phrases[id].evolve.fill);
  const std::string field=" 65535 0 0 0 2 5 1 1 1 2 50 ";
  const auto pos=text.find(field);
  REQUIRE(pos!=std::string::npos);
  for (auto value:{"3 5 1 1","2 6 1 1","2 0 0 0","2 5 2 0","2 5 1 2","2 5 0"}) {
    auto bad=text;bad.replace(pos+13,7,value);
    std::ofstream(path,std::ios::binary)<<bad;
    CHECK(projectLoad(&other.p,path)!=0);
    CHECK(loaded.fill==e.fill);
  }
  for(int span:{2,7,12}) {
    e.fill.scaleRange=uint8_t(span);
    roundTrip();
    CHECK(loaded.fill==e.fill);
  }
  e.fill={};e.ownKey=0;e.pitchKey={};
  CHECK(roundTrip().find("Module 41.0")!=std::string::npos);
  std::remove(path);
}
}

namespace {
TEST_CASE("Scale Fill live WAV and separate track exports match frozen copies and differ from Repeat") {
  auto wave=[](int version,bool stems) {
    EvolveRig x;
    x.p.tracksCount=1;
    scalePattern(x);
    auto& ph=x.p.phrases[0];
    ph.evolve.frozenTick=576;
    if (version==1) {
      Phrase printed;
      REQUIRE(renderFrozenPhrase(x.p,0,ph.evolve,printed));
      ph=printed;
    } else if (version==2) {
      ph.evolve.fill.scaleRange=0;ph.evolve.fill.mutation=0;
    }
    const char* base=stems ? "build/tests/scale-stem":"build/tests/scale.wav";
    const char* path=stems ? "build/tests/scale-stem-01.wav":base;
    ExporterWAV out(base,&x.p,0,48000,16,1.f,stems);
    int guard=0;
    while (out.next()!=-1) REQUIRE(++guard<160);
    REQUIRE(out.finish()==0);
    InstrumentSample wav{};
    char error[128]{};
    REQUIRE(sampleLoadWav16(path,&wav,error,sizeof(error))==0);
    std::remove(path);
    std::unique_ptr<int16_t,decltype(&std::free)> pcm(wav.data,std::free);
    return std::vector<int16_t>(pcm.get(),pcm.get()+wav.channels*wav.frameCount);
  };
  for(bool stems:{false,true}) {
    const auto live=wave(0,stems);
    CHECK(live==wave(1,stems));
    CHECK(live!=wave(2,stems));
  }
}
}


TEST_CASE("Print captures a changing phrase once per grid without affecting playback") {
  for (int bars:{1,2,4,8}) {
    EvolveRig x;
    auto& ph=x.p.phrases[0];
    for (int i=0;i<16;i+=2) x.hit(0,i);
    auto& e=ph.evolve;
    e.velocity=100; e.velocityMode=EvolveSettings::Wander;
    e.duration=1; e.recovery=2;
    e.timing=44; e.timingMode=EvolveSettings::Wave;
    const auto original=ph;
    x.begin();
    auto& print=*chipnomadPhrasePrint(x.s.get());
    REQUIRE_FALSE(print.request(0,0,0,3));
    REQUIRE(print.request(0,0,0,bars));
    REQUIRE_FALSE(print.request(0,0,0,1));
    Phrase result{};
    CHECK_FALSE(print.read(result));
    x.ticks(bars*96+12,117);
    INFO("bars ",bars," status ",print.status()," position ",x.s->playbackState.tracks[0].gridStep);
    REQUIRE(print.read(result));
    CHECK(result.steps()==bars*16);
    CHECK_FALSE(result.evolve.enabled());
    CHECK_FALSE(result.cycle);
    CHECK(!std::memcmp(&original,&ph,sizeof(ph)));
    bool timing=false,velocity=false,different=false;
    for (int i=0;i<result.steps();++i) {
      auto& row=result.rows[i];
      CHECK(row.note==ph.rows[i%16].note);
      CHECK(row.instrument==ph.rows[i%16].instrument);
      if (i%2) continue;
      timing|=row.dynamics.micros!=0;
      velocity|=row.hasTrim();
      different|=i>=16 && row.dynamics.gain!=result.rows[i%16].dynamics.gain;
    }
    CHECK(timing);
    CHECK(velocity);
    if (bars>1) CHECK(different);
  }
}

TEST_CASE("Print enters on next bar, Cancel and Stop never publish a partial phrase") {
  EvolveRig x;
  x.hit(0,0); x.hit(0,6);
  x.begin();
  x.ticks(20);
  auto& print=*chipnomadPhrasePrint(x.s.get());
  REQUIRE(print.request(0,0,0,2));
  x.ticks(15);
  CHECK(print.status()==PhrasePrint::Waiting);
  x.ticks(72);
  CHECK(print.status()>0);
  print.cancel();
  x.ticks(1);
  Phrase out{};
  CHECK_FALSE(print.read(out));
  REQUIRE(print.request(0,0,0,2));
  x.ticks(120);
  chipnomadQueuePlaybackStop(x.s.get());
  float tail[1500]{};
  chipnomadRender(x.s.get(),tail,750);
  CHECK_FALSE(print.busy());
  CHECK_FALSE(print.read(out));
  CHECK(x.p.chains[0].rows[0].phrase==0);
}

TEST_CASE("Print refuses a different phrase mid take and preserves other chain references") {
  EvolveRig x;
  x.hit(0,0); x.hit(1,1);
  x.p.chains[0].rows[1].phrase=1;
  x.begin();
  auto& print=*chipnomadPhrasePrint(x.s.get());
  REQUIRE(print.request(0,0,0,2));
  x.ticks(200);
  CHECK(print.status()==PhrasePrint::Changed);
  Phrase out{};
  CHECK_FALSE(print.read(out));
  CHECK(x.p.chains[0].rows[1].phrase==1);
}

TEST_CASE("Print retains Fill, Scale and Mutation events and leaves the live sound unchanged") {
  EvolveRig live,control,copy;
  scalePattern(live,false); scalePattern(control,false); scalePattern(copy,false);
  live.begin(); control.begin();
  auto& capture=*chipnomadPhrasePrint(live.s.get());
  REQUIRE(capture.request(0,0,0,4));
  const auto pcm=live.ticks(384,117);
  CHECK(pcm==control.ticks(384,117));
  live.ticks(4);
  auto& out=copy.p.phrases[0];
  REQUIRE(capture.read(out));
  int added=0;
  bool tuned=false;
  for (int i=0;i<64;i++) if (i%4 && out.rows[i].note!=EMPTY_VALUE_8) {
    ++added;
    tuned|=out.rows[i].dynamics.pitchCents!=0;
  }
  CHECK(added>0);
  CHECK(tuned);
  CHECK(out.rows[64].note==EMPTY_VALUE_8);
  copy.begin();
  CHECK(pcm==copy.ticks(384,512));
}

TEST_CASE("Print unfolds Cycle, captures rests and per-hit start, pitch, velocity and timing, then reloads") {
  EvolveRig x;
  auto& ph=x.p.phrases[0];
  ph.cycle=8;
  ph.continueCycle=true;
  for (int i=0;i<8;i+=2) x.hit(0,i);
  auto& e=ph.evolve;
  e.velocity=95; e.timing=48; e.timingMode=EvolveSettings::Turn;
  e.pitchCents=400; e.startMs=18; e.activity=65; e.duration=0;
  x.begin();
  auto& print=*chipnomadPhrasePrint(x.s.get());
  REQUIRE(print.request(0,0,0,4));
  x.ticks(400,216);
  Phrase out;
  REQUIRE(print.read(out));
  CHECK(!out.continueCycle);
  CHECK(!out.cycle);
  bool rests=false,starts=false,pitch=false,velocity=false,late=false,early=false;
  for (int i=0;i<64;i+=2) {
    const auto& d=out.rows[i].dynamics;
    CHECK(out.rows[i].note==48);
    rests|=d.rest;
    starts|=d.startMicros>0;
    pitch|=d.pitchCents!=0;
    velocity|=out.rows[i].hasTrim();
    late|=d.micros>0; early|=d.micros<0;
  }
  CHECK(rests); CHECK(starts); CHECK(pitch); CHECK(velocity); CHECK(late); CHECK(early);
  x.p.phrases[2]=out;
  x.p.chains[0].rows[1].phrase=2;
  const char* path="build/tests/printed37.cct";
  REQUIRE(projectSave(&x.p,path)==0);
  EvolveRig y;
  REQUIRE(projectLoad(&y.p,path)==0);
  const auto& loaded=y.p.phrases[2];
  CHECK_FALSE(loaded.evolve.enabled());
  CHECK(loaded.steps()==64);
  for (int i=0;i<64;++i) {
    const auto& d=loaded.rows[i].dynamics;
    const auto& ref=out.rows[i].dynamics;
    CHECK(d.micros==ref.micros);
    CHECK(d.gain==ref.gain);
    CHECK(d.pitchCents==ref.pitchCents);
    CHECK(d.startMicros==ref.startMicros);
    CHECK(d.rest==ref.rest);
  }
}

TEST_CASE("Print reproduces changing gain and cross-bar timing, including the final delayed hit") {
  for (int side:{1,2}) {
    EvolveRig live,copy;
    for (int i:{0,4,10,15}) live.hit(0,i);
    auto& e=live.p.phrases[0].evolve;
    e.velocity=80; e.velocityMode=EvolveSettings::Random;
    e.timing=230; e.timingMode=EvolveSettings::Together; e.timingDirection=side;
    e.duration=1;
    auto& ph=copy.p.phrases[0];
    live.begin();
    auto& print=*chipnomadPhrasePrint(live.s.get());
    REQUIRE(print.request(0,0,0,2));
    const auto heard=live.ticks(192,91);
    live.ticks(14);
    REQUIRE(print.read(ph));
    CHECK(ph.rows[16].dynamics.micros!=0);
    CHECK(ph.rows[31].dynamics.micros!=0);
    CHECK(ph.rows[31].hasTrim());
    copy.begin();
    const auto rendered=copy.ticks(192,251);
    const auto a=evolveOnsets(heard,.0001f),b=evolveOnsets(rendered,.0001f);
    // The evolving next bar can reach back into the last beat. Compare
    // through the last onset that belongs to both printed bars.
    REQUIRE(std::min(a.size(),b.size())>=7);
    for (int i=0;i<7;i++) CHECK(std::abs(a[i]-b[i])<=1);
  }
}

TEST_CASE("Print captures real sample regions and Memory, independent of block size") {
  auto render=[](int block) {
    EvolveRig x;
    x.hit(0,0); x.hit(0,6);
    auto& e=x.p.phrases[0].evolve;
    e.range={0,1000000,480,StartPattern::Whole,2,100,1,1};
    e.memory=60; e.healing=2; e.velocity=0; e.duration=0;
    x.begin();
    auto& capture=*chipnomadPhrasePrint(x.s.get());
    REQUIRE(capture.request(0,0,0,4));
    x.ticks(396,block);
    Phrase out;
    REQUIRE(capture.read(out));
    CHECK(out.rows[48].dynamics.cut.valid());
    CHECK(out.rows[48].hasTrim());
    CHECK(out.rows[48].sourceTrim()>out.rows[48].trim());
    return out;
  };
  auto a=render(128),b=render(511);
  for (int i=0;i<64;i++) {
    CHECK(a.rows[i].dynamics.cut==b.rows[i].dynamics.cut);
    CHECK(a.rows[i].dynamics.gain==b.rows[i].dynamics.gain);
  }
}

#include "touch_step_editor.h"
TEST_CASE("Step Editor handles fine timing and a printed hit without accumulating offsets") {
  EvolveRig rig;
  auto& p=rig.p;
  rig.hit(0,2,false);
  rig.hit(0,6,false);
  auto& s=p.instruments[0].chip.sample;
  s.start=0; s.end=255; s.speedPercent=100;
  auto& row=p.phrases[0].rows[2];
  row.timing=-1;
  row.dynamics.micros=875;
  row.dynamics.wideTiming=1;
  row.dynamics.input=100;
  row.dynamics.gain=32768;
  row.volume=50;
  using S=touch::StepEditor;
  S e;
  e.begin(p,0,0,1,StepMask::single(2),0,false);
  REQUIRE(e.fine);
  REQUIRE(e.count[S::Pitch]==1);
  REQUIRE(e.startLimit==22500);
  CHECK_FALSE(e.changed(p));
  e.origin=e.value(S::Timing,p.tickRate);
  CHECK(e.origin==-30375);
  e.swipe(p,72,360);
  CHECK(e.value(S::Timing,p.tickRate)==19625);
  e.swipe(p,72,360);
  CHECK(e.value(S::Timing,p.tickRate)==19625);
  e.swipe(p,0,360);
  CHECK_FALSE(e.changed(p));
  e.key=S::Timing;
  for (auto c:std::string("-12.3759")) e.digit(c);
  REQUIRE(e.accept(p));
  CHECK(e.draft.rows[2].timing==0);
  CHECK(e.draft.rows[2].dynamics.micros==-12375);
  CHECK(e.draft.rows[2].dynamics.wideTiming);
  CHECK(e.draft.rows[2].hasTrim());
  e.set(p,S::Velocity,89);
  CHECK_FALSE(e.draft.rows[2].hasTrim());
  e.set(p,S::Velocity,50);
  CHECK(e.draft.rows[2].hasTrim());
  e.select(p,StepMask::single(6),0);
  e.set(p,S::Pitch,-540);
  e.slide(p,S::Start,160,150);
  CHECK(e.draft.rows[6].dynamics.startMicros==22500);
  CHECK(e.draft.rows[6].dynamics.pitchCents==-540);
  CHECK(e.draft.rows[2].dynamics.micros==-12375);
  CHECK(row.timing==-1);
  CHECK(row.dynamics.micros==875);
  e.close();
  CHECK_FALSE(e.active());
  CHECK(p.phrases[0].rows[6].dynamics.pitchCents==0);
}

TEST_CASE_FIXTURE(EvolveRig,"Step Editor preserves long printed offsets at the limit and after tempo changes") {
  using S=touch::StepEditor;
  p.phrases[0].length=128;
  hit(0,127,false);
  auto& row=p.phrases[0].rows[127];
  for (int sign:{-1,1}) for (int us:{187500,375000,750000}) {
    p.tickRate=32;
    row.timing=sign;
    row.dynamics.micros=sign*(us-31250);
    row.dynamics.wideTiming=1;
    S ed;
    ed.begin(p,0,0,1,StepMask::single(127),0,false);
    REQUIRE(ed.fine);
    ed.origin=ed.value(S::Timing,p.tickRate);
    CHECK(ed.origin==sign*us);
    ed.swipe(p,sign*36,360);
    CHECK(ed.value(S::Timing,p.tickRate)==sign*std::min(us+25000,750000));
    ed.swipe(p,0,360);
    CHECK_FALSE(ed.changed(p));
    ed.key=S::Timing;
    snprintf(ed.input,sizeof ed.input,"%.3f",sign*us*.001);
    CHECK(ed.accept(p));
    CHECK_FALSE(ed.changed(p));
    ed.ticks=true;
    CHECK(ed.value(S::Timing,p.tickRate)==sign*us/31250);
    ed.set(p,S::Timing,sign*us/31250);
    CHECK_FALSE(ed.changed(p));
    ed.set(p,S::Timing,-sign*12);
    CHECK(ed.draft.rows[127].dynamics.micros==-sign*375000);
    CHECK(ed.draft.rows[127].timing==0);
    CHECK(ed.draft.rows[127].dynamics.wideTiming==1);
    p.tickRate=96;
    ed.begin(p,0,0,2,StepMask::single(127),0,false);
    ed.origin=ed.value(S::Timing,p.tickRate);
    ed.swipe(p,-sign*36,360);
    CHECK(ed.value(S::Timing,p.tickRate)==ed.origin-sign*25000);
    ed.swipe(p,sign*36,360);
    if (us>250000) CHECK_FALSE(ed.changed(p));
    ed.swipe(p,0,360);
    CHECK_FALSE(ed.changed(p));
  }
  S ed;
  for (float rate:{1.2f,32.f,53.2f,96.f,128.f,200.f}) {
    p.tickRate=rate;
    ed.begin(p,0,0,1,StepMask::single(127),0,false);
    for (int x:{0,51,85,110,127,128,160,170,212,255}) {
      ed.slide(p,S::Timing,x,256);
      CHECK(std::abs(ed.thumb(S::Timing,rate)-x)<=1);
      if (x==0 || x==255) CHECK(std::abs(ed.value(S::Timing,rate))==S::limitUs(rate));
      if (x==127 || x==128) CHECK(ed.value(S::Timing,rate)==0);
    }
    ed.ticks=true;
    CHECK(S::tickUs(rate,ed.upper(S::Timing,rate))<=S::limitUs(rate));
  }
}

TEST_CASE_FIXTURE(EvolveRig,"Step Editor checks the selected track clock and compares exact total offsets") {
  using S=touch::StepEditor;
  hit(0,2,false); hit(0,3,false);
  auto& rows=p.phrases[0].rows;
  rows[2].dynamics.micros=125000;
  rows[3].dynamics.micros=93750;
  rows[3].timing=1;
  StepMask pair=StepMask::single(2);
  pair|=StepMask::single(3);
  PlaybackTrackState normal{};
  normal.mode=PlaybackMode::song;
  normal.speedRatio=p.signedTrackSpeed ? 0:9;
  normal.note.instrumentTable.tableIdx=normal.note.auxTable.tableIdx=EMPTY_VALUE_8;
  auto other=normal;
  other.speedRatio++;
  S ed;
  ed.begin(p,0,0,1,pair,0,true,&normal);
  REQUIRE(ed.fine);
  ed.ticks=true;
  CHECK(ed.value(S::Timing,p.tickRate)==4);
  CHECK_FALSE(ed.mixed(S::Timing,p.tickRate));
  ed.draft.rows[3].dynamics.micros++;
  CHECK(ed.mixed(S::Timing,p.tickRate));
  ed.begin(p,0,1,1,pair,0,true,&other);
  CHECK_FALSE(ed.fine);
  CHECK(ed.ticks);
  CHECK_FALSE(ed.changed(p));
  CHECK(ed.upper(S::Timing,p.tickRate)==5);
  other=normal;
  other.pendingGrooveIdx=1;
  CHECK_FALSE(S::fineClock(p,&other));
  other.grooveIdx=1;
  p.grooves[1].speed[0]=6;
  p.grooves[1].speed[1]=7;
  CHECK_FALSE(S::fineClock(p,&other));
  CHECK(S::fineClock(p,&normal));
  p.grooves[0].speed[1]=5;
  CHECK_FALSE(S::fineClock(p,nullptr));
  ed.begin(p,0,0,1,StepMask::single(2),0,false);
  ed.origin=ed.value(S::Timing,p.tickRate);
  ed.swipe(p,72,360);
  CHECK(ed.draft.rows[2].timing==5);
  ed.swipe(p,0,360);
  CHECK_FALSE(ed.changed(p));
}

TEST_CASE_FIXTURE(EvolveRig,"Step Editor moves audio in both directions live and Cancel restores the phrase") {
  p.instruments[0].chip.sample.frameCount=32;
  for (int i:{2,6,10,14}) hit(0,i,false);
  begin();
  const auto dry=evolveOnsets(ticks(96));
  REQUIRE(dry.size()==4);
  using S=touch::StepEditor;
  S edit;
  edit.begin(p,0,0,0,StepMask::single(2),0,false);
  REQUIRE(edit.fine);
  edit.set(p,S::Timing,-45875);
  edit.select(p,StepMask::single(10),0);
  edit.set(p,S::Timing,71375);
  REQUIRE(chipnomadQueueRhythmPreview(s.get(),0,edit.draft,p.grooveSettings));
  const auto moved=evolveOnsets(ticks(96,117));
  REQUIRE(moved.size()==4);
  CHECK(moved[0]-dry[0]==-367);
  CHECK(moved[1]==dry[1]);
  CHECK(moved[2]-dry[2]==571);
  CHECK(moved[3]==dry[3]);
  edit.close();
  REQUIRE(chipnomadQueueProjectRefresh(s.get()));
  CHECK(evolveOnsets(ticks(96,111))==dry);
}

TEST_CASE_FIXTURE(EvolveRig,"Step Editor preserves a printed variation across edits, save and reload") {
  using S=touch::StepEditor;
  auto& ph=p.phrases[0];
  for (int i=0;i<16;i+=2) hit(0,i);
  auto& e=ph.evolve;
  e.timing=48;
  e.timingMode=EvolveSettings::Turn;
  e.pitchCents=400;
  e.startMs=18;
  begin();
  auto& print=*chipnomadPhrasePrint(s.get());
  REQUIRE(print.request(0,0,0,4));
  ticks(400,216);
  auto& out=p.phrases[2];
  REQUIRE(print.read(out));
  p.chains[0].rows[1].phrase=2;
  auto before=out;
  S edit;
  StepMask targets=StepMask::single(34);
  targets|=StepMask::single(50);
  edit.begin(p,2,0,0,targets,0,true);
  REQUIRE(edit.fine);
  REQUIRE(edit.count[S::Timing]==2);
  edit.set(p,S::Timing,-17875);
  CHECK_FALSE(edit.mixed(S::Timing,p.tickRate));
  edit.select(p,StepMask::single(50),0);
  edit.set(p,S::Timing,25125);
  edit.select(p,targets,0);
  CHECK(edit.mixed(S::Timing,p.tickRate));
  out=edit.draft;
  const char* path="build/tests/steps38.cct";
  REQUIRE(projectSave(&p,path)==0);
  EvolveRig other;
  REQUIRE(projectLoad(&other.p,path)==0);
  const auto& loaded=other.p.phrases[2];
  REQUIRE(loaded.steps()==64);
  CHECK_FALSE(loaded.evolve.enabled());
  for (int i=0;i<64;i+=2) {
    const auto& a=before.rows[i];
    const auto& b=loaded.rows[i];
    CHECK(S::offset(b,p.tickRate)==(i==34 ? -17875:i==50 ? 25125:S::offset(a,p.tickRate)));
    CHECK(b.dynamics.pitchCents==a.dynamics.pitchCents);
    CHECK(b.dynamics.startMicros==a.dynamics.startMicros);
    CHECK(b.dynamics.gain==a.dynamics.gain);
    CHECK(b.volume==a.volume);
  }
  CHECK(ph.evolve.enabled());
}

namespace {
TEST_CASE_FIXTURE(EvolveRig,"Euclid grows a stable peak and returns without moving written hits") {
  auto& ph=p.phrases[0];
  hit(0,0);
  enableFill(ph);
  auto& e=ph.evolve;
  evolveFill::Plan plan;
  plan.prepareFor(p,ph,e);
  CHECK(plan.grid.match==evolveFill::Euclid::Off);
  for (int i:{2,4,8,12}) CHECK(plan.rank[i]<=4);
  e.fill.rhythm=FillSettings::Auto;
  plan.prepareFor(p,ph,e);
  CHECK(plan.grid.match==evolveFill::Euclid::Exact);
  CHECK(plan.grid.turn==0);
  int order=0;
  for (int i:{7,4,10,13}) CHECK(plan.rank[i]==++order);
  for (int tick=0;tick<=96;++tick) for (int i=0;i<16;++i) {
    PhraseRow out{};
    const bool active=plan.resolve(ph,e,i,tick,out);
    CHECK(active==bool(i && plan.rank[i]<=(tick*4+48)/96));
    CHECK(active==plan.resolve(ph,e,i,192-tick,out));
    if (active) CHECK(plan.from[i]==1);
  }
  e.fill.rhythm=FillSettings::Manual+1;
  plan.prepareFor(p,ph,e);
  CHECK(plan.grid.match==evolveFill::Euclid::Adapted);
  order=0;
  for (int i:{8,5,11,14}) CHECK(plan.rank[i]==++order);
  hit(0,1);
  e.fill.extra=1;
  e.fill.rhythm=FillSettings::Auto;
  plan.prepareFor(p,ph,e);
  CHECK(plan.grid.match==evolveFill::Euclid::KeptCurrent);
  CHECK(plan.rank[8]==1);
  e.fill.rhythm=FillSettings::Manual;
  plan.prepareFor(p,ph,e);
  CHECK(plan.rank[6]==1);
  CHECK(plan.grid.match==evolveFill::Euclid::Adapted);
}

TEST_CASE_FIXTURE(EvolveRig,"Euclid respects Cycle, gaps, barriers, noncontiguous selections and rotation 127") {
  auto& ph=p.phrases[0];
  ph.length=128;
  hit(0,0);hit(0,7);hit(0,126);
  enableFill(ph,127);
  auto& e=ph.evolve;
  e.fill.rhythm=FillSettings::Manual+127;
  ph.rows[3].timing=1;
  e.fill.range^=StepMask::single(9);
  evolveFill::Plan plan;
  plan.prepareFor(p,ph,e);
  REQUIRE(plan.count==4);
  CHECK(plan.grid.turn==127);
  for (int i=0;i<128;++i) {
    const bool legal=i==1 || i==2 || i==8 || i==127;
    CHECK(bool(plan.rank[i])==legal);
    CHECK(bool(plan.from[i])==legal);
  }
  CHECK(plan.from[127]==127);
  for (int n=1;n<128;++n) {
    ph.cycle=uint8_t(n);
    plan.prepareFor(p,ph,e);
    if (n>1) CHECK(plan.grid.turn==127%n);
    for (int i=n;i<128;++i) CHECK_FALSE(plan.rank[i]);
  }
  ph.cycle=0;
  phraseClear(&ph);hit(0,0);
  for (int n=1;n<=128;++n) {
    ph.length=uint8_t(n);
    for (int k:{1,(n+1)/2,n}) {
      enableFill(ph,k-1);
      e.fill.rhythm=FillSettings::Auto;
      plan.prepareFor(p,ph,e);
      for (int i=1;i<n;++i) CHECK((plan.rank[i]<k)==((i*k)%n<k));
    }
  }
}

TEST_CASE_FIXTURE(EvolveRig,"Euclid CCT 43 preserves mixed Current, Scale, Mutation and 128 rotation choices") {
  EvolveRig other;
  scalePattern(*this);
  existingPattern(*this,1);
  auto& f=p.phrases[1].evolve.fill;
  f.mutation=1;f.every=8;f.returnPercent=75;
  existingPattern(*this,2);
  auto& r=p.phrases[2].evolve.fill;
  r.existing=0;
  const char* path="build/tests/euclid43.cct";
  auto save=[&] {
    REQUIRE(projectSave(&p,path)==0);
    REQUIRE(projectLoad(&other.p,path)==0);
    for (int i=0;i<3;++i) CHECK(other.p.phrases[i].evolve.fill==p.phrases[i].evolve.fill);
    std::ifstream in(path,std::ios::binary);
    return std::string(std::istreambuf_iterator<char>(in),{});
  };
  CHECK(save().find("Module 42.0")!=std::string::npos);
  for (int code:{1,2,11,99,129}) {
    f.rhythm=uint8_t(code);
    CHECK(save().find("Module 43.0")!=std::string::npos);
  }
  p.phrases[0].evolve.fill.rhythm=1;
  const auto text=save();
  const std::string key=" 1 8 75 129 ";
  auto pos=text.find(key);
  REQUIRE(pos!=std::string::npos);
  for (auto v:{"130","256","-1","1x","4294967296",""}) {
    auto bad=text;bad.replace(pos+8,3,v);
    std::ofstream(path,std::ios::binary)<<bad;
    CHECK(projectLoad(&other.p,path)!=0);
    CHECK(other.p.phrases[1].evolve.fill==f);
  }
  f.rhythm=p.phrases[0].evolve.fill.rhythm=0;
  CHECK(save().find("Module 42.0")!=std::string::npos);
  std::remove(path);
}

TEST_CASE("Euclid live render matches Freeze and Save as Phrase across block sizes") {
  auto render=[](uint8_t mode,bool save,int block) {
    EvolveRig x;
    auto& ph=x.p.phrases[0];
    x.hit(0,0);enableFill(ph);
    auto& e=ph.evolve;
    e.fill.rhythm=mode;e.frozen=1;e.frozenTick=96;
    if (save) {
      const auto original=ph;
      REQUIRE(touch::saveEvolvedPhrase(x.p,0,0,0,0,e)==touch::UniqueResult::changed);
      CHECK(!std::memcmp(&original,&ph,sizeof(ph)));
    }
    x.begin();
    return x.ticks(192,block);
  };
  auto pcm=render(1,false,117);
  CHECK(pcm==render(1,true,512));
  CHECK(pcm!=render(0,false,117));
  CHECK(pcm!=render(3,false,117));
  for (int i=0;i<32;++i) CHECK((fillPeak(pcm,i)>0)==((i*5)%16<5));
}

TEST_CASE("Euclid Print to Phrase captures Scale and Mutation at the same steps as playback") {
  EvolveRig live,control,copy;
  for (auto rig:{&live,&control,&copy}) {
    scalePattern(*rig,false);
    auto& e=rig->p.phrases[0].evolve;
    e.duration=0;e.fill.extra=3;e.fill.rhythm=FillSettings::Manual+1;
  }
  live.begin();control.begin();
  auto& capture=*chipnomadPhrasePrint(live.s.get());
  REQUIRE(capture.request(0,0,0,4));
  const auto pcm=live.ticks(384,117);
  CHECK(pcm==control.ticks(384,117));
  live.ticks(4);
  auto& out=copy.p.phrases[0];
  REQUIRE(capture.read(out));
  CHECK_FALSE(out.evolve.enabled());
  CHECK(out.steps()==64);
  evolveFill::Plan plan;
  const auto& ph=live.p.phrases[0];
  plan.prepareFor(live.p,ph,ph.evolve);
  for (int i=16;i<64;++i) CHECK((out.rows[i].note!=EMPTY_VALUE_8)==(plan.rank[i%16]<=3));
  copy.begin();
  CHECK(pcm==copy.ticks(384,512));
}
}

namespace {
TEST_CASE_FIXTURE(EvolveRig,"Accent anchors to selected source steps, repeats at 16 and follows Duration and Recovery") {
  auto& ph=p.phrases[0];
  ph.length=128;
  for (int i=0;i<128;++i) hit(0,i,i!=4);
  auto& e=ph.evolve;
  e.duration=0; e.recovery=1;
  EvolveGroup g;
  for (auto mode:{EvolveSettings::AccentBeat,EvolveSettings::AccentOffbeat,EvolveSettings::AccentGroups}) {
    e.velocityMode=mode;
    g.prepare(p,0);
    for (int amount:{0,1,25,50,75,100}) for (int i=0;i<128;++i) {
      e.velocity=amount;
      const int j=i%16;
      const bool strong=mode==4 ? j%4==0:mode==5 ? j%4==2:j==0 || j==6 || j==12;
      for (int t:{0,48,96,144,192,288}) {
        const float k=strong || i==4 ? 1.f:std::pow(10.f,-.006f*amount*(96-std::abs(96-t%192))/96);
        CHECK(evolveMultiplier(e,g,i,t)==doctest::Approx(k));
      }
    }
    e.velocity=50;
  }
  e.velocityMode=EvolveSettings::AccentBeat;
  e.frozen=true;e.frozenTick=96;
  ph.cycle=7;
  sampleSliceInitEven(&p.instruments[0].chip.sample,sliceModeEqual,128);
  ph.rows[6].fx[0]={fxSLI,128};
  ph.rows[2].volume=EMPTY_VALUE_8;
  g.prepare(p,0);
  CHECK(evolveMultiplier(e,g,6,0)==doctest::Approx(.501187));
  CHECK(evolveMultiplier(e,g,2,0)==1.f);
  CHECK(evolveMultiplier(e,g,7,0)==1.f);
  e.bypass=true;
  CHECK(evolveMultiplier(e,g,6,0)==1.f);
  e.bypass=false;
  e.select(0,false);
  g.prepare(p,0);
  CHECK_FALSE(g.accent.contrast());
  CHECK(evolveMultiplier(e,g,6,96)==1.f);
}

TEST_CASE_FIXTURE(EvolveRig,"Accent Follow Velocity protects peak hits and preserves pre-Memory trim") {
  auto& ph=p.phrases[0];
  for (int i=0;i<16;i+=2) hit(0,i);
  auto& e=ph.evolve;
  e.velocityMode=EvolveSettings::AccentOffbeat;e.velocity=50;
  e.activity=50;e.activityMode=EvolveSettings::FollowVelocity;
  e.memory=60;e.frozen=true;e.frozenTick=96;
  for (int i=0;i<16;i+=2) e.heldLoad[i]=120;
  EvolveGroup g;g.prepare(p,0);
  for (int i=0;i<16;i+=2) CHECK(g.rests(e,i,0)==(i%4==0));
  e.protect(0,true);
  CHECK_FALSE(g.rests(e,0,0));
  Phrase saved;
  REQUIRE(renderFrozenPhrase(p,0,e,saved));
  CHECK(saved.rows[0].sourceTrim()==doctest::Approx(.501187).epsilon(.00003));
  CHECK(saved.rows[0].trim()==doctest::Approx(.501187*e.memoryGain(.5f)).epsilon(.00003));
  CHECK(saved.rows[0].dynamics.input==100);
  CHECK(ph.rows[0].volume==100);
}

TEST_CASE_FIXTURE(EvolveRig,"Accent waits for the first strong Euclid rank and applies Ghost once at the destination") {
  auto& ph=p.phrases[0];
  hit(0,0);enableFill(ph);
  auto& e=ph.evolve;
  e.velocityMode=EvolveSettings::AccentOffbeat;e.velocity=50;
  e.fill.low=e.fill.high=40;e.fill.rhythm=FillSettings::Auto;
  evolveFill::Plan plan;
  plan.prepareFor(p,ph,e);
  REQUIRE(plan.accent.firstStrong==3);
  REQUIRE(plan.rank[10]==3);
  for (int t=0;t<=96;++t) {
    const float k=std::pow(10.f,-.3f*std::max(0,t-60)/36);
    CHECK(plan.accent.gain(e,0,t)==doctest::Approx(k));
    CHECK(plan.accent.gain(e,0,192-t)==doctest::Approx(k));
    for (int i:{4,7,10,13}) {
      PhraseRow out;
      if (!plan.resolve(ph,e,i,t,out)) continue;
      CHECK(out.trim()==doctest::Approx(.4*(i==10 ? 1.f:k)).epsilon(.0001));
      CHECK(out.sourceTrim()==out.trim());
      CHECK(out.dynamics.input==100);
    }
  }
  e.fill.extra=2;
  e.fill.rhythm=0;
  e.velocityMode=EvolveSettings::AccentBeat;
  plan.prepareFor(p,ph,e);
  CHECK_FALSE(plan.accent.contrast());
  e.fill.extra=4;plan.prepareFor(p,ph,e);
  PhraseRow out;
  REQUIRE(plan.resolve(ph,e,2,108,out));
  CHECK(out.trim()==doctest::Approx(.4*std::pow(10.,-5.25/20)).epsilon(.0001));
}

TEST_CASE("Accent live PCM agrees with frozen copy, source Interaction and Steps across block sizes") {
  auto audio=[](bool copy,bool bypass,int block) {
    EvolveRig x;
    auto& ph=x.p.phrases[0];
    x.hit(0,0);enableFill(ph);
    auto& e=ph.evolve;
    e.fill.low=e.fill.high=40;e.fill.rhythm=FillSettings::Auto;
    e.velocity=50;e.velocityMode=EvolveSettings::AccentOffbeat;
    e.frozen=true;e.frozenTick=96;
    for (int i=0;i<16;++i) x.hit(1,i,false);
    x.p.grooveSettings.interaction[1]={1,80,3};
    touch::EvolveMarks marks;
    marks.update(x.p,0,0,{},1);
    CHECK(marks.changed.has(0));
    if (bypass) e.velocity=0;
    if (copy) REQUIRE(touch::saveEvolvedPhrase(x.p,0,0,0,0,e)==touch::UniqueResult::changed);
    x.begin();
    return x.ticks(192,block);
  };
  auto live=audio(false,false,117),saved=audio(true,false,512);
  CHECK(live!=audio(false,true,117));
  float diff=0;
  for (size_t i=0;i<live.size();++i) diff=std::max(diff,std::abs(live[i]-saved[i]));
  CHECK(diff<.00005f);
}

TEST_CASE("Accent Print to Phrase captures Scale, Mutation and independent variable attack levels") {
  EvolveRig live,copy;
  scalePattern(live,false);
  auto& ph=live.p.phrases[0];
  auto& e=ph.evolve;
  e.duration=0;e.fill.extra=3;e.fill.rhythm=FillSettings::Manual+1;
  e.velocity=100;e.velocityMode=EvolveSettings::AccentBeat;
  live.begin();
  auto& capture=*chipnomadPhrasePrint(live.s.get());
  REQUIRE(capture.request(0,0,0,4));
  const auto pcm=live.ticks(384,117);
  live.ticks(4);
  scalePattern(copy,false);
  auto& out=copy.p.phrases[0];
  REQUIRE(capture.read(out));
  CHECK_FALSE(out.evolve.enabled());
  CHECK(out.steps()==64);
  int extras=0;
  for (int i=16;i<64;++i) if (out.rows[i].note!=EMPTY_VALUE_8) {
    if (i%4) {
      CHECK(out.rows[i].trim()==doctest::Approx(.25*.2511886).epsilon(.0002));
      ++extras;
    } else CHECK(out.rows[i].trim()==1.f);
  }
  CHECK(extras==9);
  copy.begin();
  CHECK(pcm==copy.ticks(384,512));
}

TEST_CASE_FIXTURE(EvolveRig,"Accent CCT 44 validates its mode and downgrades after removal") {
  EvolveRig loaded;
  scalePattern(*this);p.phrases[0].evolve.fill.rhythm=FillSettings::Auto;
  hit(1,0);hit(1,2);
  auto& e=p.phrases[1].evolve;
  const char* path="build/tests/accent44.cct";
  auto save=[&] {
    REQUIRE(projectSave(&p,path)==0);
    REQUIRE(projectLoad(&loaded.p,path)==0);
    CHECK(loaded.p.phrases[0].evolve.fill==p.phrases[0].evolve.fill);
    CHECK(loaded.p.phrases[1].evolve.velocityMode==e.velocityMode);
    std::ifstream in(path,std::ios::binary);
    return std::string(std::istreambuf_iterator<char>(in),{});
  };
  for (int mode:{4,5,6}) {
    e.velocityMode=mode;
    auto text=save();
    REQUIRE(text.find("Module 44.0")!=std::string::npos);
    auto pos=text.find(" "+std::to_string(mode)+" ",text.find("## AMBR evolve 1 "));
    REQUIRE(pos!=std::string::npos);
    for (char bad:{'0','3','7','9','x'}) {
      auto invalid=text;invalid[pos+1]=bad;
      std::ofstream(path,std::ios::binary)<<invalid;
      CHECK(projectLoad(&loaded.p,path)!=0);
      CHECK(loaded.p.phrases[1].evolve.velocityMode==mode);
    }
    text.replace(text.find("44.0"),4,"43.0");
    std::ofstream(path,std::ios::binary)<<text;
    CHECK(projectLoad(&loaded.p,path)!=0);
  }
  e.velocityMode=EvolveSettings::Rotate;
  CHECK(save().find("Module 43.0")!=std::string::npos);
  std::remove(path);
}
}

namespace {
TEST_CASE_FIXTURE(EvolveRig,"Accent counts only reachable Scale hits after key filtering, in audio and editor") {
  scalePattern(*this);
  auto& ph=p.phrases[0];auto& e=ph.evolve;
  e.velocityMode=EvolveSettings::AccentOffbeat;e.velocity=50;
  bool available=true;
  SUBCASE("usable targets") {}
  SUBCASE("no valid pitch within range") {
    available=false;
    e.ownKey=1;e.pitchKey={9,EvolveKey::Custom,1};
  }
  Phrase copy;
  REQUIRE(renderFrozenPhrase(p,0,e,copy));
  touch::EvolveMarks marks;
  marks.update(p,0,0,{},1);
  CHECK(marks.changed.has(0)==available);
  CHECK(copy.rows[0].trim()==doctest::Approx(available ? .501187:1.).epsilon(.00003));
  CHECK((copy.rows[2].note!=EMPTY_VALUE_8)==available);
  if (available) CHECK(copy.rows[2].trim()==doctest::Approx(.25).epsilon(.0001));
  begin();ticks(1);
  CHECK(gain()==doctest::Approx(copy.rows[0].trim()).epsilon(.00003));
}
}

namespace {
TEST_CASE_FIXTURE(EvolveRig,"Accent live mode changes rebuild the Fill contrast without restarting the clock") {
  auto& ph=p.phrases[0];
  hit(0,0);enableFill(ph);
  auto& e=ph.evolve;
  e.fill.ghost=0;e.fill.rhythm=FillSettings::Auto;
  e.velocityMode=EvolveSettings::AccentBeat;e.velocity=50;e.recovery=0;
  begin();ticks(96);
  auto listen=[&](uint8_t mode,bool bypass) {
    auto draft=ph;draft.evolve.velocityMode=mode;draft.evolve.bypass=bypass;
    REQUIRE(chipnomadQueueRhythmPreview(s.get(),0,draft,p.grooveSettings));
    const auto pcm=ticks(96,117);
    CHECK(e.velocityMode==EvolveSettings::AccentBeat);
    return pcm;
  };
  auto beat=listen(EvolveSettings::AccentBeat,false);
  auto off=listen(EvolveSettings::AccentOffbeat,false);
  CHECK(read().percent==100);
  auto dry=listen(EvolveSettings::AccentOffbeat,true);
  REQUIRE(fillPeak(beat,0)>0.f);
  REQUIRE(fillPeak(off,10)>0.f);
  CHECK(fillPeak(off,0)/fillPeak(beat,0)==doctest::Approx(.501187).epsilon(.005));
  CHECK(fillPeak(beat,10)/fillPeak(off,10)==doctest::Approx(.501187).epsilon(.005));
  CHECK(fillPeak(dry,10)==0.f);
  REQUIRE(chipnomadQueueProjectRefresh(s.get()));
  CHECK(ticks(96,117)==beat);
}

TEST_CASE("Accent in a WAV stem follows the same strong and weak steps as a saved copy") {
  auto stem=[](bool copy) {
    EvolveRig x;
    x.p.tracksCount=1;
    auto& ph=x.p.phrases[0];
    x.hit(0,0);enableFill(ph);
    auto& e=ph.evolve;
    e.fill.ghost=0;e.fill.rhythm=FillSettings::Auto;
    e.velocity=100;e.velocityMode=EvolveSettings::AccentOffbeat;
    e.frozen=true;e.frozenTick=96;
    if (copy) {
      Phrase printed;
      REQUIRE(renderFrozenPhrase(x.p,0,e,printed));
      ph=printed;
    }
    ExporterWAV out("build/tests/accent-stem",&x.p,0,48000,16,1.f,true);
    int guard=0;
    while (out.next()!=-1) REQUIRE(++guard<60);
    REQUIRE(out.finish()==0);
    const char* path="build/tests/accent-stem-01.wav";
    InstrumentSample wav{};
    char error[128]{};
    REQUIRE(sampleLoadWav16(path,&wav,error,sizeof(error))==0);
    std::remove(path);
    std::unique_ptr<int16_t,decltype(&std::free)> pcm(wav.data,std::free);
    REQUIRE(wav.frameCount>95000);
    auto peak=[&](int i) {
      auto* start=wav.data+wav.channels*i*9000;
      return *std::max_element(start,start+wav.channels*4500);
    };
    REQUIRE(peak(10)>0);
    CHECK(double(peak(0))/peak(10)==doctest::Approx(.251189).epsilon(.01));
    CHECK(double(peak(7))/peak(10)==doctest::Approx(.251189).epsilon(.01));
    return peak(10);
  };
  CHECK(stem(false)==stem(true));
}
}

namespace {
TEST_CASE_FIXTURE(EvolveRig,"Suggest rhythm plays the next loop without restarting or changing another track") {
  using namespace touch;
  p.instruments[0].chip.sample.frameCount=32;
  hit(0,0,false);hit(0,4,false);hit(1,2,false);hit(1,5,false);
  auto& ph=p.phrases[0];
  Batch b;b.op=BatchOp::suggest;b.range(0,15);
  b.suggestion.begin(p,ph,b.mask,0);
  begin();
  CHECK(evolveOnsets(ticks(96)).size()==4);
  for (int style:{0,1,2}) {
    b.suggestion.style=style;
    RhythmPreview draft(p,0,0,b);
    REQUIRE(chipnomadQueueRhythmPreview(s.get(),0,draft.phrase,draft.groove));
    auto audio=ticks(96,117);
    auto a=evolveOnsets(audio);
    auto repeat=evolveOnsets(ticks(96,250));
    CHECK(a==repeat);
    // T2 has an isolated attack at 06 and coincides with Push at 03.
    // Count distinct times, then check both voices contribute to the mix.
    std::vector<int> expected;
    for (int i=0;i<16;++i)
      if (draft.phrase.rows[i].note==48 || p.phrases[1].rows[i].note==48) expected.push_back(i);
    REQUIRE(a.size()==expected.size());
    for (size_t j=0;j<a.size();j++) CHECK(a[j]/1500==expected[j]);
    auto peak=[&](int i){
      auto it=audio.begin()+i*3000;
      return *std::max_element(it,it+96);
    };
    REQUIRE(peak(5)>0);
    CHECK(peak(2)/peak(5)==doctest::Approx(b.suggestion.added().has(2)?2.f:1.f).epsilon(.02));
    CHECK(evolveFill::blank(ph.rows[7]));
    CHECK(p.phrases[1].rows[2].note==48);
  }
  REQUIRE(chipnomadQueueProjectRefresh(s.get()));
  CHECK(evolveOnsets(ticks(96)).size()==4);
  RhythmPreview applied(p,0,0,b);
  REQUIRE(chipnomadAuditionPhrase(s.get(),0,applied.phrase,&applied.groove));
  auto preview=ticks(96,250);
  b.apply(ph.rows,p.pitchTable.length,ph.steps());
  REQUIRE(chipnomadQueueProjectRefresh(s.get()));
  CHECK(ticks(96,250)==preview);
}

TEST_CASE_FIXTURE(EvolveRig,"Suggest rhythm never fills FX, Evolve ranges, inherited notes or outside Cycle") {
  auto& ph=p.phrases[0];
  ph.length=128;ph.cycle=19;ph.continueCycle=true;
  hit(0,0,false);hit(0,13,false);
  ph.rows[1].fx[2]={fxPAN,0};
  ph.rows[2].volume=0;ph.rows[3].instrument=0;
  ph.rows[4].swing=50;ph.rows[5].timing=-1;
  ph.rows[6].noteEQ.hz[0]=100;
  ph.rows[7].dynamics.micros=100;
  ph.rows[8].dynamics.rest=1;
  ph.evolve.velocity=70;ph.evolve.select(9,true);ph.evolve.protect(9,true);
  ph.evolve.fill.range=StepMask::single(10);
  ph.rows[13].instrument=EMPTY_VALUE_8;
  touch::Batch b;b.range(0,127);b.mask^=StepMask::single(15);
  auto& plan=b.suggestion;
  plan.begin(p,ph,b.mask,0);
  CHECK(plan.capacity==4);
  CHECK(plan.freeAt(14));CHECK(plan.freeAt(16));CHECK(plan.freeAt(17));CHECK(plan.freeAt(18));
  plan.amount=4;plan.rebuild();
  auto before=ph;
  ph.rows[18].fx[0]={fxSPT,3};
  CHECK_FALSE(plan.apply(ph.rows,128));
  CHECK(evolveFill::blank(ph.rows[14]));
  ph=before;
  REQUIRE(plan.apply(ph.rows,128));
  CHECK(ph.rows[18].note==48);
  for (int i=0;i<128;i++) if (!plan.added().has(i))
    CHECK(!std::memcmp(ph.rows+i,before.rows+i,sizeof(PhraseRow)));
}

TEST_CASE_FIXTURE(EvolveRig,"Suggest rhythm handles every length, scarce space, empty grids and tail risk") {
  auto& ph=p.phrases[0];
  touch::Batch b;b.range(0,127);
  auto& plan=b.suggestion;
  for (int n=1;n<=128;++n) {
    ph.length=n;
    plan.begin(p,ph,b.mask,0);
    REQUIRE(plan.capacity==n);
    for (int amount:{1,(n+1)/2,n}) {
      plan.amount=amount;plan.rebuild();
      auto before=plan;
      plan.rebuild();
      for (int j=0;j<3;j++) if (plan.has(j)) {
        auto m=plan.patterns[j];
        CHECK(m==before.patterns[j]);
        int count=0;
        for (int i=0;i<128;i++) if (m.has(i)) { ++count;REQUIRE(i<n); }
        CHECK(count==amount);
        for (int k=0;k<j;k++) CHECK(m!=plan.patterns[k]);
      }
    }
  }
  ph.length=16;
  hit(0,0,false);
  auto& a=p.instruments[0].chip.sample;
  a.sampleRate=1000;
  plan.begin(p,ph,StepMask{3},0);
  CHECK(plan.tailRisk);
  plan.toggleRest(1);
  CHECK_FALSE(plan.added());CHECK_FALSE(plan.tailRisk);
  plan.toggleRest(1);
  CHECK(plan.added().has(1));
  a.sampleRate=8000;
  plan.begin(p,ph,StepMask{3},0);
  CHECK_FALSE(plan.tailRisk);
}
}

namespace {
TEST_CASE_FIXTURE(EvolveRig,"Reference rhythm aligns different chain lengths from Song Play and stops at silence") {
  using namespace touch;
  p.phrases[0].length=8;
  p.chains[0].rows[1].phrase=2;
  phraseClear(&p.phrases[2]);
  p.phrases[2].length=16;
  hit(1,0,false);hit(1,10,false);
  RhythmReference map;
  map.scan(p,0,0,1,2,1,true);
  REQUIRE(map.state==RhythmReference::Ready);
  CHECK(map.hits==StepMask(0x104)); // step 11, then 01 of the repeated reference
  CHECK(map.allows(2,true));
  CHECK(map.allows(7,false));
  map.scan(p,0,0,1,2,1,false);
  CHECK(map.hits==StepMask(4));
  for (int i=8;i<16;++i) {
    CHECK_FALSE(map.allows(i,true));CHECK_FALSE(map.allows(i,false));
  }
  chainClear(&p.chains[4]);p.chains[4].rows[0].phrase=4;
  phraseClear(&p.phrases[4]); hit(4,3,false);p.song[1][1]=4;
  map.scan(p,0,0,1,2,1,false);
  CHECK(map.hits==StepMask(0x804));
  for (int t:{0,1,4}) {
    auto& pat=p.patterns[t];pat.length=t ? 1:2;
    for (int i=0;i<pat.length;i++) pat.bars[i].phrase=p.chains[t].rows[i].phrase;
  }
  p.viewMode=ViewMode::simplified;
  map.scan(p,0,0,1,2,1,false);
  CHECK(map.hits==StepMask(0x804));
  p.patterns[0].length=1;
  map.scan(p,0,0,1,2,1,true);
  CHECK(map.state==RhythmReference::Irregular);
}

TEST_CASE_FIXTURE(EvolveRig,"Reference rhythm handles Cycle Continue, mixed steps and 128 step phrases") {
  using namespace touch;
  auto& ph=p.phrases[0];
  ph.cycle=5;ph.continueCycle=true;
  p.chains[0].rows[1].phrase=0;
  hit(1,0,false);hit(1,5,false);hit(1,10,false);hit(1,15,false);
  RhythmReference map;
  map.scan(p,0,0,1,0,1,true);
  CHECK(map.hits==StepMask(2)); // Carry the 16th step across the boundary
  CHECK(map.allows(1,true));
  ph.continueCycle=false;
  map.scan(p,0,0,1,0,1,true);
  CHECK(map.hits==StepMask(1));
  p.phrases[1].rows[5]=p.phrases[1].rows[6];
  map.scan(p,0,0,0,0,1,true);
  CHECK(map.hits.has(0));CHECK(map.gaps.has(0));
  CHECK_FALSE(map.allows(0,true)); CHECK_FALSE(map.allows(0,false));
  CHECK(map.allows(1,false));
  ph.cycle=0;ph.length=128;
  phraseClear(&p.phrases[1]);p.phrases[1].cycle=5;p.phrases[1].continueCycle=true;
  hit(1,2,false);
  map.scan(p,0,0,0,0,1,true);
  for(int i=0;i<128;i++) CHECK(map.hits.has(i)==(i%5==2));
  RhythmSuggestions s;
  s.begin(p,ph,StepMask::single(127),0);s.setReference(map);
  CHECK(s.style==RhythmSuggestions::With);
  REQUIRE(s.apply(ph.rows,128));
  CHECK(ph.rows[127].note==48);
}

TEST_CASE_FIXTURE(EvolveRig,"Reference rhythm rejects shared sources, structural FX, and inherited next notes") {
  using namespace touch;
  RhythmReference map;
  hit(1,2,false);hit(1,4,false);hit(1,8,false);
  p.phrases[1].rows[4].dynamics.rest=1;
  p.phrases[1].rows[8].volume=0;
  map.scan(p,0,0,0,0,1,true);
  CHECK(map.hits==StepMask(4));
  p.chains[1].rows[1].phrase=0;
  map.scan(p,0,0,0,0,1,true);
  CHECK(map.state==RhythmReference::Shared);
  p.chains[1].rows[1].phrase=EMPTY_VALUE_16;
  for (int t:{0,1}) for(auto fx:{fxHOP,fxSNG,fxSPD,fxGRV,fxGGR}) {
    auto& command=p.phrases[t].rows[7].fx[1];
    command={fx,1};map.scan(p,0,0,0,0,1,true);
    CHECK(map.state==RhythmReference::Irregular);
    command={FX_ID_EMPTY,0};
  }
  hit(0,6,false);
  p.chains[0].rows[1].phrase=2;phraseClear(&p.phrases[2]);
  hit(2,5,false);p.phrases[2].rows[5].instrument=EMPTY_VALUE_8;
  map.scan(p,0,0,0,0,1,true);
  CHECK(map.allows(5,false));
  for(int i=7;i<16;i++) CHECK_FALSE(map.allows(i,false));
  p.phrases[2].rows[5].instrument=0;
  map.scan(p,0,0,0,0,1,true);
  CHECK(map.allows(15,false));
  map.scan(p,0,0,0,0,0,true);
  CHECK(map.state==RhythmReference::Empty);
  map.scan(p,0,0,0,0,-1,true);
  CHECK(map.state==RhythmReference::Empty);
}

TEST_CASE_FIXTURE(EvolveRig,"Reference rhythm counts and placements agree with the strict two-track experiment") {
  using namespace touch;
  hit(0,2,false);hit(0,10,false);
  RhythmSuggestions s;
  s.begin(p,p.phrases[0],StepMask(65535),0);
  s.amount=4;
  RhythmReference ref;ref.state=RhythmReference::Ready;ref.track=1;
  int counts[5]{};
  for(unsigned mask=0;mask<=65535;mask++) {
    if (__builtin_popcount(mask)!=4) continue;
    ref.hits=mask; ref.gaps=65535^mask;
    s.setReference(ref);
    s.style=RhythmSuggestions::Between;
    CHECK(s.addedCount()==4);
    CHECK((s.added()&(mask|0x404))==0);
    if (mask==0x941) CHECK(s.added()==StepMask(0x5090));
    s.style=RhythmSuggestions::With;
    CHECK(s.added()==StepMask(mask&~0x404));
    counts[s.addedCount()]++;
  }
  CHECK(counts[4]==1001);CHECK(counts[3]==728);CHECK(counts[2]==91);
}

TEST_CASE_FIXTURE(EvolveRig,"Reference rhythm auditions With and Between live and preserves the other track") {
  using namespace touch;
  p.instruments[0].chip.sample.frameCount=32;
  hit(0,2,false);hit(0,10,false);
  for(int i:{0,6,8,11})hit(1,i,false);
  Phrase initial=p.phrases[1];
  Batch b;b.op=BatchOp::suggest;b.range(0,15);
  auto& sgg=b.suggestion;
  sgg.begin(p,p.phrases[0],b.mask,0);
  RhythmReference ref;ref.scan(p,0,0,0,0,1,true);
  sgg.amount=4;sgg.setReference(ref);
  begin();
  CHECK(evolveOnsets(ticks(96)).size()==6);
  for(int style:{int(RhythmSuggestions::Between),int(RhythmSuggestions::With),-1}) {
    sgg.style=style;
    RhythmPreview draft(p,0,0,b,style<0);
    REQUIRE(chipnomadQueueRhythmPreview(s.get(),0,draft.phrase,draft.groove));
    auto audio=ticks(96,117);
    CHECK(evolveOnsets(audio).size()==(style==RhythmSuggestions::Between ? 10:6));
    auto peak=[&](int i) {
      auto it=audio.begin()+i*3000;
      return *std::max_element(it,it+96);
    };
    REQUIRE(peak(2)>0);
    for (int i:{0,6,8,11}) CHECK(peak(i)/peak(2)==doctest::Approx(style==RhythmSuggestions::With ? 2.f:1.f).epsilon(.02));
    CHECK(!std::memcmp(p.phrases[1].rows,initial.rows,sizeof(initial.rows)));
  }
  sgg.style=RhythmSuggestions::With;
  RhythmPreview draft(p,0,0,b);
  REQUIRE(chipnomadQueueRhythmPreview(s.get(),0,draft.phrase,draft.groove));
  auto preview=ticks(96);
  REQUIRE(sgg.apply(p.phrases[0].rows,16));
  REQUIRE(chipnomadQueueProjectRefresh(s.get()));
  CHECK(ticks(96)==preview);
}
}

namespace {
TEST_CASE_FIXTURE(EvolveRig,"Pattern checks every pair of written hits and protected rest on a full bar") {
  using Plan=touch::RhythmSuggestions;
  auto& ph=p.phrases[0];
  const unsigned expected[]={0x4444,0x1010,0x1041,0x1451,0x5249};
  int trials=0;
  for (int a=0;a<15;++a) for (int b=a+1;b<16;++b) {
    phraseClear(&ph);hit(0,a,false);hit(0,b,false);
    const unsigned own=(1u<<a)|(1u<<b);
    Plan s;s.begin(p,ph,0xffff,0,0,true);
    for (int x=0;x<16;++x) if (x!=a && x!=b) {
      s.toggleRest(x);
      for (int style=Plan::Offbeat;style<Plan::Euclidean;++style) {
        s.style=style;
        const unsigned allowed=expected[style-Plan::Offbeat]&~own&~(1u<<x);
        REQUIRE(s.added()==StepMask(allowed));++trials;
      }
      s.toggleRest(x);
    }
  }
  CHECK(trials==8400);
}

TEST_CASE_FIXTURE(EvolveRig,"Pattern preserves timing FX EQ Evolve and validates every destination before writing") {
  auto& ph=p.phrases[0];
  ph.rows[0].timing=-1;ph.rows[3].fx[0]={fxPAN,18};
  ph.rows[6].noteEQ.hz[0]=100;ph.evolve.select(9,true);ph.evolve.protect(9,true);
  REQUIRE(ph.evolve.protectedHit(9));
  ph.evolve.velocity=50;ph.evolve.select(10,true);
  touch::RhythmSuggestions s;s.begin(p,ph,0xffff,0,0,true);
  s.style=s.DoubleTresillo;
  CHECK(s.added()==StepMask(0x5000));
  s.style=s.Cinquillo;
  CHECK_FALSE(s.added().has(10));
  s.style=s.DoubleTresillo;
  ph.rows[14].swing=55;
  CHECK_FALSE(s.apply(ph.rows,16));
  CHECK(evolveFill::blank(ph.rows[12]));
  CHECK(ph.rows[14].swing==55);
  ph.rows[14].swing=0;
  CHECK_FALSE(s.apply(ph.rows,32));
  auto before=ph;
  REQUIRE(s.apply(ph.rows,16));
  for (int i=0;i<16;++i) if(i!=12 && i!=14)
    CHECK(!std::memcmp(&before.rows[i],&ph.rows[i],sizeof(PhraseRow)));
}

TEST_CASE_FIXTURE(EvolveRig,"Pattern preview switches on a running loop and commits identical audio") {
  using namespace touch;
  p.instruments[0].chip.sample.frameCount=32;
  hit(0,0,false);hit(1,1,false);
  auto& ph=p.phrases[0];
  Batch b;b.op=BatchOp::suggest;b.range(0,15);
  auto& plan=b.suggestion;
  plan.begin(p,ph,b.mask,0,0,true);
  begin();
  auto original=ticks(96);
  CHECK(evolveOnsets(original).size()==2);
  auto render=[&](int style) {
    plan.style=style;
    RhythmPreview draft(p,0,0,b,style<0);
    REQUIRE(chipnomadQueueRhythmPreview(s.get(),0,draft.phrase,draft.groove));
    return ticks(96,117);
  };
  auto first=render(plan.Tresillo);
  auto times=evolveOnsets(first);
  REQUIRE(times.size()==4);
  CHECK(times[2]/1500==6);CHECK(times[3]/1500==12);
  CHECK(evolveOnsets(render(plan.Offbeat)).size()==6);
  CHECK(render(-1)==original);
  CHECK(render(plan.Tresillo)==first);
  CHECK(evolveFill::blank(ph.rows[6]));
  REQUIRE(plan.apply(ph.rows,16));
  REQUIRE(chipnomadQueueProjectRefresh(s.get()));
  CHECK(ticks(96)==first);
}
}

namespace {
TEST_CASE_FIXTURE(EvolveRig,"Pattern saves ordinary editable steps without Evolve or a link to the source") {
  auto& ph=p.phrases[0];
  hit(0,0,false);ph.rows[0].volume=73;
  touch::RhythmSuggestions plan;
  plan.begin(p,ph,0xffff,0,0,true);
  plan.style=plan.Cinquillo;
  plan.toggleRest(6);
  REQUIRE(plan.apply(ph.rows,16));
  const char* file="build/tests/pattern45.cct";
  REQUIRE(projectSave(&p,file)==0);
  EvolveRig other;
  REQUIRE(projectLoad(&other.p,file)==0);
  auto& loaded=other.p.phrases[0];
  CHECK_FALSE(loaded.evolve.enabled());
  for (int i=0;i<16;++i) {
    if (i==0 || i==4 || i==10 || i==12) {
      CHECK(loaded.rows[i].note==48);
      CHECK(loaded.rows[i].instrument==0);
      CHECK(loaded.rows[i].volume==73);
    } else CHECK(evolveFill::blank(loaded.rows[i]));
  }
  loaded.rows[0].note=55;
  CHECK(loaded.rows[4].note==48);
  std::remove(file);
}
}

namespace {
TEST_CASE_FIXTURE(EvolveRig,"Pattern rotates before applying disjoint selections, rests and protected steps") {
  using Plan=touch::RhythmSuggestions;
  auto& ph=p.phrases[0];
  hit(0,0,false);ph.rows[3].fx[0]={fxPAN,18};ph.rows[7].noteEQ.hz[0]=100;
  ph.evolve.velocity=50;ph.evolve.select(10,true);
  ph.evolve.select(9,true);ph.evolve.protect(9,true);
  Plan plan;plan.begin(p,ph,0xffdb,0,0,true);plan.toggleRest(6);
  const unsigned writable=0xffdbu&~(1u|8u|64u|128u|512u|1024u);
  const unsigned expected[]={0x4444,0x1010,0x1041,0x1451,0x5249};
  for (int shift=-8;shift<=8;shift++) {
    plan.shift=shift;
    for (int n:{4,8,16}) for (int k=1;k<=n;k++) {
      plan.grid=n;plan.hits=k;plan.rebuild();plan.style=Plan::Euclidean;
      unsigned mask=0;
      for (int i=0;i<k;++i) mask|=1u<<((((i*n+k-1)/k)*(16/n)+shift+16)%16);
      REQUIRE(plan.target(plan.style)==StepMask(mask));
      REQUIRE(plan.added()==StepMask(mask&writable));
    }
    for (int f=0;f<5;++f) {
      plan.style=Plan::Offbeat+f;
      const int pos=(shift+16)%16;
      const unsigned mask=(expected[f]<<pos)|(expected[f]>>(16-pos));
      REQUIRE(plan.added()==StepMask(mask&writable));
    }
  }
}

TEST_CASE_FIXTURE(EvolveRig,"Pattern estimates retriggers for new hits, existing notes and the actual chop") {
  auto& ph=p.phrases[0];
  auto& sample=p.instruments[0].chip.sample;
  sample.sampleRate=900; // 720 frames, 800 ms at source rate. One step = 187.5 ms.
  touch::RhythmSuggestions plan;
  plan.begin(p,ph,0xffff,0,0,true);plan.style=plan.Euclidean;plan.rebuild();
  CHECK_FALSE(plan.tailRisk);
  plan.grid=8;plan.rebuild();
  REQUIRE(plan.tailRisk);CHECK(plan.tailFrom==13);CHECK(plan.tailTo==1);
  plan.wrapTails=false;plan.checkTails();CHECK_FALSE(plan.tailRisk);
  plan.wrapTails=true;plan.toggleRest(0);CHECK_FALSE(plan.tailRisk);
  hit(0,3,false);
  plan.begin(p,ph,0x0001,0,0,true);plan.style=plan.Tresillo;plan.rebuild();
  REQUIRE(plan.tailRisk);CHECK(plan.tailFrom==1);CHECK(plan.tailTo==4);
  sampleSliceInitEven(&sample,sliceModeEqual,4);
  ph.rows[3].fx[0]={fxSLI,4};
  plan.begin(p,ph,0xffff,0,0,true);plan.style=plan.Tresillo;plan.rebuild();
  REQUIRE(plan.sounds[0].slice==4);
  CHECK_FALSE(plan.tailRisk);
  plan.compare=true;plan.checkTails();CHECK_FALSE(plan.tailRisk);
}

TEST_CASE_FIXTURE(EvolveRig,"Pattern hears shifted Euclidean hits during playback and commits the same loop") {
  using namespace touch;
  p.instruments[0].chip.sample.frameCount=32;
  hit(0,0,false);
  auto& ph=p.phrases[0];
  Batch b;b.op=BatchOp::suggest;b.range(0,15);
  auto& plan=b.suggestion;
  plan.begin(p,ph,b.mask,0,0,true);
  begin();
  auto original=ticks(96);
  auto render=[&]() {
    RhythmPreview draft(p,0,0,b,!plan.added());
    REQUIRE(chipnomadQueueRhythmPreview(s.get(),0,draft.phrase,draft.groove));
    return ticks(96,117);
  };
  plan.style=plan.Euclidean;plan.grid=8;plan.shift=1;plan.toggleRest(6);
  auto shifted=render();
  auto times=evolveOnsets(shifted);
  REQUIRE(times.size()==4);
  CHECK(times[0]/1500==0);CHECK(times[1]/1500==1);
  CHECK(times[2]/1500==7);CHECK(times[3]/1500==13);
  plan.compare=true;CHECK(render()==original);
  plan.compare=false;CHECK(render()==shifted);
  REQUIRE(plan.apply(ph.rows,16));
  REQUIRE(chipnomadQueueProjectRefresh(s.get()));
  CHECK(ticks(96)==shifted);
}
}

namespace {
TEST_CASE_FIXTURE(EvolveRig,"Pattern Accent on a running loop changes gain only and saves ordinary levels") {
  using namespace touch;
  auto& ph=p.phrases[0];
  p.instruments[0].chip.sample.frameCount=32;
  Batch b;b.op=BatchOp::suggest;b.range(0,15);
  auto& plan=b.suggestion;
  plan.begin(p,ph,b.mask,0,0,true);
  plan.style=plan.Euclidean;plan.hits=8;plan.rebuild();plan.accent.scan(p,0,0,0,0);
  begin();ticks(96);
  auto render=[&]() {
    RhythmPreview draft(p,0,0,b,!plan.added());
    REQUIRE(chipnomadQueueRhythmPreview(s.get(),0,draft.phrase,draft.groove));
    return ticks(96,117);
  };
  auto flat=render();plan.accent.mode=PatternAccent::Beat;
  auto beat=render();
  REQUIRE(evolveOnsets(flat).size()==8);
  CHECK(evolveOnsets(flat)==evolveOnsets(beat));
  auto peak=[](const std::vector<float>& audio,int hit) {
    float out=0;
    for(int i=hit*6000;i<(hit+1)*6000;++i) out=std::max(out,std::abs(audio[i]));
    return out;
  };
  for(int i=0;i<8;++i) {
    REQUIRE(peak(flat,i)>0);
    CHECK(peak(beat,i)/peak(flat,i)==doctest::Approx(i%2 ? .5:1).epsilon(.02));
  }
  plan.accent.mode=PatternAccent::Offbeat;
  auto other=render();
  CHECK(evolveOnsets(other)==evolveOnsets(flat));
  for (int i=0;i<8;++i) CHECK(peak(other,i)==doctest::Approx(peak(beat,i^1)).epsilon(.02));
  plan.accent.bypass=true;CHECK(render()==flat);
  plan.accent.bypass=false;CHECK(render()==other);
  REQUIRE(plan.apply(ph.rows,16));
  REQUIRE(chipnomadQueueProjectRefresh(s.get()));CHECK(ticks(96)==other);
  const char* file="build/tests/pattern47.cct";
  REQUIRE(projectSave(&p,file)==0);
  EvolveRig loaded;
  REQUIRE(projectLoad(&loaded.p,file)==0);std::remove(file);
  CHECK_FALSE(loaded.p.phrases[0].evolve.enabled());
  for(int i=0;i<16;++i) {
    const auto& row=loaded.p.phrases[0].rows[i];
    if (i%2) CHECK(evolveFill::blank(row));
    else { CHECK(row.volume==(i%4 ? 100:50));CHECK_FALSE(row.hasTrim()); }
  }
}

TEST_CASE_FIXTURE(EvolveRig,"Pattern Accent protects the next attack in rendered audio across a Chain boundary") {
  using namespace touch;
  p.instruments[0].chip.sample.frameCount=32;
  auto& ph=p.phrases[0];
  p.chains[0].rows[1].phrase=2;
  phraseClear(&p.phrases[2]);hit(2,0,false);
  auto& next=p.phrases[2].rows[0];next.volume=EMPTY_VALUE_16;
  const auto saved=next;
  Batch b;b.op=BatchOp::suggest;b.range(0,15);
  auto& plan=b.suggestion;
  plan.begin(p,ph,b.mask,0,0,true);plan.style=plan.Euclidean;plan.hits=8;plan.rebuild();
  plan.accent.scan(p,0,0,0,0);
  begin();ticks(192);
  auto render=[&]() {
    RhythmPreview draft(p,0,0,b);
    REQUIRE(chipnomadQueueRhythmPreview(s.get(),0,draft.phrase,draft.groove));
    return ticks(192);
  };
  auto flat=render();plan.accent.mode=PatternAccent::Beat;
  CHECK(plan.levels().kept==(1u<<14));
  CHECK(plan.levels().soft==0x0444);
  auto beat=render();
  REQUIRE(evolveOnsets(flat).size()==9);CHECK(evolveOnsets(flat)==evolveOnsets(beat));
  CHECK(flat!=beat);
  CHECK(std::equal(beat.begin()+48000,beat.end(),flat.begin()+48000));
  REQUIRE(plan.apply(ph.rows,16));
  CHECK(ph.rows[14].volume==100);
  CHECK(!std::memcmp(&saved,&next,sizeof(next)));
  REQUIRE(chipnomadQueueProjectRefresh(s.get()));CHECK(ticks(192)==beat);
}

TEST_CASE_FIXTURE(EvolveRig,"Pattern Accent scans other uses and protects the last actual addition after X") {
  using namespace touch;
  auto& ph=p.phrases[0];
  RhythmSuggestions plan;
  plan.begin(p,ph,0xffff,0,0,true);plan.style=plan.Euclidean;plan.hits=8;
  plan.accent.mode=PatternAccent::Beat;plan.rebuild();
  p.song[2][1]=2;p.song[3][1]=3;
  chainClear(&p.chains[2]);chainClear(&p.chains[3]);
  p.chains[2].rows[0].phrase=0;p.chains[3].rows[0].phrase=3;
  phraseClear(&p.phrases[3]);hit(3,3,false);
  auto& next=p.phrases[3].rows[3];next.volume=EMPTY_VALUE_16;
  plan.accent.scan(p,0,0,0,0);
  CHECK(plan.levels().kept==(1u<<14));
  plan.toggleRest(14);CHECK(plan.levels().kept==0);
  plan.toggleRest(12);CHECK(plan.levels().kept==(1u<<10));
  next.volume=73;plan.accent.scan(p,0,0,0,0);
  CHECK(plan.levels().kept==0);CHECK(plan.levels().soft==0x444);
  next.volume=EMPTY_VALUE_16;ph.cycle=16;ph.continueCycle=true;
  plan.accent.scan(p,0,0,0,0);CHECK(plan.levels().soft==0);
  ph.continueCycle=false;
  p.song[2][1]=3;p.song[3][1]=2;
  plan.accent.scan(p,0,0,0,0);CHECK(plan.levels().kept==(1u<<10));
}
}

TEST_CASE_FIXTURE(EvolveRig,"Pattern Groove auditions both directions on weak attacks and roundtrips the applied sound") {
  using namespace touch;
  auto& ph=p.phrases[0];
  p.instruments[0].chip.sample.frameCount=32;
  Batch b;b.op=BatchOp::suggest;b.range(0,15);
  auto& sgt=b.suggestion;
  sgt.begin(p,ph,b.mask,0,0,true);sgt.style=sgt.Euclidean;sgt.hits=8;
  sgt.accent.scan(p,0,0,0,0);sgt.accent.mode=PatternAccent::Beat;
  auto& g=sgt.groove;
  g.scan(p,ph,0);g.status=sgt.clockStatus(p,nullptr);
  REQUIRE(g.status==PatternGroove::Ready);
  g.softOnly=true;sgt.rebuild();
  begin();ticks(96);
  auto play=[&]() {
    sgt.checkTails();
    RhythmPreview draft(p,0,0,b,!sgt.added());
    REQUIRE(chipnomadQueueRhythmPreview(s.get(),0,draft.phrase,draft.groove));
    ticks(96,117);
    return evolveOnsets(ticks(96,117));
  };
  auto straight=play();REQUIRE(straight.size()==8);
  g.mode=PatternGroove::Late;
  auto late=play();REQUIRE(late.size()==8);
  g.mode=PatternGroove::Early;
  auto early=play();REQUIRE(early.size()==8);
  for (int i=0;i<8;i++) {
    CHECK(late[i]-straight[i]==(i%2 ? 80:0));
    CHECK(early[i]-straight[i]==(i%2 ? -80:0));
  }
  g.bypass=true;CHECK(play()==straight);
  sgt.hearDraft();sgt.compare=true;CHECK(play().empty());
  sgt.hearDraft();CHECK(play()==early);
  REQUIRE(sgt.apply(ph.rows,16));
  REQUIRE(chipnomadQueueProjectRefresh(s.get()));ticks(96);
  CHECK(evolveOnsets(ticks(96))==early);
  const char* file="build/tests/pattern48.cct";
  REQUIRE(projectSave(&p,file)==0);
  EvolveRig loaded;
  REQUIRE(projectLoad(&loaded.p,file)==0);std::remove(file);
  for (int i=0;i<16;i+=2) {
    auto& r=loaded.p.phrases[0].rows[i];
    CHECK(r.volume==(i%4 ? 50:100));
    CHECK(r.dynamics.micros==(i%4 ? -10000:0));
    CHECK(r.dynamics.wideTiming==bool(i%4));
    CHECK(r.timing==0);CHECK(r.swing==0);
  }
  StepEditor edit;edit.begin(p,0,0,0,StepMask::single(2),0,false);
  CHECK(edit.fine);CHECK(edit.value(StepEditor::Timing,p.tickRate)==-10000);
}

TEST_CASE_FIXTURE(EvolveRig,"Pattern Groove respects inherited volume protection and adds no duplicate swing") {
  using namespace touch;
  p.instruments[0].chip.sample.frameCount=32;
  p.chains[0].rows[1].phrase=2;phraseClear(&p.phrases[2]);
  hit(2,0,false);p.phrases[2].rows[0].volume=EMPTY_VALUE_16;
  p.grooveSettings.global=158;
  auto& ph=p.phrases[0];RhythmSuggestions edit;
  edit.begin(p,ph,0xffff,0,0,true);edit.style=edit.Euclidean;edit.hits=8;
  edit.accent.scan(p,0,0,0,0);edit.accent.mode=PatternAccent::Beat;
  edit.groove.scan(p,ph,0);edit.groove.status=edit.clockStatus(p,nullptr);
  edit.groove.mode=PatternGroove::Late;edit.groove.softOnly=true;edit.rebuild();
  CHECK(edit.timed()==StepMask(0x444));
  REQUIRE(edit.apply(ph.rows,16));
  CHECK(ph.rows[14].volume==100);CHECK(ph.rows[14].dynamics.micros==0);
  CHECK(ph.rows[2].swing==0);CHECK(ph.rows[2].timing==0);
  begin();auto attacks=evolveOnsets(ticks(192,117));REQUIRE(attacks.size()==9);
  CHECK(std::abs(attacks[1]-(3000+500+80))<=2);
  CHECK(std::abs(attacks[7]-(21000+500))<=2);
}

TEST_CASE_FIXTURE(EvolveRig,"Pattern Swing plays both divisions live and saves only the applied native ratios") {
  using namespace touch;
  auto& ph=p.phrases[0];p.instruments[0].chip.sample.frameCount=32;
  Batch b;b.op=BatchOp::suggest;b.range(0,15);
  auto& edit=b.suggestion;
  edit.begin(p,ph,b.mask,0,0,true);edit.style=edit.Euclidean;edit.hits=16;
  edit.accent.scan(p,0,0,0,0);edit.accent.mode=PatternAccent::Beat;
  auto& g=edit.groove;
  g.scan(p,ph,0);g.status=edit.clockStatus(p,nullptr);
  REQUIRE(g.status==PatternGroove::Ready);
  edit.rebuild();begin();ticks(96);
  auto play=[&]() {
    edit.checkTails();
    RhythmPreview draft(p,0,0,b,!edit.added());
    REQUIRE(chipnomadQueueRhythmPreview(s.get(),0,draft.phrase,draft.groove));
    ticks(96,117);
    return evolveOnsets(ticks(96,117));
  };
  auto dry=play();REQUIRE(dry.size()==16);
  g.mode=PatternGroove::Swing8;
  auto eighths=play();REQUIRE(eighths.size()==16);
  g.mode=PatternGroove::Swing16;
  auto sixteenths=play();REQUIRE(sixteenths.size()==16);
  for (int i=0;i<16;++i) {
    CHECK(eighths[i]-dry[i]==(i%4>=2 ? 500:0));
    CHECK(sixteenths[i]-dry[i]==(i%2 ? 250:0));
  }
  g.bypass=true;CHECK(play()==dry);
  edit.hearDraft();CHECK(play()==sixteenths);
  REQUIRE(edit.apply(ph.rows,16));REQUIRE(chipnomadQueueProjectRefresh(s.get()));ticks(96);
  CHECK(evolveOnsets(ticks(96))==sixteenths);
  const char* file="build/tests/pattern49.cct";
  REQUIRE(projectSave(&p,file)==0);
  EvolveRig loaded;
  REQUIRE(projectLoad(&loaded.p,file)==0);std::remove(file);
  for(int i=0;i<16;++i) {
    const auto& row=loaded.p.phrases[0].rows[i];
    CHECK(row.swing==(i%2 ? 59:0));CHECK(row.volume==(i%4 ? 50:100));
    CHECK(row.timing==0);CHECK(row.dynamics.micros==0);
  }
}

TEST_CASE_FIXTURE(EvolveRig,"Pattern Human varies individual attacks over live swing and roundtrips the same draft") {
  using namespace touch;
  auto& ph=p.phrases[0];p.instruments[0].chip.sample.frameCount=32;
  Batch b;b.op=BatchOp::suggest;b.range(0,15);
  auto& edit=b.suggestion;
  edit.begin(p,ph,b.mask,0,0,true);edit.style=edit.Euclidean;edit.hits=8;
  edit.accent.scan(p,0,0,0,0);edit.accent.mode=PatternAccent::Beat;
  edit.groove.scan(p,ph,0);edit.groove.status=edit.clockStatus(p,nullptr);
  edit.groove.mode=PatternGroove::Swing8;
  edit.rebuild();begin();ticks(96);
  auto play=[&]() {
    edit.checkTails();
    RhythmPreview draft(p,0,0,b,false);
    REQUIRE(chipnomadQueueRhythmPreview(s.get(),0,draft.phrase,draft.groove));
    ticks(96,117);
    return evolveOnsets(ticks(96,117));
  };
  const auto base=play();REQUIRE(base.size()==8);
  edit.human.open(true);
  const auto take=play();REQUIRE(take.size()==8);
  for(int i=0;i<8;++i) {
    const double frames=i%2 ? edit.human.micros(2*i)*.008:0.;
    CHECK(std::abs((take[i]-base[i])-frames)<=2);
  }
  edit.human.bypass=true;CHECK(play()==base);
  edit.hearDraft();CHECK(play()==take);
  REQUIRE(edit.apply(ph.rows,16));
  REQUIRE(chipnomadQueueProjectRefresh(s.get()));ticks(96);CHECK(evolveOnsets(ticks(96))==take);
  const char* file="build/tests/pattern50.cct";
  REQUIRE(projectSave(&p,file)==0);
  EvolveRig loaded;
  REQUIRE(projectLoad(&loaded.p,file)==0);std::remove(file);
  for(int i=0;i<16;i+=2) {
    const auto& row=loaded.p.phrases[0].rows[i];
    CHECK(row.volume==ph.rows[i].volume);CHECK(row.swing==(i%4 ? 159:0));
    CHECK(row.dynamics.micros==(i%4 ? edit.human.micros(i):0));
    CHECK(row.dynamics.wideTiming==bool(i%4));
  }
}

TEST_CASE("Step Editor Beat attacks scale with tempo even with two sends") {
  using S=touch::StepEditor;
  for (const int rate:{32,64}) for (const int sign:{-1,1}) for (const int block:{117,250}) {
    EvolveRig rig;
    auto& p=rig.p;
    p.tickRate=rate;
    p.reverbReturn=p.delayReturn=0; // isolate the dry onset
    p.instruments[0].chip.sample.frameCount=32;
    rig.hit(0,6,false);
    S ed;
    ed.begin(p,0,0,1,StepMask::single(6),0,false);
    ed.choose(S::Beats);
    ed.set(p,S::Timing,sign*S::beat/8);
    ed.set(p,S::Reverb,68);
    ed.set(p,S::Delay,35);
    p.phrases[0]=ed.draft;
    rig.begin();
    const auto hits=evolveOnsets(rig.ticks(rate==32 ? 48:24,block));
    REQUIRE(hits.size()==1);
    CHECK(hits.front()==(36+sign*3)*8000/rate);
    auto& note=rig.s->playbackState.tracks[0].note;
    CHECK(note.fx[fxRSN].isOn);
    CHECK(note.fx[fxDSN].isOn);
    CHECK(note.fx[fxRSN].fxValue*100/255==68);
    CHECK(note.fx[fxDSN].fxValue*100/255==35);
  }
}

TEST_CASE_FIXTURE(EvolveRig,"Step Editor Beat CCT validates relative timing and leaves old absolute hits alone") {
  using S=touch::StepEditor;
  for (int i:{1,3,5}) hit(0,i,false);
  auto& ph=p.phrases[0];
  auto& old=ph.rows[1].dynamics;
  old.wideTiming=1; old.micros=-12345;
  S ed;
  ed.begin(p,0,0,1,StepMask::single(3),0,false);
  ed.choose(S::Beats);
  ed.set(p,S::Timing,-S::beat/128);
  ed.set(p,S::Reverb,81);
  ed.set(p,S::Delay,0);
  ed.select(p,StepMask::single(5),0);
  ed.set(p,S::Timing,S::beat);
  ph=ed.draft;
  const char* path="build/tests/stepBeat51.cct";
  auto save=[&]() {
    REQUIRE(projectSave(&p,path)==0);
    std::ifstream in(path,std::ios::binary);
    return std::string(std::istreambuf_iterator<char>(in),{});
  };
  auto text=save();
  REQUIRE(text.find("Module 46.0")!=std::string::npos);
  EvolveRig other;
  REQUIRE(projectLoad(&other.p,path)==0);
  auto& rows=other.p.phrases[0].rows;
  CHECK(S::offset(rows[1],64)==-12345);
  CHECK(S::offset(rows[3],32)==-5859);
  CHECK(S::offset(rows[3],64)==-2930);
  CHECK(S::offset(rows[5],64)==375000);
  CHECK(S::slot(rows[3],S::Reverb)==0);
  CHECK(S::slot(rows[3],S::Delay)==1);
  CHECK(rows[3].fx[0].value*100/255==81);
  CHECK(rows[3].fx[1].value==0);
  // Feed plain project text to the parser, not an archive with a bad CRC.
  const auto start=text.find("# ChooChooTracker Module");
  const auto end=text.find("PK\x03\x04",start);
  REQUIRE(start!=std::string::npos);
  REQUIRE(end!=std::string::npos);
  text=text.substr(start,end-start);
  auto bad=text;
  REQUIRE(bad.find("hit=2000000")!=std::string::npos);
  bad.replace(bad.find("hit=2000000"),11,"hit=2000001");
  std::ofstream(path,std::ios::binary)<<bad;
  CHECK(projectLoad(&other.p,path)!=0);
  CHECK(std::string(projectFileError)=="Invalid phrase data");
  CHECK(S::offset(rows[5],64)==375000);
  bad=text; bad.replace(bad.find("46.0"),4,"45.0");
  std::ofstream(path,std::ios::binary)<<bad;
  CHECK(projectLoad(&other.p,path)!=0);
  ph.rows[3].dynamics={}; ph.rows[5].dynamics={};
  CHECK(save().find("Module 33.0")!=std::string::npos);
  CHECK(projectLoad(&other.p,path)==0);
  std::remove(path);
}

TEST_CASE_FIXTURE(EvolveRig,"Step Editor sends respect chops and never partly fill a selection") {
  using S=touch::StepEditor;
  sampleSliceInitEven(&p.instruments[0].chip.sample,sliceModeEqual,128);
  hit(0,1,false); hit(0,3,false);
  auto& rows=p.phrases[0].rows;
  rows[1].fx[0]={fxSLI,127};
  rows[1].fx[1]={fxDSN,37};
  rows[1].fx[2]={fxRSN,180};
  p.trackDelaySend[0]=44;
  S ed; ed.begin(p,0,0,0,10,0,true);
  REQUIRE(ed.fine);
  CHECK(ed.mixed(S::Delay,32));
  ed.set(p,S::Delay,14);
  CHECK(ed.draft.rows[1].fx[1].value==37);
  ed.set(p,S::Reverb,100);
  CHECK(ed.draft.rows[1].fx[0].command==fxSLI);
  CHECK(ed.draft.rows[1].fx[0].value==127);
  CHECK(ed.draft.rows[1].fx[2].value==255);
  for (int i=0;i<=100;++i) {
    ed.set(p,S::Delay,i);
    CHECK(ed.value(S::Delay,32)==i);
  }
  ed.inherit(S::Delay);
  CHECK(ed.value(S::Delay,32)==44);
  CHECK(S::slot(ed.draft.rows[1],S::Delay)==-1);
  rows[1].fx[1]={fxVOL,42};
  ed.begin(p,0,0,0,10,0,true);
  REQUIRE(ed.full(S::Delay));
  ed.set(p,S::Delay,63);
  CHECK_FALSE(ed.changed(p));
  CHECK(S::slot(ed.draft.rows[3],S::Delay)==-1);
  CHECK(ed.draft.rows[1].fx[1].value==42);
}

TEST_CASE_FIXTURE(EvolveRig,"Step Editor held send changes on preview and returns on Cancel") {
  using S=touch::StepEditor;
  hit(0,0,false);
  begin(); ticks(1);
  auto& fx=s->playbackState.tracks[0].note.fx[fxRSN];
  CHECK_FALSE(fx.isOn);
  S ed; ed.begin(p,0,0,0,1,0,false);
  ed.set(p,S::Reverb,95);
  REQUIRE(chipnomadQueueRhythmPreview(s.get(),0,ed.draft,p.grooveSettings));
  ticks(1);
  CHECK(fx.isOn);
  CHECK(fx.fxValue*100/255==95);
  REQUIRE(chipnomadQueueProjectRefresh(s.get()));
  ticks(1);
  CHECK_FALSE(fx.isOn);
}
