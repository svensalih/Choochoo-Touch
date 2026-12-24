#include "touch_arrangement.h"
#include "touch_note.h"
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

#include "export/export_midi.h"
#include "midi/smf_file.h"

TEST_CASE("Loop engine maps source steps without shortening the arrangement") {
  Phrase ph{};
  phraseClear(&ph);
  ph.length=128;
  for (int period=1;period<=128;++period) {
    ph.cycle=period;
    ph.continueCycle=true;
    CyclePhase phase{};
    for (int step=0;step<4*128;++step) {
      if (step && step%128==0) phase=ph.nextPhase(phase);
      REQUIRE(ph.sourceStep(step%128,phase)==step%period);
    }
    ph.continueCycle=false;
    CHECK(ph.sourceStep(0,phase)==0);
    CHECK(ph.nextPhase(phase).period==0);
  }
  ph.cycle=5;
  ph.continueCycle=true;
  CHECK(ph.sourceStep(0,{7,3})==0);
  CHECK(ph.sourceStep(0,{5,3})==3);
  ph.cycle=0;
  CHECK(ph.sourceStep(90,{5,3})==90);
  CHECK(ph.nextPhase({5,3}).period==0);
}

TEST_CASE("Loop engine five against sixteen follows Chain and Song with independent clocks") {
  for (bool carry:{false,true}) {
    auto s=setup();
    auto& p=s->project;
    arrange(p,0,16);
    arrange(p,1,16);
    sample(p,48000);
    auto& ph=p.phrases[0];
    ph.cycle=5;
    ph.continueCycle=carry;
    for (int i=0;i<5;++i) {
      hit(p,i);
      ph.rows[i].note+=i;
    }
    p.chains[0].rows[1].phrase=0;
    p.song[1][0]=2;
    p.chains[2].rows[0].phrase=2;
    p.phrases[2]=ph;
    chipnomadInitChips(s.get(),48000,nullptr);
    auto& ps=s->playbackState;
    playbackStartSong(&ps,0,0,1);
    for (int tick=0;tick<=81*6;++tick) {
      playbackNextFrame(s.get());
      if (tick%6) continue;
      const int i=tick/6, source=(carry ? i:i%16)%5;
      const auto& t=ps.tracks[0];
      CAPTURE(i); CAPTURE(carry);
      CHECK(t.phraseRow==i%16);
      CHECK(t.chainRow==int(i%48>=16 && i%48<32));
      CHECK(t.songRow==int(i%48>=32));
      CHECK(t.liveStep==source);
      CHECK(t.note.pitchBase==48+source);
      CHECK(ps.tracks[1].phraseRow==i%16);
    }
    playbackStop(&ps);
    playbackStartSong(&ps,0,0,1);
    playbackNextFrame(s.get());
    CHECK(ps.tracks[0].liveStep==0);
  }
}

TEST_CASE("Loop engine WAV and MIDI repeat audible source rows without exporting the hidden tail") {
  for (bool carry:{false,true}) {
    auto s=setup();
    auto& p=s->project;
    arrange(p,0,16);
    auto& ph=p.phrases[0];
    ph.cycle=5;
    ph.continueCycle=carry;
    p.chains[0].rows[1].phrase=0;
    hit(p,0);
    hit(p,13);
    const std::vector<int> expected=carry ? std::vector<int>{0,5,10,15,20,25,30}
                                          : std::vector<int>{0,5,10,15,16,21,26,31};
    const char* mid="build/tests/cycle.mid";
    REQUIRE(projectExportMidi(&p,mid)==0);
    SmfReadResult events;
    REQUIRE(smfReadFile(mid,&events)==0);
    std::remove(mid);
    std::vector<int> notes;
    for (int i=0;i<events.channels[0].count;++i) {
      const auto& event=events.channels[0].events[i];
      if (event.type==SmfEventType::noteOn) notes.push_back(event.absoluteTick/120);
    }
    smfFreeReadResult(&events);
    CHECK(notes==expected);
    const int rate=carry ? 48000:44100;
    sample(p,rate);
    const char* wavFile="build/tests/cycle.wav";
    ExporterWAV out(wavFile,&p,0,rate,16,1.f);
    int limit=0;
    while (out.next()!=-1) REQUIRE(++limit<30);
    REQUIRE(out.finish()==0);
    InstrumentSample wav{};
    char error[128]{};
    REQUIRE(sampleLoadWav16(wavFile,&wav,error,sizeof(error))==0);
    std::remove(wavFile);
    std::unique_ptr<int16_t,decltype(&std::free)> pcm(wav.data,std::free);
    std::vector<int> onsets;
    for (unsigned j=0;j<wav.frameCount;++j)
      if (std::abs(int(pcm.get()[2*j]))>40 && (onsets.empty() || int(j)>onsets.back()+rate/30))
        onsets.push_back(j);
    REQUIRE(onsets.size()==expected.size());
    CHECK(std::abs(double(wav.frameCount)-32*rate*6./32)<rate*.01);
    for (size_t j=0;j<onsets.size();++j)
      CHECK(std::abs(onsets[j]-onsets.front()-expected[j]*rate*6./32)<=1);
  }
}

TEST_CASE("Loop engine early notes and global swing follow the correct clocks") {
  for (bool swing:{false,true}) {
    auto s=setup();
    auto& p=s->project;
    arrange(p,0,16);
    sample(p,48000);
    p.phrases[0].cycle=5;
    p.phrases[0].continueCycle=true;
    if (swing) p.grooveSettings.global=67;
    hit(p,1,swing ? 0:-2);
    chipnomadInitChips(s.get(),48000,nullptr);
    REQUIRE(chipnomadQueuePlaybackStartSong(s.get(),0,0,1));
    float pcm[256];
    std::vector<int> hits;
    for (int pos=0;pos<240000;pos+=128) {
      REQUIRE(chipnomadRender(s.get(),pcm,128)==128);
      for (int i=0;i<128;++i)
        if (std::abs(pcm[i*2])>.00125 && (hits.empty() || pos+i-hits.back()>1600))
          hits.push_back(pos+i);
    }
    CAPTURE(swing);
    REQUIRE(hits.size()==6);
    for (int i=0;i<6;++i) {
      int row=1+i*5;
      int offset=swing ? swingTicks(67,row,6):-2;
      CHECK(std::abs(hits[i]-row*9000-offset*1500)<128);
    }
  }
}

