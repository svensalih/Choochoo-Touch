// Laboratory only. Link against the host tests, never the Android app.
#include "doctest.h"
#include "project_utils.h"
#include "chipnomad_lib.h"
#include "synth/sample_voice.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <memory>
#include <vector>

namespace {
void pulse(InstrumentSample& wave, int hz) {
  wave.speedPercent=100;
  wave.pitch=0;
  wave.channels=1;
  wave.sampleRate=hz;
  wave.frameCount=hz/100;
  wave.start=0;
  wave.end=wave.sustain=255;
  wave.attack=wave.decay=wave.release=0;
  wave.data=static_cast<int16_t*>(std::malloc(wave.frameCount*sizeof(int16_t)));
  REQUIRE(wave.data!=nullptr);
  for (int i=0;i<int(wave.frameCount);++i)
    wave.data[i]=int16_t(std::sin(6.28318530718*500*i/hz)*4000);
}

std::vector<int> onsets(const std::vector<float>& audio,int hz) {
  std::vector<int> found;
  for (int i=0;i<int(audio.size()/2);++i)
    if (std::abs(audio[2*i])>.00125f && (found.empty() || i-found.back()>hz/32))
      found.push_back(i);
  return found;
}

// A hit on the second step of a five-step cycle avoids the transport start.
std::vector<int> trackerHits(int hz,int bpm,int offset) {
  std::unique_ptr<ChipNomadState,decltype(&chipnomadDestroy)> s(chipnomadCreate(),chipnomadDestroy);
  auto& p=s->project;
  projectFree(&p);
  projectInitTouchSong(&p);
  for (auto& row:p.song) for (auto& ref:row) ref=EMPTY_VALUE_16;
  p.song[0][0]=0;
  chainClear(&p.chains[0]);
  p.chains[0].rows[0].phrase=0;
  p.chains[0].rows[1].phrase=0;
  auto& ph=p.phrases[0];
  phraseClear(&ph);
  ph.cycle=5;
  ph.continueCycle=true;
  auto& hit=ph.rows[1];
  hit.note=48;
  hit.instrument=0;
  hit.volume=100;
  hit.timing=offset;
  auto& inst=p.instruments[0];
  getInstrumentFunctions(InstrumentType::Sample).init(&inst);
  inst.volume=200;
  pulse(inst.chip.sample,hz);
  p.trackVolume[0]=100;
  p.tickRate=bpm*.4f;
  chipnomadInitChips(s.get(),hz,nullptr);
  REQUIRE(chipnomadQueuePlaybackStartSong(s.get(),0,0,1));
  int length=hz*15*19/bpm;
  std::vector<float> out(2*length);
  for (int frame=0;frame<length;) {
    int count=std::min(257,length-frame);
    REQUIRE(chipnomadRender(s.get(),out.data()+2*frame,count)==count);
    frame+=count;
  }
  return onsets(out,hz);
}

TEST_CASE("Drift study - measure actual tick shifts across a phrase boundary") {
  for (int hz:{44100,48000}) for (int bpm:{80,120,160}) {
    CAPTURE(hz); CAPTURE(bpm);
    auto grid=trackerHits(hz,bpm,0);
    REQUIRE(grid.size()==4);
    double tick=hz*2.5/bpm;
    double worst=0;
    for (int offset:{-1,1}) {
      auto actual=trackerHits(hz,bpm,offset);
      REQUIRE(actual.size()==grid.size());
      for (int i=0;i<4;++i) {
        CHECK(std::abs(grid[i]-(1+5*i)*6*tick)<64);
        worst=std::max(worst,std::abs((actual[i]-grid[i])-offset*tick));
      }
    }
    std::printf("Tracker %d Hz %d BPM, tick %.5f ms, worst delta error %.3f frames\n",
                hz,bpm,2500./bpm,worst);
    CHECK(worst<=1.);
  }
}

// A fixed timing sweep isolates the renderer from any choice of drift curve.
// No note flags, pitch or buffer data are changed after scheduling.
std::vector<float> splitRender(const InstrumentSample& wave,int block,const std::vector<int>& times,int length) {
  SampleVoice voice;
  voice.init(float(wave.sampleRate));
  voice.configure(&wave,0,1,100,0,255,0,0,0);
  std::vector<float> out(length*2);
  size_t next=0;
  for (int start=0;start<length;start+=block) {
    int end=std::min(start+block,length);
    for (int pos=start;pos<end;) {
      if (next<times.size() && times[next]==pos) {
        voice.noteOn();
        ++next;
      }
      int until=next<times.size() ? std::min(end,times[next]):end;
      REQUIRE(until>pos);
      voice.render(out.data()+2*pos,until-pos);
      pos=until;
    }
  }
  CHECK(next==times.size());
  return out;
}

TEST_CASE("Drift study - split a plain sample voice at signed sub-tick offsets") {
  for (int hz:{44100,48000}) {
    InstrumentSample wave{};
    pulse(wave,hz);
    std::unique_ptr<int16_t,decltype(&std::free)> pcm(wave.data,std::free);
    std::vector<int> events;
    for (double ms:{0.,-2.,-5.,-9.,-12.,-7.5,-1.,3.,7.,12.,6.,0.})
      events.push_back(int(std::lround((events.size()+1)*hz*.1875+ms*hz/1000)));
    int length=events.back()+hz/16;
    auto reference=splitRender(wave,64,events,length);
    auto times=onsets(reference,hz);
    REQUIRE(times.size()==events.size());
    for (size_t i=0;i<times.size();++i)
      CHECK(times[i]-events[i]==times.front()-events.front());
    for (int block:{128,257,512,1024}) {
      auto other=splitRender(wave,block,events,length);
      CHECK(bool(reference==other));
    }
    std::printf("SampleVoice %d Hz, %zu onsets, threshold lag %d frames\n",
                hz,times.size(),times.front()-events.front());
  }
}
}
