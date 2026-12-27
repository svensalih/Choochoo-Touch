#pragma once
#include "playback_internal.h"
#include <algorithm>
#include <atomic>
#include <cmath>

// One editor, one audio thread. The editor owns the request and reads the
// take only after completion. The audio thread never writes project data.
class PhrasePrint {
public:
  enum Status { Aborted=-4, Changed=-3, Stopped=-2, Waiting=-1, Ready=129 };
  bool request(int track,int id,int transpose,int bars) {
    if (busy() || unsigned(track)>=PROJECT_MAX_TRACKS || unsigned(id)>=PROJECT_MAX_PHRASES ||
        (bars!=1 && bars!=2 && bars!=4 && bars!=8)) return false;
    target=track; phrase=id; shift=transpose; steps=16*bars;
    cancelled.store(false,std::memory_order_relaxed);
    progress.store(Waiting,std::memory_order_relaxed);
    pending.store(true,std::memory_order_release);
    return true;
  }
  bool busy() const { return pending.load(std::memory_order_acquire); }
  void cancel() { cancelled.store(true,std::memory_order_release); }
  int status() const { return progress.load(std::memory_order_acquire); }
  bool read(Phrase& out) const {
    if (busy() || status()!=Ready || cancelled.load(std::memory_order_acquire)) return false;
    out=take;
    return true;
  }

  // Audio side. Key everything by the nominal grid occurrence, including
  // attacks rendered on the opposite side of a bar boundary.
  void before(PlaybackState& s,bool playing) {
    if (!pending.load(std::memory_order_acquire)) return;
    if (cancelled.load(std::memory_order_acquire)) { finish(Aborted); return; }
    if (active) return;
    if (target>=s.p->tracksCount) { finish(Changed); return; }
    const auto& t=s.tracks[target];
    active=true;
    first=playing ? (t.gridStep/16+1)*16:0;
    // A hit from the coming bar may already have sounded before the tap.
    if (playing) {
      bool missed=t.earlyRow>=0 && t.gridStep+1>=first;
      for (const auto& h:s.timing[target].hits)
        missed|=h.claimed && h.grid>=first;
      if (missed) first+=16;
    }
    phraseClear(&take);
    take.length=uint8_t(steps);
    for (auto& f:flags) f=0;
    count=tail=skipped=0;
    staged=false;
  }
  bool accepts(int t,uint64_t grid) const {
    return active && t==target && grid-first<uint64_t(steps);
  }
  void timing(int t,uint64_t grid,float ms,bool wide) {
    if (!accepts(t,grid)) return;
    const auto i=grid-first;
    flags[i]|=Timed;
    auto& d=take.rows[i].dynamics;
    d.micros=int32_t(std::lround(1000.*ms));
    d.wideTiming=wide && d.micros;
  }
  void rest(int t,uint64_t grid) {
    if (accepts(t,grid)) flags[grid-first]|=Rest;
  }
  // Only an actual sequencer attack may consume the staged gain. A MIDI
  // audition or an instrument refresh can otherwise reuse the live cursor.
  void stage(int t,uint64_t grid,float gain,float original) {
    if (!accepts(t,grid)) return;
    staged=true;
    stagedGrid=grid;
    stagedGain=gain;
    stagedSource=original;
  }
  void hit(int t,uint64_t grid,const PhraseRow& row,float memory,
           int cents,SampleCut cut,uint16_t startMicros) {
    if (!accepts(t,grid) || !staged || stagedGrid!=grid) return;
    staged=false;
    const auto voice=stagedGain*memory;
    const int i=int(grid-first);
    copy(i,row);
    auto& r=take.rows[i];
    auto& d=r.dynamics;
    d.rest=false;
    if (cut.valid()) { d.cut=cut; d.startMicros=0; }
    else if (startMicros) d.startMicros=startMicros;
    d.pitchCents=int16_t(cents);
    if (voice<1.f && r.volume && r.volume<=PHRASE_VOLUME_MAX) {
      const auto input=r.hasTrim() ? d.input:uint8_t(r.volume);
      d.input=input;
      d.gain=uint16_t(std::clamp<long>(std::lround(voice*65535.f),1,65535));
      const auto original=std::clamp<long>(std::lround(stagedSource*65535.f),1,65535);
      d.sourceGain=original>d.gain ? uint16_t(original):0;
      r.volume=d.level();
    }
    flags[i]|=Hit;
  }
  void after(PlaybackState& s,bool playing) {
    if (!active) return;
    const auto& t=s.tracks[target];
    // A start command can land one callback after the editor arms Print.
    if (!playing && !first && !count && skipped++<3) return;
    if (target>=s.p->tracksCount) { finish(Changed); return; }
    if (!playing || t.mode==PlaybackMode::stopped || t.mode==PlaybackMode::phraseRow ||
        t.songRow==EMPTY_VALUE_16) { finish(Stopped); return; }
    const auto grid=t.gridStep;
    if (grid<first) {
      if (++skipped>2048) finish(Changed);
      return;
    }
    if (grid<first+steps) {
      if (playbackResolvePhraseAt(s.p,t.songRow,target,t.chainRow)!=phrase ||
          int8_t(playbackResolveTransposeAt(s.p,t.songRow,target,t.chainRow))!=shift ||
          grid>first+count || grid+1<first+count) { finish(Changed); return; }
      if (grid==first+count) {
        const auto& ph=s.p->phrases[phrase];
        if (!ph.evolve.enabled() || ph.evolve.bypass || t.phraseRow<0 ||
            t.phraseRow>=ph.steps()) { finish(Changed); return; }
        if (!(flags[count]&Hit)) copy(count,ph.rows[ph.sourceStep(t.phraseRow,t.cyclePhase)]);
        progress.store(++count,std::memory_order_relaxed);
      }
      return;
    }
    if (count!=steps) { finish(Changed); return; }
    // A positive displacement can land after the last nominal step.
    for (const auto& h:s.timing[target].hits) if (h.pending && accepts(target,h.grid)) {
      if (++tail>128) finish(Changed);
      return;
    }
    if (t.drift.delay && accepts(target,t.liveGrid)) return;
    for (int i=0;i<steps;++i) if (flags[i]&Rest) take.rows[i].dynamics.rest=true;
    finish(Ready);
  }
private:
  static_assert(std::atomic<bool>::is_always_lock_free && std::atomic<int>::is_always_lock_free);
  std::atomic<bool> pending{false},cancelled{false};
  std::atomic<int> progress{Aborted};
  int target=0,phrase=0,shift=0,steps=0;
  bool active=false,staged=false;
  uint64_t first=0,stagedGrid=0;
  float stagedGain=1.f,stagedSource=1.f;
  int count=0,tail=0,skipped=0;
  enum { Timed=1,Rest=2,Hit=4 };
  uint8_t flags[PHRASE_STEPS]{};
  Phrase take{};
  void copy(int i,const PhraseRow& row) {
    auto& r=take.rows[i];
    const auto us=r.dynamics.micros;
    const bool wide=r.dynamics.wideTiming;
    r=row;
    r.dynamics.held={};
    if (flags[i]&Timed) { r.dynamics.micros=us; r.dynamics.wideTiming=wide; }
  }
  void finish(int state) {
    active=false;
    progress.store(state,std::memory_order_release);
    pending.store(false,std::memory_order_release);
  }
};

PhrasePrint* chipnomadPhrasePrint(ChipNomadState*);
