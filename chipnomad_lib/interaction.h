#pragma once
#include "project.h"
#include "phrase_evolve.h"
#include <algorithm>
#include <atomic>

// One writer (touch), one reader (audio). Only the packed editor request
// crosses threads. Playback history belongs to an individual receiver.
class InteractionEngine {
  struct Memory {
    double peak=0, phase=1;
    uint8_t source=0, level=0, decision=0;
    double current() const { return peak*(1.-phase); }
    void select(int next) {
      if (source==next) return;
      *this={};
      source=uint8_t(next);
    }
  };
  struct Attack {
    int frame=-1;
    float level=0, gain=1;
  };
  static constexpr int count=PROJECT_MAX_TRACKS;
  static constexpr uint32_t commitBit=1u<<24, bypassBit=1u<<23;
  static_assert(std::atomic<uint32_t>::is_always_lock_free);
  std::atomic<uint32_t> request{0};
  Memory saved[count]{}, preview{};
  Attack hits[count]{};
  // Separate selection: explicit Slice is eligible here. Never alter the
  // group that ranks a phrase's own Evolve Activity or Follow Velocity.
  EvolveGroup order[count]{};
  int target=-1, frames=1;
  unsigned active=0;
  InteractionLink draft{};
  bool bypass=false;

  static InteractionLink decode(uint32_t word) {
    return {uint8_t(word&15),uint8_t((word>>4)&127),uint8_t((word>>11)&7),uint8_t((word>>14)&1)};
  }
  static int receiver(uint32_t word) { return int((word>>16)&15)-1; }
  static bool valid(const GrooveSettings& g,int t,InteractionLink link,int n) {
    return link.source && link.amount<=100 && link.recovery<=4 && link.activity<=1 && g.canInteract(t,link.source,n);
  }
  // Snapshot both schedules before evaluating either. At equal frame
  // offsets the source contributes to the target, independent of track order.
  float follow(Memory& memory,InteractionLink link,bool dry,const Attack& src,const Attack& dst) const {
    const double step=1./(frames*double(6u<<link.recovery)); // 24 ticks/beat
    int cursor=0;
    auto advance=[&](int frame) {
      memory.phase=std::min(1.,memory.phase+(frame-cursor)*step);
      cursor=frame;
    };
    float gain=1.f;
    auto read=[&] {
      advance(dst.frame);
      if (!dry) gain=float(1.-.01*link.amount*memory.current());
      memory.level=uint8_t(1+int(100.f*gain+.5f));
    };
    if (dst.frame>=0 && (src.frame<0 || dst.frame<src.frame)) read();
    if (src.frame>=0) {
      advance(src.frame);
      const double residual=memory.current();
      memory.peak=residual+.5*src.level*(1.-residual);
      memory.phase=0;
      if (dst.frame>=src.frame) read();
    }
    advance(frames);
    return gain;
  }
 public:
  // 0 = no hit yet. Otherwise the most recent remaining percentage + 1.
  uint8_t last[count]{}, decisions[count]{};
  void invalidate() {
    for (auto& group:order) group.phrase=-1;
  }
  InteractionLink effective(const GrooveSettings& g,int t) const {
    return target==t ? draft:g.interaction[t];
  }
  // Inspect a copy of the memory with both resolved offsets. Only finish()
  // advances the real memory, once, even when the target is left at rest.
  bool rests(Project& p,int t,int id,int row,int offset,bool protect,
             int sourceOffset,int volume,float sourceGain) {
    auto link=effective(p.grooveSettings,t);
    auto& history=target==t ? preview:saved[t];
    auto& group=order[t];
    if (group.phrase!=id) {
      group={};
      group.phrase=id;
      const auto& ph=p.phrases[id];
      const int limit=ph.cycle && ph.cycle<ph.steps() ? ph.cycle:ph.steps();
      for (int i=0;i<limit;++i) {
        const auto& item=ph.rows[i];
        if (!evolveStartEligible(p,item)) continue;
        group.position[i]=uint8_t(++group.count);
        group.volume[i]=uint8_t(item.volume);
      }
      group.rank(EvolveSettings{},0);
    }
    bool rest=false;
    if (group.count>=2 && group.position[row] && !protect) {
      Memory snapshot=history;
      Attack src;
      if (volume>0 && sourceOffset>=0 && sourceOffset<frames)
        src={sourceOffset,std::clamp(volume*sourceGain/PHRASE_VOLUME_MAX,0.f,1.f),sourceGain};
      const double reduction=1.-follow(snapshot,link,false,src,Attack{offset,1,1});
      // Resolve half boundaries in hundredths of a percentage point.
      const int units=int(reduction*10000.+.5);
      const int n=std::min(group.count-1,(group.count*units+5000)/10000);
      rest=group.restOrder[row]<=n;
    }
    history.decision=group.count<2 ? InteractionLink::needTwo:
                     rest ? InteractionLink::rest:InteractionLink::played;
    return rest;
  }

