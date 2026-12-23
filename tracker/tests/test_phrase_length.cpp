#include "touch_arrangement.h"
#include "doctest.h"
#include "audio_recorder.h"
#include "playback_internal.h"
#include "project_utils.h"
#include "synth/sample_voice.h"
#include "export/export.h"
#include "playback_blend.h"
#include "swing_ticks.h"
#include <memory>
#include <vector>
#include <cmath>
#include <cstring>
#include <cstdio>
#include <cstdlib>
#include <algorithm>

namespace {
using State = std::unique_ptr<ChipNomadState,decltype(&chipnomadDestroy)>;
constexpr int lens[]={16,15,64,7};
State setup(){

  State s(chipnomadCreate(),chipnomadDestroy);
  projectInitTouchSong(&s->project);
  for(auto& row:s->project.song)for(auto& cell:row)cell=EMPTY_VALUE_16;
  for(auto& c:s->project.chains)chainClear(&c);
  for(auto& f:s->project.phrases)phraseClear(&f);
  return s;
}
void arrange(Project& p,int t,int length) {
  p.song[0][t]=t;
  p.chains[t].rows[0].phrase=t;
  p.phrases[t].length=length;
}
void clock(const int* lengths,int n,int steps){
  auto s=setup();
  auto& p=s->project;
  for(int i=0;i<n;++i)arrange(p,i,lengths[i]);
  chipnomadInitChips(s.get(),44100,nullptr);
  auto& ps=s->playbackState;
  playbackStartSong(&ps,0,0,1);
  int marks[8]{},starts[8]{},common=0;
  for(int tick=0;tick<=steps*6;++tick) {
    playbackNextFrame(s.get());
    bool together=true;
    for(int t=0;t<n;++t){
      const auto& tr=ps.tracks[t];
      int step=tr.chainRow*16+tr.phraseRow;
      if(step!=tick/6%lengths[t] || tr.mode!=PlaybackMode::song) {
        CAPTURE(tick); CAPTURE(t); CAPTURE(step); REQUIRE(false);
      }
      if(tick>0 && (ps.phraseBoundaryMask&(1<<t)))++marks[t];
      if(tick>0 && tick%6==0 && step==0)++starts[t];
      together &= step==0;
    }
    if(together && tick && tick%6==0 && !common)common=tick/6;
  }
  for(int t=0;t<n;++t){
    CHECK(starts[t]==steps/lengths[t]);
    CHECK(marks[t]==starts[t]);
  }
  if(steps==6720)CHECK(common==6720);
}
TEST_CASE("Phrase length clock"){
 CHECK(blendPhraseKey(0,0,0,0,16)!=blendPhraseKey(0,0,0,1,0));
 clock(lens,4,6720);

 const int edge[]={1,2,3,17,31,65,127,128};
 clock(edge,8,513);

}
void sample(Project& p,int rate){
 auto& inst=p.instruments[0];
 getInstrumentFunctions(InstrumentType::Sample).init(&inst);
 inst.volume=200;
 auto& a=inst.chip.sample;
 a.pitch=0;a.speedPercent=100;a.start=0;a.end=255;a.attack=a.decay=a.release=0;a.sustain=255;
 a.channels=1;a.sampleRate=rate;a.frameCount=rate/100;
 a.data=(int16_t*)std::malloc(a.frameCount*2);
 REQUIRE(a.data);
 for(unsigned i=0;i<a.frameCount;++i)a.data[i]=int16_t(4000*std::sin(6.28318530718*500*i/rate));
 p.trackVolume[0]=100;
}
void hit(Project& p,int i,int timing=0){
 auto& r=p.phrases[0].rows[i];
 r.note=48;r.instrument=0;r.volume=100;r.timing=timing;
}
TEST_CASE("Phrase length exported WAV"){
 for(int rate:{44100,48000})for(int count:{7,15,16,64,127,128}){
   auto state=setup();auto& p=state->project;
   arrange(p,0,count);sample(p,rate);hit(p,0);hit(p,count-1);
   ExporterWAV out("build/tests/phrase-length.wav",&p,0,rate,16,1.f);
   int limit=0;
   while(out.next()!=-1)REQUIRE(++limit<30);
   REQUIRE(out.finish()==0);
   InstrumentSample wav{};char err[128]{};
   REQUIRE(sampleLoadWav16("build/tests/phrase-length.wav",&wav,err,sizeof(err))==0);
   std::remove("build/tests/phrase-length.wav");
   std::unique_ptr<int16_t,decltype(&std::free)> pcm(wav.data,std::free);
   std::vector<int> onsets;
   for(unsigned j=0;j<wav.frameCount;j++)if(std::abs(int(pcm.get()[2*j]))>40){
     if(onsets.empty() || int(j)>onsets.back()+rate/30) onsets.push_back(j);
   }
   CAPTURE(count); CAPTURE(rate);
   CHECK(std::abs(double(wav.frameCount)-count*rate*6./32)<rate*.01);
   REQUIRE(onsets.size()==2);
   CHECK(std::abs(double(onsets.back()-onsets.front())-(count-1)*rate*6./32)<=1);
 }
}
TEST_CASE("Phrase length microtiming"){
 auto s=setup();auto& p=s->project;
 arrange(p,0,15);sample(p,48000);hit(p,0,-3);
 chipnomadInitChips(s.get(),48000,nullptr);
 REQUIRE(chipnomadQueuePlaybackStartSong(s.get(),0,0,1));
 float pcm[256];
 std::vector<int> hits;
 for(int pos=0;pos<280000;pos+=128){
   REQUIRE(chipnomadRender(s.get(),pcm,128)==128);
   for(int i=0;i<128;i++)if(std::abs(pcm[i*2])>.00125 && (hits.empty() || pos+i-hits.back()>1600)) hits.push_back(pos+i);
 }
 REQUIRE(hits.size()==3);
 CHECK(std::abs(hits[1]-hits[0]-130500)<=1);
 CHECK(std::abs(hits[2]-hits[1]-135000)<=1);
}
}
namespace {
TEST_CASE("Phrase length odd swing"){
 auto s=setup();auto& p=s->project;
 arrange(p,0,7);sample(p,48000);
 p.grooveSettings.global=67;
 for(int k=0;k<7;++k)hit(p,k,0);
 chipnomadInitChips(s.get(),48000,nullptr);
 REQUIRE(chipnomadQueuePlaybackStartSong(s.get(),0,0,1));
 float pcm[256];
 std::vector<int> hits;
 for(int pos=0;pos<125000;pos+=128){
   REQUIRE(chipnomadRender(s.get(),pcm,128)==128);
   for(int i=0;i<128;i++)if(std::abs(pcm[i*2])>.00125 && (hits.empty() || pos+i-hits.back()>1600)) hits.push_back(pos+i);
 }
 REQUIRE(hits.size()==14);
 for(int i=0;i<14;i++){
   double delta=(hits[i]-hits[0]-9000*i)/1500.;
   CHECK(std::abs(delta-swingTicks(67,i,6))<.001);
 }
}
TEST_CASE("Phrase length all lengths"){
 for(int base=1;base<129;base+=8) {
   int x[8];for(int idx=0;idx<8;idx++)x[idx]=base+idx;
   clock(x,8,2*(base+7)+1);
 }
}
TEST_CASE("Phrase length rest suggestion"){
 auto s=setup();auto& p=s->project;
 arrange(p,0,64);
 auto count=touch::Arrangement::restSuggestion(p,0);
 CHECK(count==4);
 ExportSelection sel{};sel.trackMask=1;sel.level=0;
 CHECK(exportSelectionLengthRows(&p,sel)==64);
 p.phrases[0].length=15;
 p.chains[0].rows[1].phrase=8;
 p.phrases[8].length=7;
 CHECK(touch::Arrangement::restSteps(p,0)==22);
 CHECK(exportSelectionLengthRows(&p,sel)==22);
 sel.level=1;sel.startChainRow=1;sel.endChainRow=1;
 CHECK(exportSelectionLengthRows(&p,sel)==7);
 p.phrases[8].rows[1].fx[0]={fxHOP,0};
 CHECK(touch::Arrangement::restSteps(p,0)==0);
}
}
#include "touch_length.h"
#include "touch_batch.h"
#include <fstream>
TEST_CASE("Phrase length persists blank and populated phrases and rejects invalid lengths") {
  auto s=setup();
  Project& p=s->project;
  const char* file="build/tests/phrase-length.cct";
  auto loadText=[&]() { std::ifstream in(file); return std::string(std::istreambuf_iterator<char>(in),{}); };
  REQUIRE(projectSave(&p,file)==0);
  CHECK(loadText().find("Module 13.0")!=std::string::npos);
  for (int i=0;i<128;i++) p.phrases[i].length=i+1;
  p.phrases[127].rows[127].note=48;
  p.phrases[127].rows[127].timing=-3;
  p.phrases[127].rows[127].swing=62;
  p.phrases[127].rows[127].noteEQ.hz[1]=1000;
  p.phrases[127].rows[127].fx[2]={fxPAN,77};
  REQUIRE(projectSave(&p,file)==0);
  auto data=loadText();
  REQUIRE(data.find("Module 14.0")!=std::string::npos);
  auto other=setup();
  REQUIRE(projectLoad(&other->project,file)==0);
  for (int i=0;i<128;i++) CHECK(other->project.phrases[i].steps()==i+1);
  auto& r=other->project.phrases[127].rows[127];
  CHECK(r.note==48);CHECK(r.timing==-3);CHECK(r.swing==62);
  CHECK(r.noteEQ.hz[1]==1000);CHECK(r.fx[2].value==77);
  auto pos=data.find("length=128");
  REQUIRE(pos!=std::string::npos);
  for (auto value:{"000","129","-10","9999"}) {
    auto broken=data;
    broken.replace(pos+7,3,value);
    std::ofstream(file)<<broken;
    CHECK(projectLoad(&other->project,file)!=0);
  }
  std::remove(file);
}
TEST_CASE("Phrase length editing repeats precisely and protects selected steps and FX") {
  Phrase ph;phraseClear(&ph);
  ph.rows[0].note=48; ph.rows[1].fx[1]={fxPAN,80};
  touch::LengthEdit d{16,128};d.repeat=true;
  REQUIRE(d.apply(ph));
  CHECK(ph.rows[112].note==48);
  CHECK(ph.rows[113].fx[1].value==80);
  touch::Batch b;
  b.range(16,127);
  CHECK(b.count()==112);
  b.op=touch::BatchOp::fill;b.interval=1;b.note=57;
  b.apply(ph.rows,120,ph.steps());
  CHECK(ph.rows[127].note==57); CHECK(ph.rows[0].note==48);
  b.op=touch::BatchOp::timing;b.delta=-2;
  b.apply(ph.rows,120,ph.steps());
  CHECK(ph.rows[127].timing==-2); CHECK(ph.rows[0].timing==0);
  b.op=touch::BatchOp::eq;instrumentEQDefaults(&b.eq);b.eq.bands[0].gain=5;
  b.apply(ph.rows,120,ph.steps());
  CHECK(ph.rows[64].noteEQ.gain[0]==5);
  CHECK(ph.rows[0].noteEQ.gain[0]==0);
  b.op=touch::BatchOp::humanize; b.jitter=3;b.velocity=20;
  Phrase copy=ph;
  b.apply(ph.rows,120,ph.steps()); b.apply(copy.rows,120,copy.steps());
  CHECK(!std::memcmp(&copy,&ph,sizeof(ph)));
  d={128,7}; CHECK_FALSE(d.apply(ph)); CHECK(ph.steps()==128);
  d.confirm=true;REQUIRE(d.apply(ph));
  CHECK(ph.rows[127].note==EMPTY_VALUE_8);
  d={7,64};REQUIRE(d.apply(ph)); CHECK(ph.rows[16].note==EMPTY_VALUE_8);
}

