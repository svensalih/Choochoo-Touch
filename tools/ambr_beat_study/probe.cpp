#include "grid.h"
#include "tempo_fixture.h"
#include <cassert>
#include <cstdio>
using namespace beatStudy;
using tempo_fixture::Signal;
using namespace touch::tempo;

static void periods() {
  const std::atomic<bool> stop(false);
  unsigned trials=0,tempoOK=0,phaseOK=0;
  double maxError=0,maxMs=0,maxEnd=0;
  for (int rate:{8000,22050,44100,48000,96000,192000})
    for (double bpm:{60.,80.,86.4,120.,127.35,172.7})
      for (double lead:{0.,.137,.811}) {
        Signal s(rate,10,lead==0?1:2);
        s.pulses(bpm,lead);
        const auto x=Input::copy(s.s);
        const auto result=detect(x,stop);
        const auto h=phase(x,result.bpm);
        ++trials;
        maxError=std::max(maxError,std::abs(result.bpm-bpm));
        tempoOK+=std::abs(result.bpm-bpm)<.1;
        if (h) {
          const double error=1000*(h->phase-lead);
          phaseOK+=std::abs(error)<5;
          maxMs=std::max(maxMs,std::abs(error));
          maxEnd=std::max(maxEnd,std::abs(error+32*60000*(1/result.bpm-1/bpm)));
        }
      }
  printf("Steady 10 s, 6 rates x 6 tempi x 3 starts: %u/%u within 0.1 BPM, %u/%u within 5 ms\n",tempoOK,trials,phaseOK,trials);
  printf("Worst BPM error %.5f, first pulse %.3f ms, extrapolated after 32 beats %.3f ms\n",maxError,maxMs,maxEnd);
  assert(tempoOK==trials && phaseOK==trials);
  auto show=[&](const char* test,Signal& s) {
    auto x=Input::copy(s.s);
    auto r=detect(x,stop);
    auto h=phase(x,r.bpm);
    const char* names[]={"short","unclear","varies","found"};
    printf("%-22s %-8s %7.3f BPM   ",test,names[int(r.state)],r.bpm);
    if (h) printf("guess %.2f ms (support %.1f%%)\n",1000*h->phase,100*h->support);
    else puts("manual");
    return r;
  };
  Signal a(44100,43,2);
  a.pulses(86.4,.137);
  auto t=show("43 s / 3 excerpts",a);
  auto hint=phase(Input::copy(a.s),t.bpm);
  assert(hint && std::abs(hint->phase-.137)<.005);
  a.s.trimFirst=4410; a.s.trimLast=a.s.frameCount;
  t=show("trim 100 ms",a);
  hint=phase(Input::copy(a.s),t.bpm);
  assert(hint && std::abs(hint->phase-.037)<.005);
  Signal b(44100,12);
  b.pulses(80,.137);
  b.pulses(80,.512);
  show("80 + even offbeats",b);
  assert(!phase(Input::copy(b.s),80));
  Signal c(44100,12);
  c.pulses(120,.137,6);
  c.pulses(90,6.137,12);
  assert(show("120 then 90",c).state==State::varies);
  Signal silent(44100,4),shortOne(8000,1.4);
  assert(!show("silence",silent).bpm);
  assert(!show("short",shortOne).bpm);
  Signal w(44100,12);
  w.pulses(120,.137,12,10000,.014);
  w.noise(550);
  show("120 / jitter + noise",w);
  Signal pickup(44100,12);
  pickup.pulses(120,.137,.45,5000);
  pickup.pulses(120,.637);
  show("pickup / bar at 637",pickup);
}

// Exact 4-bar inputs with leading silence. Compare strict and tolerant
// end policies, separately from arbitrary From/To selections.
static void ending() {
  int trials=0,strict=0,tolerant=0;
  const std::atomic<bool> stop(false);
  for (int rate:{8000,44100,48000,96000}) for (double bpm:{80.,86.4,120.,127.35,172.7})
    for (double lead:{0.,.137,.811}) {
      Signal s(rate,lead+16*60/bpm);
      s.pulses(bpm,lead);
      auto x=Input::copy(s.s);
      auto r=detect(x,stop);
      auto h=phase(x,r.bpm);
      assert(h && std::abs(r.bpm-bpm)<.1);
      Lattice l{U(std::lround(h->phase*rate)),U(rate),U(std::lround(r.bpm*1000)),16};
      auto whole=Window{0,s.s.frameCount};
      auto n=l.candidates(whole).count();
      strict+=n==4;
      auto k=l.frame(n+1);
      if (k>whole.last && k-whole.last<=U(rate/200) && l.frame(n)<whole.last) {
        Window final{U(l.frame(n)),whole.last};
        assert(final.valid() && final.last<=s.s.frameCount);
        ++n;
      }
      tolerant+=n==4;
      ++trials;
    }
  printf("Four complete bars retained: strict %d/%d, allow up to 5 ms shorter at file end %d/%d\n",strict,trials,tolerant,trials);
  assert(tolerant>=strict);
}

