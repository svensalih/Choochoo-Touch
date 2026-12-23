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