TEST_CASE("Phrase length Song advances independently across mixed chains and song rows") {
  auto s=setup();
  auto& p=s->project;
  arrange(p,0,15);
  arrange(p,1,16);
  p.chains[0].rows[1].phrase=2;
  p.phrases[2].length=7;
  p.song[1][0]=3;
  p.chains[3].rows[0].phrase=3;
  p.phrases[3].length=64;
  chipnomadInitChips(s.get(),48000,nullptr);
  auto& ps=s->playbackState;
  playbackStartSong(&ps,0,0,1);
  for (int tick=0;tick<=172*6;++tick) {
    playbackNextFrame(s.get());
    if (tick%6) continue;
    int step=(tick/6)%86;
    auto& t=ps.tracks[0];
    CHECK(t.songRow==int(step>=22));
    CHECK(t.chainRow==int(step>=15 && step<22));
    CHECK(t.phraseRow==(step<15 ? step:step<22 ? step-15:step-22));
    CHECK(ps.tracks[1].phraseRow==(tick/6)%16);
  }
}

TEST_CASE("Phrase length live shortening keeps the clock running on other tracks") {
  auto s=setup();
  auto& p=s->project;
  arrange(p,0,64);
  arrange(p,1,16);
  sample(p,48000);
  hit(p,0);
  hit(p,45);
  chipnomadInitChips(s.get(),48000,nullptr);
  REQUIRE(chipnomadQueuePlaybackStartSong(s.get(),0,0,1));
  float pcm[256];
  auto& tr=s->playbackState.tracks;
  for (int i=0;i<1500;i++) REQUIRE(chipnomadRender(s.get(),pcm,128)==128);
  REQUIRE(tr[0].phraseRow>16);
  touch::LengthEdit edit{64,7};
  edit.confirm=true;
  REQUIRE(edit.apply(p.phrases[0]));
  REQUIRE(chipnomadQueueProjectRefresh(s.get()));
  for (int i=0;i<120;i++) REQUIRE(chipnomadRender(s.get(),pcm,128)==128);
  REQUIRE(s->audioProject.phrases[0].steps()==7);
  CHECK(s->audioProject.phrases[0].rows[45].note==EMPTY_VALUE_8);
  CHECK(tr[0].mode==PlaybackMode::song);
  CHECK(tr[0].phraseRow<7);
  CHECK(tr[1].phraseRow==(1620*128/9000)%16);
  REQUIRE((touch::LengthEdit{7,128}.apply(p.phrases[0])));
  hit(p,127);
  REQUIRE(chipnomadQueueProjectRefresh(s.get()));
  for (int i=0;i<120;i++) REQUIRE(chipnomadRender(s.get(),pcm,128)==128);
  CHECK(s->audioProject.phrases[0].rows[127].note==48);
  CHECK(tr[1].phraseRow==(1740*128/9000)%16);
}