static void geometry() {
  int trials=0;
  for (U sr:{8000,22050,44100,48000,96000,192000})
    for (U bpm:{3000,40000,80000,86400,120000,127350,172700,500000})
      for (U u:{1,2,4,8,16,32}) {
        Lattice l{371,sr,bpm,u};
        for (Window w: {Window{0,370},Window{371,sr*3},Window{sr+123,sr*60},Window{0,UINT32_MAX},Window{UINT32_MAX-90000,UINT32_MAX}}) {
          auto r=l.candidates(w);
          const auto ref=[&](U i) {return 371+Wide(std::llround(i*15000.L*sr*u/bpm));};
          if (!r.count()) {
            U first=w.first<=371?0:U((w.first-371)*static_cast<long double>(bpm)/(15000.L*sr*u));
            while (ref(first)<w.first) ++first;
            assert(ref(first+1)>w.last);
          } else {
            assert(ref(r.first)>=w.first && ref(r.end)<=w.last);
            assert(!r.first || ref(r.first-1)<w.first);
            assert(ref(r.end+1)>w.last);
            for (U i:{r.first,r.first+r.count()/2,r.end}) assert(l.frame(i)==ref(i));
          }
          ++trials;
        }
      }
  Lattice l{0,48000,120000,4};
  assert(l.candidates({0,96000}).count()==4);
  assert(l.candidates({1,95999}).count()==2);
  assert(!l.candidates({0,23999}).count());
  assert(l.candidates({0,48000*180}).count()==360);
  assert((!Lattice{0,48000,0,4}.candidates({0,96000}).count()));
  printf("Geometry %d cases plus exact end, one frame short, no tempo, 360 regions. No cumulative frame error.\n",trials);
  Lattice exact{0,44100,127350,4},rounded{0,44100,127400,4};
  printf("127.35 BPM / 512 beats: vs 127.4 BPM %.3f ms, vs repeated rounded frames %.3f ms\n",
    (double(exact.frame(512))-rounded.frame(512))/44.1,(double(exact.frame(512))-512*exact.frame(1))/44.1);
}

static void choices() {
  const Window area{0,48000*16};
  int trials=0;
  for (int mode=1;mode<=5;++mode) for (U unit:{1,2,4,8,16,32}) {
    Lattice l{0,48000,120000,unit};
    for (U amount:{10,50,100}) for (U p:{0,25,100}) {
      U prev=UINT32_MAX;
      for (U i=0;i<256;++i) {
        Move m{mode,(i%4)*4,i%4,4,31,i/16,i*24,p/100.,false,mode==2,int(amount)};
        auto w=l.choose(area,m,prev);
        assert(w==l.choose(area,m,prev) && w.valid() && w.last<=area.last);
        assert(w.first%(unit*6000)==0 && w.length()==unit*6000);
        if (!p) assert(w.first==0);
        if (p==100 && amount==100 && mode==2) assert(w.first!=prev);
        prev=w.first;
        ++trials;
      }
    }
  }
  printf("Five motions, six grids, three amounts, three phases: %d deterministic windows\n",trials);
}

static void playback() {
  Signal s(48000,3);
  auto& a=s.s;
  a.sustain=255; a.filterCutoffHz=10000;
  const Lattice l{6576,48000,120000,4};
  PhraseRow row{};
  for (int cents:{0,1200,-1200}) {
    auto first=U(l.frame(1)),last=U(l.frame(2));
    s.add(first-1,24000);s.add(last,24000);
    SampleCut held{first,last,sampleMotion::signature(a,row)};
    assert(sampleMotion::matches(a,row,held));
    SampleVoice v{};v.init(48000);
    v.configure(&a,0,1,100,0,255,0,10000,0);
    v.noteOn({},cents,held);
    assert(v.playbackFrame()==first);
    U frames=(last-first)*(cents<0?2:1)/(cents>0?2:1);
    std::vector<float> out((frames+512)*2);
    v.render(out.data(),frames-1);
    assert(v.active() && v.playbackFrame()<last);
    v.render(out.data()+2*(frames-1),513);
    assert(!v.active() && v.playbackFrame()>=last);
    for (float x:out) assert(x==0);
    printf("Voice %+d cents: %u frames before tail, no outside impulses\n",cents,frames);
    a.trimFirst=first+1; a.trimLast=a.frameCount;
    assert(!sampleMotion::matches(a,row,held));
    a.trimFirst=a.trimLast=0;
  }
}
int main() { periods(); ending(); geometry(); choices(); playback(); }