TEST_CASE("Loop engine CCT 15 roundtrip validates cycle and leaves source rows intact") {
  auto s=setup();
  Project& p=s->project;
  auto& ph=p.phrases[0];
  hit(p,15);
  touch::LengthEdit d{16,16,0};
  d.openCycle(ph);
  d.value=17;
  CHECK_FALSE(d.apply(ph));
  d.value=5;
  REQUIRE(d.apply(ph));
  CHECK(ph.continueCycle);
  CHECK(ph.steps()==16);
  p.phrases[1].cycle=7;
  CHECK_FALSE(phraseIsEmpty(&p,1));
  const char* path="build/tests/loops.cct";
  REQUIRE(projectSave(&p,path)==0);
  auto other=setup();
  REQUIRE(projectLoad(&other->project,path)==0);
  auto& copy=other->project.phrases[0];
  CHECK(copy.cycle==5);
  CHECK(copy.continueCycle);
  CHECK(copy.rows[15].note==48);
  CHECK(other->project.phrases[1].cycle==7);
  CHECK_FALSE(other->project.phrases[1].continueCycle);
  std::ifstream in(path);
  const std::string data(std::istreambuf_iterator<char>(in),{});
  in.close();
  REQUIRE(data.find("Module 15.0")!=std::string::npos);
  const std::string field="cycle=5 continue=1";
  auto pos=data.find(field);
  REQUIRE(pos!=std::string::npos);
  for (auto value:{"cycle=17 continue=1","cycle=0 continue=1","cycle=5 continue=2","cycle=-1 continue=0"}) {
    auto bad=data;
    bad.replace(pos,field.size(),value);
    std::ofstream(path)<<bad;
    CHECK(projectLoad(&other->project,path)!=0);
  }
  d.value=0;
  REQUIRE(d.apply(ph));
  CHECK(ph.rows[15].note==48);
  CHECK_FALSE(ph.continueCycle);
  touch::LengthEdit shorter{16,4};
  CHECK_FALSE(shorter.apply(p.phrases[1]));
  shorter.confirm=true;
  REQUIRE(shorter.apply(p.phrases[1]));
  CHECK(p.phrases[1].cycle==0);
  std::remove(path);
}

TEST_CASE("Loop engine limits zero-time jumps on one track and retains valid HOP targets") {
  for (int target:{2,5}) {
    auto s=setup();
    auto& p=s->project;
    arrange(p,0,16);
    arrange(p,1,16);
    sample(p,48000);
    hit(p,2);
    p.phrases[0].cycle=5;
    p.phrases[0].rows[0].fx[0]={fxHOP,uint8_t(target)};
    chipnomadInitChips(s.get(),48000,nullptr);
    auto& ps=s->playbackState;
    playbackStartSong(&ps,0,0,1);
    playbackNextFrame(s.get());
    if (target==2) CHECK(ps.tracks[0].liveStep==2);
    else CHECK(ps.tracks[0].mode==PlaybackMode::stopped);
    for (int i=0;i<6;++i) playbackNextFrame(s.get());
    CHECK(ps.tracks[1].phraseRow==1);
  }
}

TEST_CASE("Loop engine early lookahead uses live audio snapshot across a wrap") {
  auto s=setup();
  auto& p=s->project;
  arrange(p,0,16);
  sample(p,48000);
  hit(p,1);
  chipnomadInitChips(s.get(),48000,nullptr);
  auto& ps=s->playbackState;
  REQUIRE(ps.p!=&p);
  auto& live=ps.p->phrases[0];
  live.cycle=5;
  live.continueCycle=true;
  live.rows[1].timing=-2;
  playbackStartSong(&ps,0,0,1);
  for (int tick=0;tick<=98;++tick) {
    playbackNextFrame(s.get());
    auto& t=ps.tracks[0];
    CHECK(bool(t.note.noteTriggered)==(tick%30==4));
    t.note.noteTriggered=0;
  }
}

TEST_CASE("Phrase length presents the 4/4 grid without rounding or changing steps") {
  char label[32];
  const char* presets[]={"1 Beat","2 Beats","1 Bar","2 Bars","4 Bars","8 Bars"};
  for (int i=0;i<6;++i) {
    const int steps=touch::lengthPreset(8+i/3,i%3);
    CHECK(steps==(4<<i));
    touch::musicalTime(label,steps);
    CHECK(std::string(label)==presets[i]);
  }
  for (int steps=1;steps<=128;++steps) {
    touch::musicalTime(label,steps);
    std::string text(label);
    const auto split=text.find(' ');
    REQUIRE(split!=std::string::npos);
    const bool bars=steps%16==0;
    CHECK(text.substr(split+1)==(bars ? (steps==16 ? "Bar":"Bars") : (steps<=4 ? "Beat":"Beats")));
    CHECK(std::stod(text.substr(0,split))*(bars ? 16:4)==steps);
  }
  touch::musicalTime(label,5);
  CHECK(std::string(label)=="1.25 Beats");
}

TEST_CASE("Drift trajectories are reproducible, bounded, independent and smooth") {
  DriftClock a{},b{},c{};
  bool early=false,late=false,different=false;
  for (int tick=0;tick<800;++tick) {
    int prev=a.shift, expected=a.nextShift;
    for (auto* clock:{&a,&b,&c}) clock->tick({12,1,35},clock==&b,48000,1500);
    REQUIRE(a.shift==c.shift);
    REQUIRE(expected==a.shift);
    REQUIRE(std::abs(a.shift)<=576);
    REQUIRE(std::abs(a.shift-prev)<25);
    early|=a.shift< -50;
    late|=a.shift>50;
    different|=a.shift!=b.shift;
  }
  CHECK(early); CHECK(late); CHECK(different);
  a.tick({},0,48000,1500);
  CHECK(a.random==0); CHECK(a.delay==0);
  a.tick({24,0,0},0,48000,500);
  CHECK(a.shift==0);
  for(int i=0;i<200;++i) {
    a.tick({24,0,0},0,48000,500);
    REQUIRE(std::abs(a.shift)<500);
  }
}

