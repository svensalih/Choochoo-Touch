// Study only. Link the unchanged host voice, use silent PCM and isolated impulses.
#include "region.h"
#include <cassert>
#include <cstdio>
#include <fstream>
#include <vector>
#include <array>
using namespace trial;
namespace {
constexpr int N=128;
struct Sample {
  InstrumentSample s{};
  std::vector<int16_t> pcm;
  Sample(U rate,U channels):pcm((rate*3+1000)*channels) {
    s.sampleRate=rate;s.channels=channels;s.data=pcm.data();s.speedPercent=100;
    s.frameCount=pcm.size()/channels;
    s.trimFirst=317;s.trimLast=317+rate*3;
    s.end=255;s.sustain=255;s.filterCutoffHz=10000;
  }
};

void bounds() {
  int trials=0;
  for (U rate:{8000u,22050u,44100u,48000u,96000u,192000u}) {
    for (U bpm:{400u,800u,864u,1200u,1727u,3000u}) for (U frac:{60u,120u,240u,320u,480u,960u,3840u,15360u}) {
      auto expected=std::llround(600.L*rate*frac/(bpm*960.L));
      assert(duration(frac,true,bpm,rate,UINT32_MAX)==expected);
    }
    const U keep=(rate+199)/200;
    for (U n:{1u,keep-1,keep,keep+1,rate,30*rate,UINT32_MAX}) {
      for (U length:{1u,5000u,250000u,UINT32_MAX}) for (U start:{0u,n/2,n-1}) {
        U size=duration(length,false,0,rate,n);
        assert(size>=std::min(n,keep)&&size<=n);
        for (int mode=1;mode<=5;++mode) for (U step=0;step<=8;++step) for (int amount:{1,20,100}) {
          Move m{mode,0,0,1,31,9,Wide(1)<<35,step/8.,false,true,amount};
          const auto r=freeChop({0,n},{0,n},start,size,m);
          assert(r.valid() && r.last<=n && r.length()==size);
          if (!step) assert(r.first==std::min(start,n-size));
          ++trials;
        }
      }
    }
  }
  assert(duration(480,true,800,48000,48000)==18000);
  assert(!duration(960,true,0,48000,48000));
  assert(!duration(17000,true,800,48000,48000));
  assert(!freeChop({17,84},{88,100},0,10,{}).valid());
  std::printf("Length in beats: 288 cases; 80 BPM, 1/2 beat = 18000 frames at 48 kHz\n");
  std::printf("Window bounds: %d cases, 6 sample rates, lengths 1..UINT32_MAX\n",trials);
}

void selection() {
  Sample data(48000,1);
  auto& s=data.s;
  Move m{2,4,1,4,31,0,0,1.,false,true,100};
  assert(!select(s,0,1,0,m).w.valid());
  int checks=0;
  for (auto type:{sliceModeEqual,sliceModeLazy,sliceModeAuto}) {
    for (U n:{1u,4u,7u,8u,16u,32u,64u,109u,127u,128u}) {
      assert(sampleSliceInitEven(&s,type,n)==n);
      if (type==sliceModeEqual && n!=1) std::fill_n(s.sliceBounds,N,0u);
      else for (U i=1;i<n;i+=2) s.sliceBounds[i]+=type==sliceModeLazy ? 73:51;
      assert(!select(s,0,n,0,m).w.valid());
      for (U i=0;i<n;++i) {
        const auto r=select(s,i,i,n-1,m);
        assert(r.index==i && r.w.valid());
        assert(r.w.first==(n>1 && type==sliceModeEqual?s.trimFirst+i*144000/n:s.sliceBounds[i]));
        if (i+1<n) assert(r.w.last==fromSample(s,n,i+1).first);
        else assert(r.w.last==s.trimLast);
        for (int mode=1;mode<=5;++mode) for (U step=0;step<33;++step) {
          m.grid=4*step;m.mode=mode;m.progress=(step<=16?step:32-step)/16.;
          m.returning=step>16;m.row=i;m.slot=i;m.count=n;
          auto pick=select(s,n/4,3*n/4,i,m);
          assert(pick.index>=n/4 && pick.index<=3*n/4 && pick.w.valid());
          assert(pick.w==select(s,n/4,3*n/4,i,m).w);
          ++checks;
        }
      }
    }
  }
  std::printf("Chop choice: %d checks, legacy even and irregular stored windows, counts 1..128\n",checks);
}

void randomTest() {
  Move m{2,4,1,4,31,1,0,1.,false,true,100};
  std::array<int,128> histogram{};
  int repeat=0;
  U prev=N;
  for (int i=0;i<65536;++i) {
    m.grid=16*i+4;
    U k=pick(0,127,7,m);
    assert(k==pick(0,127,7,m));
    ++histogram.at(k);
    if (k==prev) ++repeat;
    prev=k;
  }
  auto range=std::minmax_element(histogram.begin(),histogram.end());
  assert(*range.first>0 && repeat>0);
  std::printf("Random per hit: 65536 draws, 128/128 bins, min=%d, max=%d, consecutive repeats=%d\n",
    *range.first,*range.second,repeat);
  m.eachHit=false;
  U k=pick(0,127,7,m);
  for (int i=0;i<1000;++i) {
    m.grid=i*16+4;
    assert(k==pick(0,127,7,m));
  }
  // Selection bias when rounding a continuous U across four indices.
  int rounded[4]{},bins[4]{};
  m.eachHit=true;
  for (int i=0;i<65536;++i) {
    m.grid=16*i+4;
    ++rounded[std::lround(3.*key(m)/4294967296.)];
    ++bins[pick(0,3,1,m)];
  }
  std::printf("Four chops, same keys: round=%d/%d/%d/%d vs equal bins=%d/%d/%d/%d\n",
     rounded[0],rounded[1],rounded[2],rounded[3],bins[0],bins[1],bins[2],bins[3]);
  for (auto v:bins) assert(std::abs(v-16384)<700);
  std::printf("Each cycle: stable across 1000 nominal trigger positions at fixed progress\n");
}

// A delayed hit may be cancelled. Only the matching launch updates history.
struct Ledger {
  std::array<Snapshot,N> last{};
  Snapshot pending{};
  U row=N;
  Wide ticket=0;
  void stage(U index,Snapshot next,Wide id) {
    assert(index<N && id && next.w.valid());
    row=index;pending=next;ticket=id;
  }
  void cancel() {ticket=0; row=N; pending={};}
  bool launch(Wide id,U revision) {
    if (!ticket || ticket!=id) return false;
    if (pending.revision!=revision) {cancel();return false;}
    last[row]=pending;
    cancel();return true;
  }
};
void snapshot() {
  Sample d(44100,1);
  auto& s=d.s;
  sampleSliceInitEven(&s,sliceModeEqual,128);
  Ledger ledger;
  std::array<Snapshot,N> expected{};
  std::array<uint8_t,16*N> bytes{};
  int n=0,cancelled=0,silent=0;
  for (U round=0;round<12;++round) {
    for (U i=0;i<N;++i) {
      Move m{2,i,i,N,31,round,128*round+i,1.,false,true,100};
      auto result=select(s,0,127,i,m);
      const auto w=freeChop(fromSample(s),{8000,120000},s.trimFirst,13317,m);
      if ((round+i)%7==0 && round) { ++silent;continue; }
      const Snapshot pending=i%2 ? Snapshot{31,w,0}:Snapshot{31,result.w,result.index+1};
      const Wide id=m.grid+1;
      ledger.stage(i,pending,id);
      assert(!ledger.launch(id-1,31));
      assert(ledger.last[i].w==expected[i].w);
      if ((round+i)%13==0 && round) {
        ledger.cancel();
        assert(!ledger.launch(id,31));
        ++cancelled;
      } else {
        assert(ledger.launch(id,31) && !ledger.launch(id,31));
        expected[i]=pending;
      }
    }
    const auto frozen=ledger.last;
    for (U i=0;i<N;++i) {
      const auto& held=frozen[i];
      auto p=bytes.data()+16*i;
      held.encode(p);
      const Snapshot restored=Snapshot::decode(p,16,31,s);
      assert(held.w.valid() && restored.w==expected[i].w && restored.chop==expected[i].chop);
      assert(!Snapshot::decode(p,15,31,s).w.valid());
      assert(!Snapshot::decode(p,16,32,s).w.valid());
      p[12]=255;
      assert(!Snapshot::decode(p,16,31,s).w.valid());
      ++n;
    }
  }
  ledger.stage(0,ledger.last[1],2000);
  assert(!ledger.launch(2000,32) && ledger.last[0].w==expected[0].w);
  std::printf("Fixture snapshots: %d row round trips, %d cancellations, %d rests, stale revision, bad index and truncation rejected\n",n,cancelled,silent);
}
// For free cuts this isolated fixture gives a private descriptor the exact
// bounds. Never allocate or swap descriptors like this on the audio thread.
std::vector<float> render(const InstrumentSample& src,Snapshot r,int pitch) {
  InstrumentSample copy=src;
  auto n=sampleDecodeSliceCount(src.slice);
  if (!r.chop) {
    copy.slice=0; copy.trimFirst=r.w.first;copy.trimLast=r.w.last;
    n=0;
  }
  SampleVoice voice{};
  voice.init(src.sampleRate);
  voice.configure(&copy,0,1,100,0,255,0,10000,0,-1,-1,-1,-1,-1,n,r.chop?r.chop-1:0,0,32);
  voice.noteOn({},pitch);
  assert(voice.playbackFrame()==r.w.first);
  // Long enough even at -12 semitones, plus fade.
  const U frames=2*r.w.length()+src.sampleRate/100;
  std::vector<float> data(2*frames);
  voice.render(data.data(),frames);
  assert(!voice.active());
  return data;
}

void audio() {
  int trials=0;
  for (U rate:{44100u,48000u,96000u}) for (U channels:{1u,2u}) {
    Sample d(rate,channels);
    auto& s=d.s;
    for (U count:{0u,8u,128u}) {
      if (count) sampleSliceInitEven(&s,sliceModeLazy,count);
      if (count) s.sliceBounds[count-1]+=29;
      for (U variant=0;variant<=(count?1u:0u);++variant) {
        const U explicitChop=variant?count:0;
        Move m{2,8,2,4,31,11,694,1.,false,true,100};
        auto w=explicitChop?fromSample(s,count,count-1):
          freeChop(fromSample(s),{s.trimFirst+300,s.trimLast-90},s.trimFirst,rate/6,m);
        assert(w.valid() && w.length()>300);
        Snapshot r{31,w,explicitChop};
        uint8_t bytes[16];
        r.encode(bytes);
        auto reloaded=Snapshot::decode(bytes,16,31,s);
        assert(r.w==reloaded.w);
        for (int pitch:{-1200,0,1200}) {
          const auto a=w.first*channels,b=w.last*channels;
          std::fill(d.pcm.begin(),d.pcm.end(),0);
          // Non-zero neighbours must not bleed in, even with interpolation.
          d.pcm[a-1]=30000;d.pcm[b]=30000;
          auto silent=render(s,r,pitch);
          for (auto v:silent) assert(v==0.f);
          d.pcm[a+136*channels]=14000;
          if (channels==2) d.pcm[a+136*channels+1]=-14000;
          auto data=render(s,r,pitch);
          assert(data==render(s,reloaded,pitch));
          int at=pitch<0?271:pitch==0?136:68;
          for (int k=0;k<2*at;++k) assert(data[k]==0.f);
          assert(data[2*at]>0 && (channels==1?data[2*at+1]>0:data[2*at+1]<0));
          ++trials;
        }
      }
    }
  }
  std::printf("Voice: %d renders with neighbour exclusion, impulse position and identical replay\n",trials);
}

// A deliberately wrong control reverts to the entire trim after 64 frames.
// Its out-of-range pulse would leak through a naive noteOn-only solution.
void tickRefresh() {
  Sample d(48000,1);
  auto cut=d.s;
  cut.trimFirst+=12000;
  cut.trimLast=cut.trimFirst+480;
  d.pcm[cut.trimLast+1]=16000;
  for (bool pin:{false,true}) {
    SampleVoice v{};v.init(48000);
    auto configure=[&](const InstrumentSample& s) {v.configure(&s,0,1,100,0,255,0,10000,0);};
    configure(cut);
    v.noteOn();
    float block[128]{};
    bool leaked=false;
    for (int k=0;k<12;++k) {
      if (k) configure(pin?cut:d.s);
      v.render(block,64);
      for (float x:block) if (x!=0.f) leaked=true;
    }
    assert(leaked==!pin);
  }
  std::printf("Tick refresh: unpinned control leaked next pulse; pinned source stayed silent\n");
}

void vectors(const char* path) {
  std::ofstream out(path);
  int cases=0;
  for (int mode=1;mode<=5;++mode) for (U j=0;j<4;++j)
    for (U cycle=0;cycle<6;++cycle) for (U step=0;step<32;++step)
      for (bool hit:{true,false}) for (int amount:{25,100}) {
        Move m{mode,j*4,j,4,31,cycle,16*step+4*j+cycle*512,
               (step<=16?step:32-step)/16.,step>16,hit,amount};
        out<<mode<<" "<<j<<" "<<cycle<<" "<<step<<" "<<hit<<" "<<amount<<" "
           <<pick(2,7,j*2,m)<<" "<<pick(100,97600,j*24000,m)<<"\n";
        ++cases;
      }
  assert(out.good());
  std::printf("Browser comparison vectors: %d\n",cases);
}
}
int main(int argc,char** argv) {
  assert(argc==2);
  bounds();selection();randomTest();snapshot();audio();tickRefresh();vectors(argv[1]);
}
