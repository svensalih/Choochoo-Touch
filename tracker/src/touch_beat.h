#pragma once
#include "touch_tempo_detect.h"
#include "sample_cut.h"
#include <chrono>
#include <future>
#include <memory>

namespace touch::beat {
enum State : uint8_t { Idle, Working, Suggested, Manual, Unclear, Short, Variable, Check, Estimate, Queued };
struct Draft {
  State state=Idle;
  bool anchored=false;
  bool pending() const { return state==Queued || state==Working; }
};
struct Result {
  uint32_t milliBpm=0,first=0;
  State state=Unclear;
};

// Search the dominant pulse phase on the worker, using the same weighted
// attacks as tempo::detect. This cannot tell a pickup from a true downbeat.
inline Result analyse(const tempo::Input& x,const std::atomic<bool>& stop) {
  std::array<tempo::detail::Hits,3> parts;
  auto r=tempo::detect(x,stop,&parts);
  Result out{0,x.first,Unclear};
  const bool estimate=r.state==tempo::State::estimate;
  if ((!estimate && r.state!=tempo::State::found) || !(r.bpm>=3 && r.bpm<=500)) {
    if (r.state==tempo::State::varies) out.state=Variable;
    if (r.state==tempo::State::shortClip) out.state=Short;
    return out;
  }
  out.milliBpm=uint32_t(std::lround(1000*r.bpm));
  out.state=estimate ? Estimate:Check;
  const double beat=60/r.bpm,gate=std::min(.025,.12*beat);
  tempo::detail::Hits hits;
  double total=0;
  for (int i=0;i<x.parts;++i) for (auto h:parts[i]) {
    h.time+=double(x.start[i]-x.first)/x.rate;
    total+=h.weight;
    hits.push_back(h);
  }
  if (hits.size()<4 || !total) return out;
  double best=0,offset=0;
  for (auto center:hits) {
    if (stop.load()) return {};
    double sum=0,w=0;
    for (auto h:hits) {
      const double d=std::remainder(h.time-center.time,beat);
      if (std::abs(d)>gate) continue;
      sum+=d*h.weight;
      w+=h.weight;
    }
    if (w>best) { best=w; offset=center.time+sum/w; }
  }
  if (best<.60*total) return out;
  for (auto h:hits) {
    if (h.time>=double(x.frames)/x.rate) break;
    const double d=std::remainder(h.time-offset,beat);
    if (std::abs(d)>gate) continue;
    out.first=x.first+uint32_t(std::clamp(std::llround((h.time-d)*x.rate),0ll,
                                         static_cast<long long>(x.last-x.first-1)));
    if (!estimate) out.state=Suggested;
    break;
  }
  return out;
}

// One private, bounded snapshot at a time. Never destroy a running future
// on a tap, and never let a late result overwrite an explicit edit.
class Worker {
  std::future<Result> pending;
  std::shared_ptr<std::atomic<bool>> stop;
  std::shared_ptr<tempo::Input> input;
 public:
  int slot=-1,phrase=-1;
  uint32_t signature=0;
  bool busy() const { return pending.valid(); }
  void cancel() { if (stop) stop->store(true); }
  void start(const InstrumentSample& s,int id,int index,uint32_t source) {
    if (busy()) return;
    slot=index; phrase=id; signature=source;
    input=std::make_shared<tempo::Input>(tempo::Input::copy(s));
    stop=std::make_shared<std::atomic<bool>>(false);
    pending=std::async(std::launch::async,[x=input,flag=stop]{return analyse(*x,*flag);});
  }
  bool finish(const InstrumentSample* s,BeatSource& b,Draft& draft) {
    if (!busy() || pending.wait_for(std::chrono::seconds(0))!=std::future_status::ready) return false;
    const auto result=pending.get();
    const bool waiting=draft.state==Working && b.source==signature;
    const bool valid=waiting && s && !stop->load() && input->matches(*s);
    stop.reset();
    input.reset();
    if (valid) {
      // A retry without a pulse must not erase a tempo the user entered.
      if (result.milliBpm) {
        b.milliBpm=result.milliBpm;
        if (!draft.anchored) b.first=result.first;
      }
      draft.state=result.state;
    } else if (waiting) draft.state=Idle;
    return true;
  }
};
} // namespace touch::beat