TEST_CASE("Drift positions real attacks to one frame over repeated Cycles") {
  for (int timing:{0,1,-2,2}) {
    auto render=[&](int size,int amount) {
      auto s=setup();
      auto& p=s->project;
      arrange(p,0,16);
      p.chains[0].rows[1].phrase=0;
      sample(p,48000);
      p.phrases[0].cycle=5;
      p.phrases[0].continueCycle=true;
      for (int i=0;i<5;++i) hit(p,i,timing);
      p.grooveSettings.drift[0]={uint8_t(amount),0,35};
      chipnomadInitChips(s.get(),48000,nullptr);
      REQUIRE(chipnomadQueuePlaybackStartSong(s.get(),0,0,1));
      float pcm[514];
      std::vector<int> hits;
      for (int pos=0;pos<40*9000-4000;pos+=size) {
        REQUIRE(chipnomadRender(s.get(),pcm,size)==size);
        for (int i=0;i<size;++i)
          if (std::abs(pcm[i*2])>.00125 && (hits.empty() || pos+i-hits.back()>1600))
            hits.push_back(pos+i);
      }
      return hits;
    };
    CAPTURE(timing);
    const auto fixed=render(128,0), shifted=render(257,12);
    REQUIRE(fixed.size()==40);
    REQUIRE(shifted.size()==fixed.size());
    DriftClock ref{};
    int t=-1;
    for (int i=0;i<40;++i) {
      while (t<std::max(0,i*6+timing)) { ++t; ref.tick({12,0,35},0,48000,1500); }
      CAPTURE(i); CAPTURE(shifted[i]); CAPTURE(fixed[i]); CAPTURE(ref.shift);
      REQUIRE(std::abs(shifted[i]-fixed[i]-ref.shift)<=1);
    }
    if (!timing) CHECK(render(128,12)==shifted);
  }
}

TEST_CASE("Drift CCT 16 stores track settings with Cycle and rejects malformed values") {
  auto s=setup();
  Project& p=s->project;
  p.phrases[0].cycle=5;
  p.grooveSettings.drift[0]={12,1,35};
  p.grooveSettings.drift[7]={24,3,100};
  p.grooveSettings.global=57;
  const char* path="build/tests/drift.cct";
  REQUIRE(projectSave(&p,path)==0);
  auto other=setup();
  REQUIRE(projectLoad(&other->project,path)==0);
  auto& g=other->project.grooveSettings;
  CHECK(g.global==57);
  CHECK(g.drift[0].amount==12);
  CHECK(g.drift[1].amount==0);
  CHECK(g.drift[7].speed==3);
  CHECK(g.drift[7].pull==100);
  CHECK(other->project.phrases[0].cycle==5);
  std::ifstream in(path);
  std::string data(std::istreambuf_iterator<char>(in),{});
  in.close();
  REQUIRE(data.find("Module 16.0")!=std::string::npos);
  const auto pos=data.find("## AMBR drift 0 12");
  REQUIRE(pos!=std::string::npos);
  data.replace(pos+16,2,"25");
  std::ofstream(path)<<data;
  CHECK(projectLoad(&other->project,path)!=0);
  std::remove(path);
}

TEST_CASE("Drift live preview returns to the fixed pulse, never writes the score and stops cleanly") {
  auto s=setup();
  auto& p=s->project;
  arrange(p,0,16);
  sample(p,48000);
  for (int i=0;i<16;++i) hit(p,i);
  chipnomadInitChips(s.get(),48000,nullptr);
  REQUIRE(chipnomadQueuePlaybackStartSong(s.get(),0,0,1));
  float pcm[3000];
  std::vector<int> hits;
  auto g=p.grooveSettings;
  for (int t=0;t<120;++t) {
    if (t==6) {
      g.drift[0]={16,0,0};
      REQUIRE(chipnomadQueueRhythmPreview(s.get(),0,p.phrases[0],g));
    }
    if (t==76) REQUIRE(chipnomadQueueProjectRefresh(s.get()));
    REQUIRE(chipnomadRender(s.get(),pcm,1500)==1500);
    for (int i=0;i<1500;++i) {
      int pos=t*1500+i;
      if (std::abs(pcm[i*2])>.00125 && (hits.empty() || pos-hits.back()>1600)) hits.push_back(pos);
    }
  }
  REQUIRE(hits.size()==20);
  CHECK(std::abs(hits[5]-45000-hits[0])>100);
  CHECK(hits[16]-hits[0]==16*9000);
  CHECK(hits[19]-hits[0]==19*9000);
  CHECK(p.grooveSettings.drift[0].amount==0);
  CHECK(p.phrases[0].rows[2].timing==0);
  chipnomadQueuePlaybackStop(s.get());
  chipnomadRender(s.get(),pcm,1500);
  CHECK(s->playbackState.tracks[0].drift.random==0);
  CHECK(s->playbackState.tracks[0].drift.delay==0);
}

TEST_CASE("Drift WAV and stems agree with real-time Swing at 44.1 kHz") {
  auto s=setup();
  auto& p=s->project;
  arrange(p,0,32);
  p.tickRate=48; // 120 BPM
  p.tracksCount=1;
  p.grooveSettings.global=60;
  sample(p,44100);
  SUBCASE("Legacy") { p.grooveSettings.drift[0]={12,0,35}; }
  SUBCASE("Behind") { p.grooveSettings.drift[0]={500,2,35,DriftSettings::Behind,0,0}; }
  SUBCASE("Ahead") { p.grooveSettings.drift[0]={5,2,35,DriftSettings::Ahead,1,0}; }
  for (int i=0;i<32;++i) hit(p,i);
  chipnomadInitChips(s.get(),44100,nullptr);
  REQUIRE(chipnomadQueuePlaybackStartSong(s.get(),0,0,0));
  std::vector<int> reference;
  float buffer[514];
  for (int pos=0;pos<5*44100;pos+=257) {
    int frames=chipnomadRender(s.get(),buffer,257);
    for (int i=0;i<frames;++i)
      if (std::abs(buffer[2*i])>.00125 && (reference.empty() || pos+i-reference.back()>1400))
        reference.push_back(pos+i);
    if (frames<257) break;
  }
  REQUIRE(reference.size()==32);
  for (bool stems:{false,true}) {
    const char* base=stems ? "build/tests/drift-stem":"build/tests/drift.wav";
    const char* path=stems ? "build/tests/drift-stem-01.wav":base;
    ExporterWAV out(base,&p,0,44100,16,1.f,stems);
    int limit=0;
    while (out.next()!=-1) REQUIRE(++limit<12);
    REQUIRE(out.finish()==0);
    InstrumentSample wav{};
    char error[128]{};
    REQUIRE(sampleLoadWav16(path,&wav,error,sizeof(error))==0);
    std::remove(path);
    std::unique_ptr<int16_t,decltype(&std::free)> pcm(wav.data,std::free);
    std::vector<int> hits;
    for (unsigned j=0;j<wav.frameCount;++j)
      if (std::abs(int(pcm.get()[2*j]))>40 && (hits.empty() || int(j)>hits.back()+1400))
        hits.push_back(j);
    REQUIRE(hits.size()==reference.size());
    for (size_t j=0;j<hits.size();++j) CHECK(std::abs(reference[j]-hits[j])<=1);
  }
}

