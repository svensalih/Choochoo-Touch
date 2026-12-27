#pragma once
#include "chipnomad_lib.h"
#include <algorithm>
#include <cmath>
#include <cstring>

// Playback-owned history. Count the source row's opportunities, including a
// short or long seam where a non-divisible Cycle restarts. A microtimed hit
// still belongs to exactly one nominal step.
inline double memoryTurns(const Phrase& ph,int pos,uint64_t delta) {
  const int length=ph.steps();
  const int c=ph.cycle && ph.cycle<length ? ph.cycle:length;
  if (ph.continueCycle || length%c==0) return double(delta)/c;
  const int first=pos%c, count=1+(length-1-first)/c;
  const int last=first+(count-1)*c, seam=length-last+first;
  const uint64_t end=pos+delta;
  const int i=int(end%length);
  const double turns=double(end/length)*count-pos/c;
  if (i<first) return turns+double(i-first)/seam;
  if (i>=last) return turns+count-1+double(i-last)/seam;
  return turns+double(i-first)/c;
}

class PhraseMemory {
  // At most one eligible, monophonic attack per track and nominal step.
  // Even the slowest row heals after (1+16)*128 steps. One ring per
  // track bounds the cost without a dense tracks x phrases x steps bank.
  static constexpr int slots=4096;
  static_assert(slots>17*PHRASE_STEPS);
  struct Charge {
    uint64_t when=0;
    float load=0, paid=0;
    uint8_t pos=0, heard=0, level=0;
    bool resume=false;
    float missed(const Phrase& ph,uint64_t now) const {
      return now<=when ? 0.f:float(std::max(0.,memoryTurns(ph,pos,now-when)-1.));
    }
    float read(const Phrase& ph,uint64_t now,int healing) const {
      if (!load || resume) return load;
      return std::max(0.f,load-std::max(0.f,missed(ph,now)-paid)/(1u<<healing));
    }
    float hit(const Phrase& ph,const EvolveSettings& e,int row,uint64_t now,int position) {
      if (!e.memory || !e.selected(row)) return 1.f;
      const float prior=e.frozen ? e.heldLoad[row]/240.f:read(ph,now,e.healing);
      when=now;
      pos=uint8_t(position);
      paid=0;
      heard=uint8_t(std::lround(240*prior));
      resume=e.frozen;
      load=e.frozen ? prior:std::min(1.f,prior+.25f);
      const float gain=e.memoryGain(prior);
      level=uint8_t(std::lround(100.f*gain));
      return gain;
    }
    void edit(const Phrase& ph,const EvolveSettings& from,const EvolveSettings& to,int row,uint64_t now) {
      if (!from.memory || !from.selected(row) || !to.memory || !to.selected(row)) { *this={}; return; }
      if (from.healing!=to.healing && !to.frozen && !resume && load) {
        load=read(ph,now,from.healing);
        paid=missed(ph,now);
      }
    }
  };
  struct Entry {
    Charge saved,trial;
    uint16_t phrasePlusOne=0,next=0;
    uint8_t row=0;
  };
  struct Track {
    Entry entries[slots+1]{};
    uint16_t head[PROJECT_MAX_PHRASES]{};
    uint64_t last=0;
    int recent=-1;
    // Lists have at most one element per source row. Never scan other
    // phrases on a trigger. The ring overwrites only expired entries.
    uint16_t& find(int id,int row) {
      auto* ref=&head[id];
      while (*ref && entries[*ref].row!=row) ref=&entries[*ref].next;
      return *ref;
    }
    Entry& touch(int id,int row,uint64_t now) {
      auto& ref=find(id,row);
      Entry item{};
      if (ref) {
        auto& old=entries[ref];
        item=old;
        ref=old.next;
        old.phrasePlusOne=0;
      }
      const uint16_t slot=1+now%slots;
      auto& out=entries[slot];
      if (out.phrasePlusOne) {
        auto& prev=find(out.phrasePlusOne-1,out.row);
        if (prev==slot) prev=out.next;
      }
      out=item;
      out.phrasePlusOne=id+1; out.row=row;
      out.next=head[id]; head[id]=slot;
      last=now; recent=id;
      return out;
    }
  } tracks[PROJECT_MAX_TRACKS]{};
  // Unfreeze is a one-shot handoff, even on tracks that have not played
  // this row yet. Keep one shared load and one bit per track. The history
  // ring may expire while a row is resting, so the handoff lives outside it.
  struct Handoff {
    static_assert(PROJECT_MAX_TRACKS<=8);
    uint8_t load[PHRASE_STEPS]{}, unread[PHRASE_STEPS]{};
    bool active=false;
    void edit(const EvolveSettings& from,const EvolveSettings& to) {
      if (!from.memory || !to.memory || to.frozen) { active=false; return; }
      if (from.frozen) {
        active=true;
        for (int i=0;i<PHRASE_STEPS;++i) {
          load[i]=from.heldLoad[i];
          unread[i]=from.selected(i) && to.selected(i) ? (1u<<PROJECT_MAX_TRACKS)-1:0;
        }
      } else if (active && memcmp(from.mask,to.mask,sizeof(from.mask))) {
        for (int i=0;i<PHRASE_STEPS;++i) if (!to.selected(i)) unread[i]=0;
      }
    }
    float hit(Charge& c,int t,const Phrase& ph,const EvolveSettings& e,int row,uint64_t now,int pos) {
      if (active && (unread[row] & (1u<<t)) && e.memory && e.selected(row)) {
        c.load=load[row]/240.f;
        c.resume=true;
        unread[row]&=~(1u<<t);
      }
      return c.hit(ph,e,row,now,pos);
    }
  } handoff[PROJECT_MAX_PHRASES]{}, trialHandoff{};
  int preview=-1;
  EvolveSettings original{};
  static bool same(const EvolveSettings& a,const EvolveSettings& b) {
    return a.memory==b.memory && a.healing==b.healing && a.frozen==b.frozen &&
      !memcmp(a.mask,b.mask,sizeof(a.mask)) && !memcmp(a.heldLoad,b.heldLoad,sizeof(a.heldLoad));
  }
  static bool changed(const Project& old,const Project& next,int id,int i) {
    const auto& a=old.phrases[id]; const auto& b=next.phrases[id];
    if (a.steps()!=b.steps() || a.cycle!=b.cycle || a.continueCycle!=b.continueCycle) return true;
    const auto& x=a.rows[i]; const auto& y=b.rows[i];
    if (x.note!=y.note || x.instrument!=y.instrument || x.instrument>=PROJECT_MAX_INSTRUMENTS)
      return true;
    for (int k=0;k<3;++k)
      if (x.fx[k].command!=y.fx[k].command || x.fx[k].value!=y.fx[k].value) return true;
    const auto& u=old.instruments[x.instrument]; const auto& v=next.instruments[x.instrument];
    if (u.type!=InstrumentType::Sample || v.type!=InstrumentType::Sample) return true;
    const auto& s=u.chip.sample; const auto& t=v.chip.sample;
    return s.data!=t.data || s.start!=t.start || s.end!=t.end || s.slice!=t.slice ||
      s.trimFirst!=t.trimFirst || s.trimLast!=t.trimLast ||
      (s.slice && memcmp(s.sliceBounds,t.sliceBounds,sizeof(s.sliceBounds)));
  }
 public:
  void begin() {
    for (auto& h:handoff) h.active=false;
    trialHandoff.active=false;
    for (auto& t:tracks) {
      std::fill_n(t.head,PROJECT_MAX_PHRASES,0);
      t.last=0; t.recent=-1;
    }
  }
  void audition(int id,const Phrase& before,const Phrase& next,const PlaybackState& playback) {
    const auto& a=before.evolve;
    const auto& b=next.evolve;
    if (!a.memory && !b.memory && preview!=id) return;
    const bool opening=preview!=id;
    if (opening) { preview=id; original=a; trialHandoff=handoff[id]; }
    trialHandoff.edit(a,b);
    for (int t=0;t<PROJECT_MAX_TRACKS;++t) {
      auto& bank=tracks[t];
      for (int n=bank.head[id];n;n=bank.entries[n].next) {
        auto& item=bank.entries[n];
        if (opening) item.trial=item.saved;
        item.trial.edit(next,a,b,item.row,playback.tracks[t].gridStep);
      }
    }
  }
  void reconcile(const Project& before,const Project& next,int auditionId,const PlaybackState& playback,int applied=-1) {
    if (auditionId>=0) audition(auditionId,before.phrases[auditionId],next.phrases[auditionId],playback);
    for (int id=0;id<PROJECT_MAX_PHRASES;++id) {
      if (id==auditionId) continue;
      const auto& a=before.phrases[id].evolve;
      const auto& b=next.phrases[id].evolve;
      if (!a.memory && !b.memory && id!=preview) continue;
      const bool cancel=id==preview && id!=applied && same(original,b);
      auto& h=handoff[id];
      if (!cancel) {
        if (id==preview) h=trialHandoff;
        h.edit(a,b);
      }
      if (h.active) for (int row=0;row<PHRASE_STEPS;++row)
        if (h.unread[row] && changed(before,next,id,row)) h.unread[row]=0;
      for (int t=0;t<PROJECT_MAX_TRACKS;++t) {
        auto& bank=tracks[t];
        for (int n=bank.head[id];n;n=bank.entries[n].next) {
          auto& item=bank.entries[n];
          if (changed(before,next,id,item.row)) item.saved={};
          else if (!cancel) {
            if (id==preview) item.saved=item.trial;
            item.saved.edit(next.phrases[id],a,b,item.row,playback.tracks[t].gridStep);
          }
        }
      }
    }
    if (auditionId!=preview) preview=-1;
  }
  bool listens(int id,const EvolveSettings& e,int row) const {
    return (e.memory && e.selected(row)) || (preview==id && original.memory && original.selected(row));
  }
  float trigger(int t,int id,const Phrase& ph,int row,int pos,uint64_t now) {
    auto& item=tracks[t].touch(id,row,now);
    if (preview!=id) return handoff[id].hit(item.saved,t,ph,ph.evolve,row,now,pos);
    // Keep the original running for Cancel, independently of the audition.
    handoff[id].hit(item.saved,t,ph,original,row,now,pos);
    return trialHandoff.hit(item.trial,t,ph,ph.evolve,row,now,pos);
  }
  void publish(int t,const Project& p,EvolveReading& status) const {
    const int id=status.phrasePlusOne-1;
    if (id<0 || id>=PROJECT_MAX_PHRASES) return;
    const auto& e=p.phrases[id].evolve;
    if (!e.memory) return;
    const auto& bank=tracks[t];
    if (e.frozen) memcpy(status.memoryLoad,e.heldLoad,sizeof(status.memoryLoad));
    for (int n=bank.head[id];n;n=bank.entries[n].next) {
      const auto& item=bank.entries[n];
      const auto& c=preview==id ? item.trial:item.saved;
      if (!e.selected(item.row)) continue;
      if (!e.frozen) status.memoryLoad[item.row]=c.heard;
      if (bank.recent==id && c.when==bank.last && (c.load || c.resume)) {
        status.memoryRow=item.row+1;
        status.memoryLevel=c.level; // Level at noteOn, independent of later slider edits.
      }
    }
    // A second Freeze before the first hit must preserve pending rows too.
    const auto& h=preview==id ? trialHandoff:handoff[id];
    if (h.active && !e.frozen) for (int i=0;i<PHRASE_STEPS;++i)
      if (h.unread[i] & (1u<<t)) status.memoryLoad[i]=h.load[i];
  }
};
