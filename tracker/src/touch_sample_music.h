#pragma once
#include "touch_beat.h"
#include "touch_key_detect.h"

// Only the UI thread reads the project and the cache. A worker owns bounded
// snapshots, never a pointer into a live instrument.
namespace touch::source {
inline uint32_t identity(const InstrumentSample& s) {
  if (!s.data || !s.frameCount || (s.channels!=1 && s.channels!=2) ||
      s.sampleRate<8000 || s.sampleRate>192000 || s.start>=s.end) return 0;
  const auto a=sampleFirst(s),z=sampleLast(s);
  if (a>=z || z>s.frameCount) return 0;
  // Relocating a project, chopping and tuning do not change the analysed
  // material. An edit of the trim window does. Also check the full worker
  // snapshots once when accepting a result.
  uint32_t code=2166136261u;
  auto mix=[&](uint32_t x){code=(code^x)*16777619u;};
  mix(s.sampleRate); mix(s.frameCount); mix(s.channels); mix(a); mix(z);
  for (int j=0;j<64;++j) {
    const auto i=size_t(a+uint64_t(z-a-1)*j/63)*s.channels;
    for (int c=0;c<s.channels;++c) mix(uint16_t(s.data[i+c]));
  }
  return code ? code:1;
}

inline EvolveKey keyOf(uint32_t n) {
  if (!n || n>24) return {};
  return {uint8_t((n-1)%12),uint8_t(n>12 ? EvolveKey::Minor:EvolveKey::Major),0};
}
inline uint32_t keyCode(EvolveKey k) {
  if (k.root>=12 || (k.scale!=EvolveKey::Minor && k.scale!=EvolveKey::Major)) return 0;
  return k.root+1u+(k.scale==EvolveKey::Minor ? 12u:0u);
}
struct Result {
  SampleMusic data{};
  beat::State pulse=beat::Idle;
  music::State tonality=music::State::shortClip;
  bool saved=false;
};
inline Result defaults(const InstrumentSample& s,uint32_t id) {
  if (id && s.music.valid() && s.music.source==id && s.music.first>=sampleFirst(s) && s.music.first<sampleLast(s))
    return {s.music,beat::Manual,music::State::suggest,true};
  return {{id,id ? sampleFirst(s):0,0,0}};
}

class Library {
  struct Input {
    tempo::Input pulse;
    music::Input key;
    std::atomic<bool> stop{false};
  };
  std::shared_ptr<Input> active;
  std::future<Result> job;
  Result entries[PROJECT_MAX_INSTRUMENTS]{};
  int target=-1;
  uint32_t signature=0;
 public:
  bool working(int slot,uint32_t id) const {
    return active && !active->stop && target==slot && signature==id;
  }
  void reset() {
    if (active) active->stop=true;
    for (auto& r:entries) r={};
  }
  Result get(int slot,const InstrumentSample& s) const {
    const auto id=identity(s);
    auto value=defaults(s,id);
    if (!value.saved && id && slot>=0 && slot<PROJECT_MAX_INSTRUMENTS && entries[slot].data.source==id)
      value=entries[slot];
    return value;
  }
  // Returns true only for a newly published estimate. No automatic scan
  // writes metadata, marks projects dirty or changes playback.
  bool poll(const Project& p) {
    if (!active || job.wait_for(std::chrono::seconds(0))!=std::future_status::ready) return false;
    auto input=std::move(active);
    Result result;
    try { result=job.get(); }
    catch (...) { result.data={signature,0,0,0}; result.pulse=beat::Unclear; }
    const auto& inst=p.instruments[target];
    if (input->stop || inst.type!=InstrumentType::Sample) return false;
    const auto& s=inst.chip.sample;
    if (identity(s)!=signature || (input->pulse.rate && !input->pulse.matches(s)) ||
        (input->key.count && !input->key.matches(s))) return false;
    if (result.data.first<sampleFirst(s) || result.data.first>=sampleLast(s)) result.data.first=sampleFirst(s);
    entries[target]=result;
    return true;
  }
  void retry(int slot) { entries[slot]={}; }
  Result detected(int slot) const { return entries[slot]; }
  void request(int slot,const InstrumentSample& s,bool force=false) {
    if (slot<0 || slot>=PROJECT_MAX_INSTRUMENTS) return;
    auto data=get(slot,s);
    const auto id=data.data.source;
    if (!id || (!force && (data.saved || data.pulse!=beat::Idle))) return;
    if (force) data={{id,sampleFirst(s),0,0}};
    if (active) {
      if (!working(slot,id)) active->stop=true;
      return;
    }
    const uint32_t first=sampleFirst(s);
    if (sampleLast(s)-first<s.sampleRate*3/2) {
      data.pulse=beat::Short;
      entries[slot]=data;
      return;
    }
    target=slot;
    signature=id;
    try {
      auto input=std::make_shared<Input>();
      input->pulse=tempo::Input::copy(s);
      input->key=music::Input::copy(s);
      job=std::async(std::launch::async,[input,id,first] {
        auto beatResult=beat::analyse(input->pulse,input->stop);
        auto key=music::detect(input->key,input->stop);
        return Result{{id,beatResult.milliBpm ? beatResult.first:first,beatResult.milliBpm,
                       key.count ? keyCode(key.choices[key.preferred]):0u},beatResult.state,key.state};
      });
      active=std::move(input);
    } catch (...) {
      data.pulse=beat::Unclear;
      entries[slot]=data;
    }
  }
};
inline Library library;

// An existing phrase owns its time grid. Explicit Detect, a manual anchor
// and local BPM always take precedence over a new source suggestion.
inline bool borrow(const Result& value,BeatSource& b,beat::Draft& d,bool replace=false) {
  if (!b.source || !value.data.milliBpm || (!replace && (b.valid() || d.state!=beat::Idle))) return false;
  b.milliBpm=value.data.milliBpm;
  if (!d.anchored || replace) {
    b.first=value.data.first;
    d.anchored=value.saved;
  }
  d.state=value.pulse;
  return true;
}
} // namespace touch::source