TEST_CASE("Drift bypass and ineligible rows leave the rendered audio identical") {
  for (bool fx:{false,true}) {
    auto render=[&](DriftSettings d) {
      auto s=setup();
      auto& p=s->project;
      arrange(p,0,16);
      sample(p,48000);
      for (int i=0;i<16;++i) {
        hit(p,i,i%2);
        if (fx) p.phrases[0].rows[i].fx[0]={fxPAN,128};
      }
      p.grooveSettings.drift[0]=d;
      chipnomadInitChips(s.get(),48000,nullptr);
      REQUIRE(chipnomadQueuePlaybackStartSong(s.get(),0,0,1));
      std::vector<float> pcm(16*9000*2);
      REQUIRE(chipnomadRender(s.get(),pcm.data(),16*9000)==16*9000);
      return pcm;
    };
    const auto fixed=render({});
    CHECK((fixed==render({0,2,70})));
    CHECK((fixed==render({24,0,0}))==fx);
  }
}

namespace {
using D = DriftSettings;

// Detect attacks in the actual stereo mix. No scheduler state is used to
// derive the reference times. A 16-step cycle spans two song/chain cells.
std::vector<int> driftAttacks(D d,int rate,int block,int seconds,int timing=0,
                              bool fx=false,int bypassAt=-1) {
  auto s=setup();
  auto& p=s->project;
  p.tickRate=rate;
  arrange(p,0,16);
  p.song[1][0]=0;
  p.phrases[0].cycle=5;
  p.phrases[0].continueCycle=true;
  sample(p,48000);
  for (int i=0;i<5;++i) {
    hit(p,i,timing);
    if (fx) p.phrases[0].rows[i].fx[0]={fxPAN,128};
  }
  p.grooveSettings.drift[0]=d;
  chipnomadInitChips(s.get(),48000,nullptr);
  REQUIRE(chipnomadQueuePlaybackStartSong(s.get(),0,0,1));
  float pcm[3000];
  std::vector<int> ticks;
  for (int pos=0;pos<seconds*48000;pos+=block) {
    if (pos==bypassAt) {
      auto g=p.grooveSettings;
      g.drift[0]={};
      REQUIRE(chipnomadQueueRhythmPreview(s.get(),0,p.phrases[0],g));
    }
    const int n=std::min(block,seconds*48000-pos);
    REQUIRE(chipnomadRender(s.get(),pcm,n)==n);
    for (int i=0;i<n;++i)
      if (std::abs(pcm[i*2])>.00125 && (ticks.empty() || pos+i-ticks.back()>600))
        ticks.push_back(pos+i);
  }
  return ticks;
}

TEST_CASE("Drift directed renders cross rows and chain boundaries in both units") {
  for (int rate:{32,48}) for (int sign:{-1,1}) for (bool beats:{false,true}) {
    const D d{uint16_t(beats ? 5:500),2,0,uint8_t(sign<0 ? D::Ahead:D::Behind),uint8_t(beats),D::Hold};
    const auto ticks=driftAttacks(d,rate,257,8);
    const int gap=6*48000/rate, depth=beats ? 2*gap:24000;
    CAPTURE(sign); CAPTURE(rate); CAPTURE(beats);
    REQUIRE(!ticks.empty());
    size_t i=0;
    for (;;++i) {
      const int want=int(i)*gap+sign*depth*std::min(16,int(i))/16;
      if (want>=8*48000) break;
      CAPTURE(i); CAPTURE(want);
      REQUIRE(i<ticks.size());
      REQUIRE(std::abs(ticks[i]-ticks[0]-want)<=1);
    }
    CHECK(ticks.size()==i);
    if (rate==32) CHECK(ticks==driftAttacks(d,rate,128,8));
  }
}

TEST_CASE("Drift travel limits, reversals and continuous movement through a full bar") {
  D d{8,0,0,D::Behind,1,D::Hold};
  CHECK(d.period(32)==192);
  for (auto limit:{D::Hold,D::Return,D::Bounce,D::Continue}) {
    d.limit=limit;
    DriftClock clock{};
    clock.beginWide(1);
    for (int n=1;n<=576;++n) {
      double prev=clock.offset;
      clock.advance(d,32);
      REQUIRE(std::abs(clock.offset-prev)<=.500001);
      if (n==192) CHECK(clock.offset==doctest::Approx(96));
      if (n==384) CHECK(clock.offset==doctest::Approx(limit==D::Hold ? 96:limit==D::Continue ? 192:0));
    }
    CHECK(clock.offset==doctest::Approx(limit==D::Return ? 0:limit==D::Continue ? 288:96));
  }
  d={8,0,0,D::Ahead,1,D::Continue};
  const auto fast=driftAttacks(d,32,257,8);
  REQUIRE(fast.size()==86);
  for (int i=0;i<86;++i) REQUIRE(std::abs(fast[i]-fast[0]-i*4500)<=1);
  d.direction=D::Behind;
  const auto slow=driftAttacks(d,32,257,8);
  REQUIRE(slow.size()==29);
  for (int i=0;i<29;++i) REQUIRE(std::abs(slow[i]-slow[0]-i*13500)<=1);
  d={125,0,0,D::Pendulum,0,0};
  const auto pend=driftAttacks(d,32,257,6);
  REQUIRE(pend.size()==32);
  for (int i=0;i<32;++i) {
    int pos=i%16;
    int triangle=pos<=4 ? pos:pos<=12 ? 8-pos:pos-16;
    REQUIRE(std::abs(pend[i]-pend[0]-i*9000-triangle*1500)<=1);
  }
}

TEST_CASE("Drift live bypass catches up, Free stays bounded and FX phrases stay straight") {
  for (int dir:{D::Ahead,D::Behind}) {
    D d{400,1,0,uint8_t(dir),0,D::Hold};
    auto hits=driftAttacks(d,32,1500,6,0,false,144000);
    REQUIRE(hits.size()==32);
    CHECK(std::abs(hits[10]-hits[0]-90000)==19200);
    CHECK(hits[31]-hits[0]==31*9000);
    CHECK(driftAttacks(d,32,257,3,0,true)==driftAttacks({},32,257,3,0,true));
  }
  auto random=driftAttacks({500,1,10,D::Free,0,0},32,257,6,2);
  REQUIRE(random.size()>28);
  for (size_t i=0;i<random.size();++i)
    CHECK(std::abs(random[i]-int(i)*9000-3000)<=24010);
}

TEST_CASE("Drift CCT 17 mixed settings round-trip and validate ranges") {
  auto s=setup();
  auto& g=s->project.grooveSettings;
  g.drift[0]={500,6,35,D::Ahead,0,D::Return};
  g.drift[1]={8,4,0,D::Behind,1,D::Continue};
  g.drift[7]={24,2,70};
  const char* path="build/tests/drift17.cct";
  REQUIRE(projectSave(&s->project,path)==0);
  auto other=setup();
  REQUIRE(projectLoad(&other->project,path)==0);
  auto& t=other->project.grooveSettings.drift;
  CHECK(t[0].direction==D::Ahead); CHECK(t[0].amount==500); CHECK(t[0].speed==6);
  CHECK(t[1].beats==1); CHECK(t[1].limit==D::Continue); CHECK(t[1].amount==8);
  CHECK(t[7].pull==70); CHECK(t[7].direction==D::Free);
  std::ifstream in(path);
  const std::string data(std::istreambuf_iterator<char>(in),{});
  in.close();
  REQUIRE(data.find("Module 17.0")!=std::string::npos);
  const std::string line="## AMBR drift 1 8 4 0 2 1 3";
  auto pos=data.find(line);
  REQUIRE(pos!=std::string::npos);
  for (auto invalid:{"9 4 0 2 1 3","501 4 0 2 0 1","1 4 0 4 1 3","1 4 0 0 1 3","1 4 0 2 1 9","1 4 0"}) {
    std::ofstream(path)<<std::string(data).replace(pos,line.size(),std::string("## AMBR drift 1 ")+invalid);
    CHECK(projectLoad(&other->project,path)!=0);
  }
  std::remove(path);
}
}

