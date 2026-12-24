#include "doctest.h"
#include "chipnomad_lib.h"
#include "project_utils.h"
#include "phrase_evolve.h"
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
  CHECK(evolveMultiplier(e,0,100,1)<1);
  CHECK(evolveMultiplier(e,15,100,1)==doctest::Approx(1.27));
  CHECK(evolveMultiplier(e,0,1,1)==1);
  CHECK(evolveMultiplier(e,1,100,1)==1);
  CHECK(evolveMultiplier(e,0,EMPTY_VALUE_16,1)==1);
  CHECK(evolveMultiplier(e,0,0,1)==1);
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
  CHECK(gain()>=.69f);
  CHECK(gain()<.85f);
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
