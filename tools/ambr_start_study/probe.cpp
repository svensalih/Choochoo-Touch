// Standalone Preview 31 experiment. run.sh builds a temporary copy of the
// voice with a separate range path. Existing requests keep the real formula.
#include "synth/sample_voice.h"
#include "phrase_evolve.h"
#include "pitch_table_utils.h"
#include "touch_note.h"
#include <cassert>
#include <cstdio>
#include <fstream>
#include <iomanip>
#include <vector>

namespace {
using U=uint32_t;
Project project;
using study::Range;
using E=EvolveSettings;
constexpr double tau=6.283185307179586;
constexpr int ids[]={0,4,8,12};

// One deterministic read per attack. No stateful RNG and no per-loop step.
double travel(int mode,const E& settings,int slot,int count,U tick) {
  bool returning;
  const double p=evolveProgress(settings,tick,returning);
  const double t=returning ? 2-p:p;
  const U cycle=evolveCycle(settings,tick);
  const U key=evolveHash((ids[slot]+1u)*0xb5297a4du+settings.seed+cycle*0x85ebca6bu);
  switch (mode) {
    case E::Turn: return p*(count==1 ? 1:1.-double((slot+count-cycle%count)%count)/(count-1));
    case E::Scatter: return p*(key&65535)/65535.;
    case E::Roam: return p*wanderDepth(key,float(t));
    case E::Wave: return p*(.5-.5*std::cos(tau*(t*.5-double(slot)/count)));
    case E::Together: return p;
    default: std::abort();
  }
}

void trajectories(const char* path) {
  E e{}; e.seed=31; e.duration=2; e.recovery=3;
  std::ofstream out(path);
  out<<std::setprecision(15);
  int cases=0;
  for (int mode=1;mode<=5;++mode) for (int slot=0;slot<4;++slot) {
    for (U tick=0;tick<=3072;tick+=3) {
      const auto q=travel(mode,e,slot,4,tick);
      assert(q>=0 && q<=1);
      auto frozen=e; frozen.frozen=1; frozen.frozenTick=tick;
      assert(travel(mode,frozen,slot,4,99999)==q);
      if (tick%768==0) assert(q==0);
      if (mode==E::Together) assert(q==travel(mode,e,0,4,tick));
      out<<mode<<" "<<slot<<" "<<tick<<" "<<q<<"\n";
      ++cases;
    }
    auto hold=e; hold.recovery=0;
    assert(travel(mode,hold,slot,4,384)==travel(mode,hold,slot,4,2000));
    if (mode==E::Turn) assert(travel(mode,e,slot,4,384+768*slot)==1);
    if (mode==E::Scatter) assert(travel(mode,e,slot,4,384)!=travel(mode,e,slot,4,1152));
    assert(std::isfinite(travel(mode,e,0,1,UINT32_MAX)));
  }
  std::printf("motion and Freeze vectors=%d, 5 modes, 4 source rows, 4 cycles, Recovery off hold OK\n",cases);
}

void selection(InstrumentSample& s) {
  auto& ph=project.phrases[0];
  phraseClear(&ph); tableClear(&project.tables[0]);
  calculateLinearPitchTable12TET(&project);
  project.instruments[0].transposeEnabled=1;
  s.slice=sampleEncodeSlice(sliceModeEqual,128);
  ph.length=128;
  auto& e=ph.evolve; e.startMs=50; e.seed=31; e.recovery=1;
  for (int i=0;i<128;++i) {
    auto& row=ph.rows[i];
    assert(touch::writeChop(row,i,0,project.pitchTable.length));
    assert(evolveStartEligible(project,row));
    assert(touch::chosenChop(row,128)==i);
    e.select(i,true);
  }
  EvolveGroup group{}; group.prepare(project,0,e);
  assert(group.startCount==128 && group.startPosition[127]==128);
  assert(evolveSampleStart(e,group,0,96).fraction==1);
  assert(evolveSampleStart(e,group,1,96).fraction==.25f);
  for (int i=0;i<128;++i)
    assert(evolveSampleStart(e,group,i,96).fraction==evolveSampleStart(e,group,i,288).fraction);
  ph.cycle=5; group.prepare(project,0,e);
  assert(group.startCount==5 && group.startPosition[127]==0);
  auto row=ph.rows[127];
  row.fx[1]={fxSPT,1};
  assert(!evolveStartEligible(project,row));
  std::printf("legacy selection 128/128 eligible, Cycle 5 -> 5, weights 1 and 0.25, repeated targets OK\n");
}

void bounds() {
  int trials=0;
  for (U rate:{8000u,22050u,44100u,48000u,96000u,192000u}) {
    const U keep=(rate+199)/200;
    for (U n:{1u,keep-1,keep,keep+1,rate/50,rate/5,rate/2,rate*12,UINT32_MAX}) {
      for (U fixed:{0u,n/5,n}) for (bool pct:{false,true}) for (U q=0;q<=100;++q) {
        Range r{true,pct,pct?1000u:10000u,pct?10000u:2000000u,fixed,q*.01};
        const auto span=r.resolve(n,rate);
        const auto offset=span.at(r.depth);
        assert(offset<n && n-offset>=std::min(n,keep));
        assert(offset>=std::min(fixed,span.limit));
        assert(span.low<=offset && offset<=span.high);
        assert(offset==r.resolve(n,rate).at(r.depth));
        ++trials;
      }
    }
  }
  std::printf("range bounds=%d, six rates, 1..UINT32_MAX frames, minimum remainder OK\n",trials);
}

// A single impulse 137 frames after a known start. Check the actual output
// stream, separately from playbackFrame(), in both channels at unity pitch.
void renderTest(InstrumentSample& s) {
  int trials=0;
  for (U rate:{44100u,48000u,96000u}) for (int channels:{1,2}) {
    s={}; s.sampleRate=rate; s.speedPercent=100; s.channels=channels; s.end=255;
    s.sustain=255; s.frameCount=rate+300;
    std::vector<int16_t> pcm(s.frameCount*channels);
    s.data=pcm.data(); s.trimFirst=123; s.trimLast=s.trimFirst+rate;
    assert(sampleSliceInitEven(&s,sliceModeEqual,4)==4);
    // Create unequal windows, with 200 ms and 500 ms in the middle.
    s.sliceBounds[1]=s.trimFirst+rate/10;
    s.sliceBounds[2]=s.trimFirst+3*rate/10;
    s.sliceBounds[3]=s.trimFirst+8*rate/10;
    for (U i:{1u,2u}) for (U percent:{10u,20u,30u}) {
      const auto shift=(s.sliceBounds[i+1]-s.sliceBounds[i])*percent/100;
      const auto pulse=s.sliceBounds[i]+shift+137;
      std::fill(pcm.begin(),pcm.end(),0);
      pcm[pulse*channels]=16384;
      if (channels==2) pcm[pulse*2+1]=-16384;
      SampleVoice voice{};
      voice.init(rate);
      voice.configure(&s,0,1,100,0,255,0,10000,0,-1,-1,-1,-1,-1,4,i,0,32);
      SampleStart trial{};
      trial.trial={true,true,1000,3000,0,(percent-10)/20.};
      assert(voice.noteOn(trial)==shift);
      float data[512]{};
      voice.render(data,256);
      for (U k=0;k<137*2;++k) assert(data[k]==0.f);
      assert(data[274]>0 && (channels==2 ? data[275]<0:data[275]>0));
      ++trials;
    }
  }
  std::printf("rendered impulses=%d, first nonzero output at frame 137, both channels OK\n",trials);
}

void voiceTest(InstrumentSample& s) {
  SampleVoice voice{};
  voice.init(48000);
  int calls=0,windows=0;
  std::vector<int16_t> pcm;
  for (U rate:{8000u,44100u,48000u,96000u,192000u}) {
    s={}; s.sampleRate=rate; s.speedPercent=100; s.channels=2; s.end=255;
    s.frameCount=rate*3+833;
    pcm.assign(s.frameCount*2,0);
    s.data=pcm.data(); s.trimFirst=317; s.trimLast=s.frameCount-421;
    auto check=[&](int count,int index,U first,U end) {
      ++windows;
      const auto w=samplePlaybackWindow(s,0,255,count,index);
      assert(w.first==first && w.last==end);
      const U n=end-first,tail=(rate+199)/200;
      voice.configure(&s,0,1,100,0,255,0,10000,0,-1,-1,-1,-1,-1,count,index,0,32);
      const U cap=n<=tail ? 0:std::min({n/4,n-tail,rate/20});
      assert(voice.noteOn({50,1.f})==cap && voice.playbackFrame()==first+cap);
      for (int mode=1;mode<=5;++mode) for (bool percent:{false,true}) {
        E e{}; e.seed=31; e.recovery=1;
        for (U tick:{0u,48u,96u,144u,192u,288u}) {
          const auto q=travel(mode,e,index%4,4,tick);
          SampleStart request{};
          request.trial={true,percent,percent?1000u:10000u,percent?3000u:150000u,0,q};
          const auto shift=voice.noteOn(request,100);
          const auto cursor=voice.playbackFrame();
          const auto expected=[&](double v) {
            return std::min(n<=tail ? 0u:n-tail,U(std::llround(v)));
          };
          const auto a=expected(percent ? n*.1:rate*.01);
          const auto b=expected(percent ? n*.3:rate*.15);
          const auto marker=first+a+U(std::llround((b-a)*q));
          assert(cursor==marker && cursor==first+shift && cursor<end);
          // Simulate printing the actual offset to a fixed frame count.
          SampleStart printed{};
          printed.trial={true,true,0,0,shift,0};
          assert(voice.noteOn(printed)==shift && voice.playbackFrame()==cursor);
          ++calls;
        }
      }
      assert(voice.noteOn()==0 && voice.playbackFrame()==first);
    };
    check(0,0,s.trimFirst,s.trimLast);
    for (int n:{4,8,16,32,64,128}) {
      for (auto mode:{sliceModeEqual,sliceModeAuto,sliceModeLazy}) {
        assert(sampleSliceInitEven(&s,mode,n)==n);
        if (mode!=sliceModeEqual) for (int i=1;i<n;i+=2)
          s.sliceBounds[i]+=mode==sliceModeAuto ? 11:17;
        for (int i=0;i<n;++i)
          check(n,i,s.sliceBounds[i],i+1<n?s.sliceBounds[i+1]:s.trimLast);
      }
      s.slice=sampleEncodeSlice(sliceModeEqual,n);
      std::fill_n(s.sliceBounds,128,0u);
      const U length=s.trimLast-s.trimFirst;
      for (int i=0;i<n;++i)
        check(n,i,s.trimFirst+length*i/n,s.trimFirst+length*(i+1)/n);
    }
  }
  std::printf("isolated voice windows=%d, cursor vs marker=%d, fixed-offset replays=%d, failures=0\n",windows,calls,calls);
}
} // namespace

int main(int argc,char** argv) {
  assert(argc==2);
  auto& instrument=project.instruments[0]; instrument.type=InstrumentType::Sample;
  auto& sample=instrument.chip.sample;
  int16_t silent[8000]{};
  sample={}; sample.sampleRate=sample.frameCount=8000;
  sample.data=silent; sample.end=255; sample.speedPercent=100; sample.channels=1;
  selection(sample); bounds(); trajectories(argv[1]); voiceTest(sample); renderTest(sample);
  for (U n:{192u,960u,3840u,9600u,24000u,576000u}) {
    const auto region=Range{true,true,1000,3000}.resolve(n,48000);
    std::printf("%u ms | classic cap %.3f ms | proposed 10-30%% %.3f..%.3f ms\n",n/48,
      SampleStart{50,1.f}.offset(n,48000)/48.,region.low/48.,region.high/48.);
  }
}