TEST_CASE("Drift on T2 leaves T1 straight across live tempo changes, stop and restart") {
  auto s=setup();
  auto& p=s->project;
  sample(p,48000);
  for (int t=0;t<3;++t) {
    arrange(p,t,16);
    p.chains[t].rows[0].phrase=0; // one shared phrase, independent clocks
  }
  for (int i=0;i<16;++i) hit(p,i);
  p.grooveSettings.drift[1]={5,1,0,D::Behind,1,D::Hold};
  p.grooveSettings.drift[2]={375,1,0,D::Ahead,0,D::Hold};
  chipnomadInitChips(s.get(),48000,nullptr);
  REQUIRE(chipnomadQueuePlaybackStartSong(s.get(),0,0,1));
  float pcm[3000];
  const auto& tracks=s->playbackState.tracks;
  for (int tick=0;tick<192;++tick) {
    if (tick==96) {
      p.tickRate=48;
      REQUIRE(chipnomadQueueProjectRefresh(s.get()));
    }
    const int frames=tick<96 ? 1500:1000;
    REQUIRE(chipnomadRender(s.get(),pcm,frames)==frames);
    REQUIRE(tracks[0].phraseRow==tick/6%16);
    if (tick==90 || tick==180) {
      CHECK(tracks[1].drift.currentMs==(tick==90 ? 375:250));
      CHECK(tracks[2].drift.currentMs==-375);
      CHECK(tracks[1].phraseRow==(tick/6+14)%16);
      CHECK(tracks[2].phraseRow==(tick/6+(tick==90 ? 2:3))%16);
    }
  }
  chipnomadQueuePlaybackStop(s.get());
  chipnomadRender(s.get(),pcm,1000);
  REQUIRE(chipnomadQueuePlaybackStartSong(s.get(),0,0,1));
  chipnomadRender(s.get(),pcm,1000);
  for (int t=0;t<3;++t) {
    CHECK(tracks[t].drift.currentMs==0);
    CHECK(tracks[t].phraseRow==0);
  }
}

