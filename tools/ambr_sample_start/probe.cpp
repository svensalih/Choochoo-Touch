// Compare Preview 19 with the independent Preview 18 study, without
// rendering PCM, writing projects or changing the player.
#include "phrase_evolve.h"
#include "pitch_table_utils.h"
#include "touch_note.h"
#include <cassert>
#include <cstdio>

namespace {
Project project;
int16_t silent[192000*2]{};
using U = uint32_t;

// Proposed scope: forward one-shots at normal speed. Allow one explicit
// slice selector, including a zero left behind by a previous high chop.
bool startCandidate(const PhraseRow& row,const InstrumentSample& s) {
  if (!s.sampleRate || s.speedPercent!=100 || s.start>=s.end) return false;
  auto plain=row;
  bool seen=false;
  for (auto& fx:plain.fx) if (fx.command==fxSLI) {
    const auto count=sampleDecodeSliceCount(s.slice);
    if (!count || fx.value>count || seen) return false;
    seen=true;
    fx={FX_ID_EMPTY,0};
  }
  return evolveEligible(project,plain);
}

void selection(InstrumentSample& s) {
  auto& ph=project.phrases[0];
  phraseClear(&ph);
  tableClear(&project.tables[0]);
  calculateLinearPitchTable12TET(&project);
  assert(project.pitchTable.length==108);
  s.slice=sampleEncodeSlice(sliceModeEqual,128);
  for (int length:{108,48}) {
    project.pitchTable.length=length;
    int legacy=0,proposed=0;
    for (int index=0;index<128;index++) {
      auto r=ph.rows[0];
      assert(touch::writeChop(r,index,0,length));
      assert(touch::chosenChop(r,128)==index);
      legacy+=evolveEligible(project,r);
      assert(evolveStartEligible(project,r)==startCandidate(r,s));
      proposed+=startCandidate(r,s);
      r.fx[1]={fxSST,12};
      assert(!startCandidate(r,s));
    }
    assert(legacy==length && proposed==128);
    auto r=ph.rows[0];
    assert(touch::writeChop(r,127,0,length) && touch::writeChop(r,0,0,length));
    assert(!evolveEligible(project,r) && startCandidate(r,s));
    r.fx[1]={fxSLI,2};
    assert(!startCandidate(r,s));
    r.fx[1]={FX_ID_EMPTY,0};
    r.fx[0]={fxRNS,0};
    assert(!startCandidate(r,s));
    r.fx[0]={FX_ID_EMPTY,0};
    assert(startCandidate(r,s));
    r.dynamics.rest=1;
    assert(!startCandidate(r,s));
    r.dynamics.rest=0;
    for (auto value:{0,99,101,500}) {
      s.speedPercent=value;
      assert(!startCandidate(r,s));
    }
    s.speedPercent=100;
    s.loopMode=1;
    assert(!startCandidate(r,s));
    s.loopMode=0;
    s.stretchMode=1;
    assert(!startCandidate(r,s));
    s.stretchMode=0;
    printf("pitch table %d, current Evolve %d/128, proposed gate %d/128\n",length,legacy,proposed);
  }
  s.slice=0;
}

double cursor(SampleVoice& voice,const InstrumentSample& s,int index,bool reverse,int marker=-1) {
  voice.configure(&s,0,1,100,marker<0 ? s.start:marker,s.end,0,10000,0,
                  -1,-1,-1,-1,-1,sampleDecodeSliceCount(s.slice),index,0,32,0,reverse);
  assert(voice.noteOn()==0);
  const auto original=voice.playbackFrame();
  if (reverse) {
    assert(voice.noteOn({50,1.f})==0);
    assert(voice.playbackFrame()==original);
  }
  return original;
}

// A normal forward start reads the first frame. Force-reverse on the same
// valid region tells us its last included frame without reading any PCM.
void checkStart(SampleVoice& voice,const InstrumentSample& s,int index,U first,U end) {
  cursor(voice,s,index,false);
  const U n=end-first;
  const U limit=n>221 ? std::min({n/4,n-221,2205u}):0;
  assert(voice.noteOn({50,1.f})==limit);
  assert(voice.playbackFrame()==first+limit && voice.playbackFrame()<end);
  assert(voice.noteOn({50,.5f})==(limit+1)/2);
  assert(voice.playbackFrame()==first+(limit+1)/2);
  assert(voice.noteOn()==0 && voice.playbackFrame()==first);
}

void windows(InstrumentSample& s) {
  SampleVoice voice{};
  voice.init(48000);
  assert(cursor(voice,s,0,false,1)==172); // 1 on a one-second 44.1 kHz file
  s.trimFirst=317;
  s.trimLast=s.frameCount-421;
  const U first=sampleFirst(s),end=sampleLast(s);
  assert(cursor(voice,s,0,false)==first && cursor(voice,s,0,true)==end-1);
  checkStart(voice,s,0,first,end);
  int checked=0;
  for (int n:{4,8,16,32,64,128}) {
    for (auto mode:{sliceModeEqual,sliceModeAuto,sliceModeLazy}) {
      assert(sampleSliceInitEven(&s,mode,n)==n);
      // Deliberately uneven stored points. This tests the resulting bounds,
      // not automatic detection, recording or finger gestures.
      if (mode!=sliceModeEqual) for (int i=1;i<n;i+=2) s.sliceBounds[i]+=13;
      for (int i=0;i<n;++i) {
        const U a=s.sliceBounds[i], b=i+1<n ? s.sliceBounds[i+1]:end;
        assert(cursor(voice,s,i,false)==a && cursor(voice,s,i,true)==b-1);
        assert(cursor(voice,s,i,false,1)==a); // SST cannot trim a stored slice
        checkStart(voice,s,i,a,b);
        ++checked;
      }
    }
    s.slice=sampleEncodeSlice(sliceModeEqual,n);
    std::fill_n(s.sliceBounds,128,0u);
    for (int i=0;i<n;++i) {
      assert(cursor(voice,s,i,false)==first+(end-first)*i/n);
      assert(cursor(voice,s,i,true)==first+(end-first)*(i+1)/n-1);
      checkStart(voice,s,i,first+(end-first)*i/n,first+(end-first)*(i+1)/n);
      ++checked;
    }
  }
  assert(checked==1008);
  printf("real voice, trimmed one-shot and %d slice windows\n",checked);
}

// All distances below are in source frames. Finish the rise even when
// the whole requested shift would be too large for this particular hit.
U frames(U us,U rate) { return U((uint64_t(us)*rate+500000)/1000000); }
U cap(U n,U rate) {
  const U keep=U((uint64_t(rate)*5+999)/1000);
  return rate && n>keep ? std::min(n/4,n-keep):0;
}
U move(U n,U rate,U baseUs,U amountMs,double weight,double progress) {
  const U limit=std::min(cap(n,rate),rate/20); // hard 50 ms ceiling, round down
  const U base=std::min(limit,frames(baseUs,rate));
  const U room=std::min(limit-base,frames(amountMs*1000,rate));
  return base+U(std::lround(room*weight*progress));
}
void sweep() {
  EvolveSettings e{};
  e.duration=2; e.recovery=3;
  const U up=evolveRise(e);
  unsigned long long cases=0;
  for (U rate:{8000,22050,44100,48000,96000,192000}) {
    for (U n:{0u,1u,2u,rate/200,rate/200+1,rate/100,rate/50,rate/10,rate,UINT32_MAX}) {
      for (U base:{0,500,7000,50000}) for (U amount:{0,1,5,20,50}) for (double weight:{.25,.625,1.}) {
        U last=0;
        for (U t=0;t<=up;t++) {
          bool returning=false;
          e.frozen=false;
          const float p=evolveProgress(e,t,returning);
          const U d=move(n,rate,base,amount,weight,p);
          if (!base) {
            const SampleStart actual{uint8_t(amount),float(weight*p)};
            assert(actual.offset(n,rate)==d);
          }
          assert(d>=last && d<=cap(n,rate) && (!n || d<n));
          assert(d==move(n,rate,base,amount,weight,evolveProgress(e,2*up-t,returning)));
          e.frozen=true; e.frozenTick=t;
          assert(d==move(n,rate,base,amount,weight,evolveProgress(e,1234567,returning)));
          const uint64_t us=(uint64_t(d)*1000000+rate/2)/rate;
          assert(us<=50000 && move(n,rate,us,0,0,0)==d);
          if (!amount || !t) assert(d==move(n,rate,base,0,0,0));
          last=d;
          ++cases;
        }
      }
    }
  }
  assert(!cap(12345,0));
  assert(frames(50000,22050)==1103 && move(22050,22050,0,50,1,1)==1102);
  printf("%llu model checks, including recovery, frozen progress and static offset round trips\n",cases);
  for (U ms:{4,6,20,80,200}) {
    const auto n=ms*48;
    printf("%u ms region, 20 ms request, 48 kHz: %.3f ms halfway, %.3f ms peak\n",
           ms,move(n,48000,0,20,1,.5)/48.,move(n,48000,0,20,1,1)/48.);
  }
}
}

int main() {
  auto& inst=project.instruments[0];
  inst.type=InstrumentType::Sample;
  auto& s=inst.chip.sample;
  s={}; s.sampleRate=s.frameCount=44100; s.speedPercent=100;
  s.channels=2; s.data=silent; s.end=255;
  selection(s);
  windows(s);
  sweep();
  printf("host bytes: StepDynamics %zu, PhraseRow %zu, EvolveSettings %zu, Phrase %zu\n",
         sizeof(StepDynamics),sizeof(PhraseRow),sizeof(EvolveSettings),sizeof(Phrase));
}