  void edit(int t,InteractionLink link,bool dry,bool apply) {
    const uint32_t word=t<0 || t>=count || link.source>count || link.amount>100 || link.recovery>4 || link.activity>1
      ? 0u:uint32_t(link.source) | (uint32_t(link.amount)<<4) | (uint32_t(link.recovery)<<11) |
        (uint32_t(link.activity)<<14) | (uint32_t(t+1)<<16) | (dry ? bypassBit:0u) | (apply ? commitBit:0u);
    request.store(word,std::memory_order_release);
  }
  uint32_t publication() const {
    const auto value=request.load(std::memory_order_acquire);
    return value&commitBit ? value:0;
  }
  // Only a published snapshot may finish Apply. Cancel just drops the
  // overlay. The original memory has been running in parallel throughout.
  void published(uint32_t word,const GrooveSettings& g) {
    if (!word) return;
    const int t=receiver(word);
    auto link=decode(word);
    if (t==target && link==g.interaction[t] && preview.source==link.source)
      saved[t]=preview;
    request.compare_exchange_strong(word,0,std::memory_order_acq_rel);
  }
  void reset() {
    for (auto& m:saved) m={};
    for (auto& v:last) v=0;
    for (auto& v:decisions) v=0;
    invalidate();
    preview={};
    target=-1;
    active=0;
  }
  uint8_t begin(const Project& p,int length) {
    const auto& g=p.grooveSettings;
    const auto word=request.load(std::memory_order_acquire);
    const int next=receiver(word);
    draft=decode(word);
    bypass=word&bypassBit;
    frames=std::max(1,length);
    active=0;
    for (int t=0;t<count;++t) {
      auto link=g.interaction[t];
      if (!valid(g,t,link,p.tracksCount)) link={};
      saved[t].select(link.source);
      if (link.source) active|=(1u<<t)|(1u<<(link.source-1));
      last[t]=saved[t].level;
    }
    if (next!=target) preview={};
    target=next;
    if (target>=0 && target<p.tracksCount) {
      if (!valid(g,target,draft,p.tracksCount)) draft={};
      if (draft.source && preview.source!=draft.source) preview=saved[target];
      preview.select(draft.source);
      if (draft.source) active|=(1u<<target)|(1u<<(draft.source-1));
      last[target]=preview.level;
    } else target=-1;
    if (active) for (auto& hit:hits) hit={};
    uint8_t mask=0;
    for (int t=0;t<count;++t) {
      auto link=effective(g,t);
      auto& m=t==target ? preview:saved[t];
      decisions[t]=m.decision;
      if (link.activity && m.source && link.amount && !(t==target && bypass))
        mask|=1u<<t;
    }
    return mask;
  }
  bool listens(int t) const { return t>=0 && t<count && (active&(1u<<t)); }
  void collect(int t,int delay,int volume,float gain,float sourceGain) {
    if (volume<=0 || delay<0 || delay>=frames) return;
    hits[t]={delay,std::clamp(volume*sourceGain/PHRASE_VOLUME_MAX,0.f,1.f),gain};
  }
  template<class Stage> void finish(const GrooveSettings& g,Stage stage) {
    if (!active) return;
    for (int t=0;t<count;++t) {
      float factor=1.f;
      const auto link=g.interaction[t];
      if (saved[t].source)
        factor=follow(saved[t],link,link.activity,hits[saved[t].source-1],hits[t]);
      if (t==target) {
        factor=draft.source ? follow(preview,draft,bypass || draft.activity,hits[draft.source-1],hits[t]):1.f;
        last[t]=preview.level;
      } else last[t]=saved[t].level;
      auto& history=t==target ? preview:saved[t];
      if (hits[t].frame>=0 && effective(g,t).activity &&
          (!effective(g,t).amount || (t==target && bypass))) history.decision=InteractionLink::played;
      decisions[t]=history.decision;
      if (hits[t].frame>=0 && factor!=1.f) stage(t,hits[t].gain*factor);
    }
  }
};