namespace {
// Render the two sides separately, leaving the other track muted but running.
// Unequal phrase lengths and source order must not affect the time reference.
std::vector<int> linkedAttacks(D d,int leader,int percent,bool hearSource,
                               int linkAt=-1,int block=257) {
  auto s=setup();
  auto& p=s->project;
  sample(p,48000);
  const int child=7-leader;
  for (int t:{leader,child}) {
    arrange(p,t,t==leader ? 16:7);
    p.chains[t].rows[1].phrase=t;
    p.trackVolume[t]=100;
    auto& ph=p.phrases[t];
    for (int i=0;i<ph.steps();++i) {
      auto& row=ph.rows[i];
      row.note=48; row.volume=100; row.instrument=0;
    }
  }
  p.grooveSettings.drift[leader]=d;
  auto g=p.grooveSettings;
  g.links[child]={uint8_t(leader+1),int8_t(percent)};
  if (linkAt<0) p.grooveSettings=g;
  chipnomadInitChips(s.get(),48000,nullptr);
  uint8_t enabled[PROJECT_MAX_TRACKS]{};
  enabled[hearSource ? leader:child]=1;
  REQUIRE(chipnomadQueueTrackEnabled(s.get(),enabled));
  REQUIRE(chipnomadQueuePlaybackStartSong(s.get(),0,0,1));
  float pcm[3000];
  std::vector<int> hits;
  for (int pos=0;pos<240000;pos+=block) {
    if (pos==linkAt) REQUIRE(chipnomadQueueRhythmPreview(s.get(),child,p.phrases[child],g));
    int n=std::min(block,240000-pos);
    REQUIRE(chipnomadRender(s.get(),pcm,n)==n);
    for (int i=0;i<n;++i)
      if (std::abs(pcm[i*2])>.00125 && (hits.empty() || pos+i-hits.back()>600))
        hits.push_back(pos+i);
  }
  return hits;
}

TEST_CASE("Drift Link renders scaled and mirrored offsets across T1 and T8 in either order") {
  for (D d:{D{24,0,2}, D{375,1,0,D::Free,0,0}, D{5,1,0,D::Behind,1,D::Bounce},
            D{500,1,0,D::Ahead,0,D::Hold}, D{125,0,0,D::Pendulum,0,0},
            D{5,1,0,D::Ahead,1,D::Continue}}) {
    const int leader=d.direction==D::Ahead || d.amount==24 ? 7:0;
    CAPTURE(d.amount); CAPTURE(d.direction); CAPTURE(leader);
    const auto source=linkedAttacks(d,leader,100,true);
    REQUIRE(source.size()>=24);
    CHECK(source==linkedAttacks(d,leader,100,false,-1,1500));
    bool audible=false;
    for (int amount:{-100,-50,0,50}) {
      CAPTURE(amount);
      auto child=linkedAttacks(d,leader,amount,false,-1,1500);
      REQUIRE(child.size()>=20);
      for (int i=0;i<20;++i) {
        const int offset=source[i]-source[0]-9000*i;
        const int actual=child[i]-child[0]-9000*i;
        audible|=std::abs(offset)>240;
        CAPTURE(i); CAPTURE(offset); CAPTURE(actual);
        REQUIRE(std::abs(actual-amount*.01*offset)<=1.);
      }
    }
    CHECK(audible);
  }
}

TEST_CASE("Drift Link joins the current Free trajectory during playback") {
  for (D d:{D{24,0,5},D{250,1,10}}) {
    auto fixed=linkedAttacks(d,7,100,true);
    auto attached=linkedAttacks(d,7,100,false,72000,1500);
    REQUIRE(fixed.size()==attached.size());
    REQUIRE(fixed.size()>20);
    for (int i=0;i<8;++i) CHECK(attached[i]-attached[0]==9000*i);
    for (size_t i=16;i<attached.size();++i) CHECK(attached[i]==fixed[i]);
  }
}

TEST_CASE("Drift Link CCT 18 preserves own settings, rejects invalid graphs and downgrades") {
  auto s=setup(),other=setup();
  auto& g=s->project.grooveSettings;
  g.drift[0]={16,1,35};
  g.drift[1]={450,2,0,D::Ahead,0,D::Return};
  g.links[1]={1,-50}; g.links[2]={1,0}; g.links[3]={1,100};
  const char* path="build/tests/link18.cct";
  REQUIRE(projectSave(&s->project,path)==0);
  REQUIRE(projectLoad(&other->project,path)==0);
  const auto& read=other->project.grooveSettings;
  CHECK(read.links[1].source==1); CHECK(read.links[1].percent==-50);
  CHECK(read.links[2].source==1); CHECK(read.links[2].percent==0);
  CHECK(read.links[3].source==1); CHECK(read.links[3].percent==100);
  CHECK(read.drift[1].amount==450); CHECK(read.drift[1].direction==D::Ahead);
  std::ifstream in(path);
  const std::string data(std::istreambuf_iterator<char>(in),{});
  in.close();
  REQUIRE(data.find("Module 18.0")!=std::string::npos);
  const std::string line="## AMBR follow 1 1 -50";
  auto pos=data.find(line);
  REQUIRE(pos!=std::string::npos);
  for (auto invalid:{"1 2 50","1 0 50","1 9 50","1 1 101","1 1 -101","1 3 50","0 4 50","2 1 50","8 1 50","1 1"}) {
    CAPTURE(invalid);
    std::ofstream(path)<<std::string(data).replace(pos,line.size(),std::string("## AMBR follow ")+invalid);
    CHECK(projectLoad(&other->project,path)!=0);
  }
  g={}; g.links[1]={1,100};
  REQUIRE(projectSave(&s->project,path)==0);
  REQUIRE(projectLoad(&other->project,path)==0);
  CHECK(other->project.grooveSettings.links[1].source==1);
  g.links[1]={};
  REQUIRE(projectSave(&s->project,path)==0);
  std::ifstream file(path);
  std::string header;
  std::getline(file,header);
  CHECK(header.find("Module 13.0")!=std::string::npos);
  std::remove(path);
}
}

TEST_CASE("Drift Link locks after joining maximum-rate Continue live") {
  for (auto direction:{D::Ahead,D::Behind}) {
    D d{8,0,0,uint8_t(direction),1,D::Continue};
    auto ref=linkedAttacks(d,0,100,true,-1,1500);
    auto late=linkedAttacks(d,0,100,false,18000,1500);
    REQUIRE(ref.size()==late.size());
    REQUIRE(late.size()>=16);
    for (size_t i=14;i<late.size();++i) CHECK(std::abs(ref[i]-late[i])<=1);
  }
}

TEST_CASE("Drift Link exports independent rhythms and two followers of a sparse source") {
  auto s=setup();
  auto& p=s->project;
  sample(p,48000);
  p.tracksCount=3;
  for (int t=0;t<3;++t) {
    arrange(p,t,16);
    p.trackVolume[t]=100;
    for (int i=0;i<16;i+=(t==2 ? 4:1)) {
      auto& row=p.phrases[t].rows[i];
      row.note=48; row.instrument=0; row.volume=100;
    }
  }
  p.grooveSettings.drift[2]={125,0,0,D::Behind,0,D::Hold};
  p.grooveSettings.links[0]={3,100};
  p.grooveSettings.links[1]={3,-50};
  ExporterWAV out("build/tests/drift-link", &p,0,48000,16,1.f,true);
  int limit=0;
  while (out.next()!=-1) REQUIRE(++limit<20);
  REQUIRE(out.finish()==0);
  for (int t=0;t<3;++t) {
    char path[80];
    snprintf(path,sizeof(path),"build/tests/drift-link-%02d.wav",t+1);
    InstrumentSample wav{};
    char error[128]{};
    REQUIRE(sampleLoadWav16(path,&wav,error,sizeof(error))==0);
    std::remove(path);
    std::unique_ptr<int16_t,decltype(&std::free)> pcm(wav.data,std::free);
    std::vector<int> hits;
    for (unsigned i=0;i<wav.frameCount;++i)
      if (std::abs(int(pcm.get()[2*i]))>40 && (hits.empty() || int(i)>hits.back()+1200))
        hits.push_back(i);
    CAPTURE(t);
    REQUIRE(hits.size()==(t==2 ? 4:16));
    for (size_t j=0;j<hits.size();++j) {
      int step=int(j)*(t==2 ? 4:1);
      const int shift=std::min(4,step)*(t==1 ? -750:1500);
      CHECK(std::abs(hits[j]-hits[0]-step*9000-shift)<=1);
    }
  }
}

TEST_CASE("Drift Rate separates speed from end and measures transport bars") {
  for (auto dir:{D::Behind,D::Ahead}) for (auto limit:{D::Hold,D::Return,D::Bounce,D::Continue}) {
    D d{10,4,0,uint8_t(dir),0,uint8_t(limit),D::Rate,D::Milliseconds,100};
    REQUIRE(d.valid());
    DriftClock clock{};
    clock.beginWide(0);
    const int sign=dir==D::Behind ? 1:-1;
    double worst=0.;
    for (int n=1;n<=120*96;++n) {
      clock.advance(d,32);
      const double bars=(n+clock.offset)/96.;
      double ms=bars*2.5;
      if (limit==D::Bounce) ms=100.-std::abs(std::fmod(ms,200.)-100.);
      if (limit==D::Hold) ms=std::min(ms,100.);
      if (limit==D::Return) ms=std::max(0.,100.-std::abs(ms-100.));
      worst=std::max(worst,std::abs(clock.offset*1000./32.-sign*ms));
    }
    CHECK(worst<1e-7);
  }
  D d{5,2,0,D::Behind,1,D::Hold,D::Rate,D::Milliseconds,375};
  DriftClock a{},b{};
  for (int i=0;i<42;++i) {
    d.target=375; a.advance(d,32);
    d.target=500; b.advance(d,32);
    CHECK(a.offset==b.offset);
  }
  d.amount=4;
  const double prev=b.offset;
  b.advance(d,32);
  CHECK(b.offset==doctest::Approx(prev+6./90.));
  for (int i=0;i<250;++i) b.advance(d,32);
  CHECK(b.offset==16.);
}

TEST_CASE("Drift Full Cycle phase alignment, long reversals and follower prediction") {
  for (auto dir:{D::Ahead,D::Behind}) for (auto limit:{D::Hold,D::Return,D::Bounce,D::Continue}) {
    D d{10,4,35,uint8_t(dir),0,uint8_t(limit),D::FullCycle,D::Chain,32};
    const int length=7*96, sign=dir==D::Behind ? 1:-1;
    const int end=32*96-sign*length;
    DriftClock a{};
    a.beginWide(2);
    DriftTimeline ring{};
    double error=0.;
    for (int n=1;n<=64*96+end;++n) {
      ring.remember(a);
      a.advance(d,32,length);
      if (n==end) {
        CHECK(a.offset==sign*length);
        CHECK(n+a.offset==32*96);
      }
      if (limit!=D::Continue && n==64*96) CHECK(a.offset==(limit==D::Hold ? sign*length:0));
      if (limit==D::Continue && n==2*end) CHECK(a.offset==sign*2*length);
      if (limit==D::Bounce && n==64*96+end) CHECK(a.offset==sign*length);
      if (n==end) for (int diff:{-600,-10,0,10,600}) {
        const double want=diff>0 && limit==D::Hold ? sign*length:
          a.offset+(diff>0 && limit!=D::Continue ? -diff*sign*length/double(32*96+sign*length):
          diff*sign*length/double(end));
        error=std::max(error,std::abs(want-ring.at(a,a.lead+diff,d,32,length)));
      }
    }
    CHECK(error<1e-7);
  }
}

TEST_CASE("Drift Full Cycle uses actual phrase and chain lengths and freezes the reference") {
  auto s=setup();
  auto& p=s->project;
  arrange(p,0,7);
  p.phrases[1].length=9;
  p.chains[0].rows[1].phrase=1;
  p.chains[0].rows[3].phrase=0;
  CHECK(playbackDriftSpan(&p,0,0,1,D::Phrase)==54);
  CHECK(playbackDriftSpan(&p,0,0,1,D::Chain)==96);
  p.grooveSettings.drift[0]={10,4,35,D::Behind,0,D::Continue,D::FullCycle,D::Phrase,8};
  chipnomadInitChips(s.get(),48000,nullptr);
  auto& ps=s->playbackState;
  playbackStartSong(&ps,0,0,1);
  for (int i=0;i<=8*96;++i) {
    s->frameSampleCounter=1500;
    playbackNextFrame(s.get());
    REQUIRE(ps.tracks[0].drift.travel.span==42);
  }
  CHECK(ps.tracks[0].drift.currentMs==1313);
}

TEST_CASE("Drift Full Cycle rendered attacks return to the grid every four bars") {
  for (auto dir:{D::Ahead,D::Behind}) {
    D d{10,4,35,uint8_t(dir),0,D::Continue,D::FullCycle,D::Phrase,4};
    const auto ticks=driftAttacks(d,48,257,17);
    const int steps=dir==D::Behind ? 48:80;
    REQUIRE(int(ticks.size())>2*steps);
    for (int i=1;i<=2*steps;++i)
      REQUIRE(std::abs(ticks[i]-ticks[0]-i*384000/steps)<=1);
    d.end=D::Chain;
    d.target=16;
    CHECK(linkedAttacks(d,7,100,true)==linkedAttacks(d,7,100,false,-1,1500));
  }
}

TEST_CASE("Drift CCT 19 only for Rate or Full Cycle, with or without links") {
  auto s=setup(),other=setup();
  auto& g=s->project.grooveSettings;
  g.drift[0]={10,4,35,D::Behind,0,D::Bounce,D::Rate,D::Milliseconds,100};
  g.drift[1]={8,4,0,D::Ahead,1,D::Continue,D::FullCycle,D::Chain,32};
  g.drift[2]={5,1,30};
  const char* path="build/tests/drift19.cct";
  REQUIRE(projectSave(&s->project,path)==0);
  REQUIRE(projectLoad(&other->project,path)==0);
  const auto& read=other->project.grooveSettings;
  CHECK(read.drift[0].mode==D::Rate); CHECK(read.drift[0].target==100);
  CHECK(read.drift[1].end==D::Chain); CHECK(read.drift[1].target==32);
  CHECK(read.drift[2].mode==D::Classic);
  g.links[2]={2,-50};
  REQUIRE(projectSave(&s->project,path)==0);
  REQUIRE(projectLoad(&other->project,path)==0);
  CHECK(read.links[2].percent==-50);
  std::ifstream in(path);
  const std::string data(std::istreambuf_iterator<char>(in),{});
  in.close();
  REQUIRE(data.find("Module 19.0")!=std::string::npos);
  const std::string line="## AMBR drift 1 8 4 0 1 1 3 ";
  auto pos=data.find(line);
  REQUIRE(pos!=std::string::npos);
  for (auto invalid:{"2 4 0","2 1 32","2 4 7","2 4 4097","3 4 32","1 0 501","1 1 9","2 4","0 0 1"}) {
    CAPTURE(invalid);
    std::ofstream(path)<<std::string(data).replace(pos+line.size(),6,invalid);
    CHECK(projectLoad(&other->project,path)!=0);
  }
  g.drift[0]=g.drift[1]={};
  REQUIRE(projectSave(&s->project,path)==0);
  std::ifstream out(path);
  std::string header;
  std::getline(out,header);
  CHECK(header.find("Module 18.0")!=std::string::npos);
  out.close();
  std::remove(path);
}

namespace {
// Use short, constant regions. Check the actual attack times in addition
// to the region IDs staged for Age. Both tracks use the real chop picker.
std::vector<int> chopAttacks(DriftSettings d,int leader,int hear,int block,SliceMode mode) {
  auto s=setup();
  auto& p=s->project;
  p.tickRate=32;
  auto& inst=p.instruments[0];
  getInstrumentFunctions(InstrumentType::Sample).init(&inst);
  inst.volume=160;
  auto& a=inst.chip.sample;
  a.sampleRate=8000; a.channels=1; a.frameCount=128*128;
  a.start=0; a.end=a.sustain=255; a.attack=a.decay=a.release=0;
  a.speedPercent=100;
  a.age={100,0,1};
  a.data=static_cast<int16_t*>(std::malloc(a.frameCount*sizeof(int16_t)));
  REQUIRE(a.data);
  std::fill_n(a.data,a.frameCount,4096);
  REQUIRE(sampleSliceInitEven(&a,mode,128)==128);
  for (int t:{0,7}) {
    arrange(p,t,128);
    p.trackVolume[t]=100;
    for (int i=0;i<128;++i) {
      auto& row=p.phrases[t].rows[i];
      if (i==107) REQUIRE(touch::writeChop(row,127,0,p.pitchTable.length));
      REQUIRE(touch::writeChop(row,i,0,p.pitchTable.length));
      if (i==107) REQUIRE((row.fx[0].command==fxSLI && row.fx[0].value==0));
    }
  }
  p.grooveSettings.drift[leader]=d;
  p.grooveSettings.links[7-leader]={uint8_t(leader+1),100};
  chipnomadInitChips(s.get(),8000,nullptr);
  uint8_t enabled[PROJECT_MAX_TRACKS]{};
  enabled[hear]=1;
  REQUIRE(chipnomadQueueTrackEnabled(s.get(),enabled));
  REQUIRE(chipnomadQueuePlaybackStartSong(s.get(),0,0,1));
  float out[514];
  std::vector<int> hits;
  for (int frame=0;frame<128*1500-300;frame+=block) {
    REQUIRE(chipnomadRender(s.get(),out,block)==block);
    for (int i=0;i<block;++i) {
      if (std::abs(out[i*2])<=.00125f || (!hits.empty() && frame+i-hits.back()<600)) continue;
      hits.push_back(frame+i);
      const auto* status=chipnomadGetPlaybackStatus(s.get());
      REQUIRE(status->lastAge[hear].chop==hits.size());
      REQUIRE_FALSE(status->tracks[hear].drift.blocked);
    }
  }
  REQUIRE(hits.size()==128);
  return hits;
}

TEST_CASE("Drift Link renders all 128 chops in order, including SLI zero, Ahead, Behind and Free") {
  for (auto mode:{sliceModeLazy,sliceModeEqual,sliceModeAuto}) {
    const auto direction=mode==sliceModeLazy ? D::Ahead:mode==sliceModeEqual ? D::Behind:D::Free;
    const int leader=direction==D::Ahead ? 7:0;
    const D settings{17,1,0,direction,0,D::Hold};
    const auto plain=chopAttacks({},leader,leader,250,mode);
    const auto moved=chopAttacks(settings,leader,leader,117,mode);
    CHECK(moved==chopAttacks(settings,leader,7-leader,257,mode));
    REQUIRE(moved!=plain);
    if (direction==D::Free) {
      CHECK(moved[127]!=plain[127]);
      continue;
    }
    for (int i=12;i<128;++i)
      CHECK(std::abs(moved[i]-plain[i]-(direction==D::Ahead ? -136:136))<=1);
  }
}

TEST_CASE("Drift only accepts one valid Slice selector on an explicit sliced attack") {
  auto s=setup();
  auto& p=s->project;
  arrange(p,0,8);
  sample(p,8000);
  auto& a=p.instruments[0].chip.sample;
  a.slice=sampleEncodeSlice(sliceModeEqual,4);
  hit(p,0); hit(p,1);
  auto& r=p.phrases[0].rows[1]; // already cached instrument
  r.fx[2]={fxSLI,4};
  bool blocked=true;
  SUBCASE("intentional override and transpose") {
    p.chains[0].rows[0].transpose=2;
    a.age={100,0,0};
    blocked=false;
  }
  SUBCASE("duplicate") { r.fx[0]={fxSLI,0}; }
  SUBCASE("other effect") { r.fx[0]={fxVOL,75}; }
  SUBCASE("out of range") { r.fx[2].value=5; }
  SUBCASE("plain sample") { a.slice=0; }
  SUBCASE("without note") { r.note=EMPTY_VALUE_8; }
  SUBCASE("without instrument") { r.instrument=EMPTY_VALUE_8; }
  SUBCASE("effect only") { r.instrument=r.note=EMPTY_VALUE_8; }
  p.grooveSettings.drift[0]={17,1,0,D::Behind,0,D::Hold};
  chipnomadInitChips(s.get(),8000,nullptr);
  REQUIRE(chipnomadQueuePlaybackStartSong(s.get(),0,0,1));
  float out[500];
  for (int i=0;i<9;++i) REQUIRE(chipnomadRender(s.get(),out,250)==250);
  const auto* status=chipnomadGetPlaybackStatus(s.get());
  CHECK(status->tracks[0].drift.blocked==blocked);
  if (!blocked) CHECK(status->lastAge[0].chop==4);
}
}
