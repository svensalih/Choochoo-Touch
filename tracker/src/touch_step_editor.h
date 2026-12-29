#pragma once
#include "phrase_evolve.h"
#include "playback.h"
#include <cstdio>
#include <cstdlib>
#include <cstring>

namespace touch {
// Work on a private phrase. Moving the focus changes only the edit mask.
// The mixer sees the draft through the existing rhythm preview queue.
struct StepEditor {
  enum Field { Timing, Velocity, Pitch, Start, Reverb, Delay, Fields };
  enum Unit { Beats, Milliseconds, Ticks };
  Unit preferred=Beats;
  bool inBeats(int field) const { return field==Timing && !ticks && preferred==Beats; }
  void choose(Unit u) { preferred=u; ticks=!fine || u==Ticks; }
  static constexpr int beat=StepDynamics::oneBeat;
  static bool send(int f) { return f==Reverb || f==Delay; }
  static FXId command(int f) { return f==Reverb ? fxRSN:fxDSN; }
  static int slot(const PhraseRow& row,int f) {
    for (int k=2;k>=0;--k) if (row.fx[k].command==command(f)) return k;
    return -1;
  }
  static int freeSlot(const PhraseRow& row) {
    for (int k=0;k<3;++k) if (row.fx[k].command==FX_ID_EMPTY) return k;
    return -1;
  }
  int inherited[2]{};
  bool full(int f) const {
    if (!send(f)) return false;
    for (int i=0;i<draft.steps();++i) if (targets[f].has(i)) {
      const auto& row=draft.rows[i];
      if (slot(row,f)<0 && freeSlot(row)<0) return true;
    }
    return false;
  }
  void inherit(int f) {
    for (int i=0;i<draft.steps();++i) if (targets[f].has(i)) {
      auto& row=draft.rows[i];
      for (auto& fx:row.fx) if (fx.command==command(f)) fx={FX_ID_EMPTY,0};
    }
    pending=true;
  }
  Phrase draft{};
  int phrase=-1,track=-1,focus=-1;
  uint64_t revision=0;
  bool pending=false,direct=false,multiple=false,ticks=false;
  bool fine=false,clockOK=true,previewSent=false,speedLimited=false;
  StepMask targets[Fields]{};
  int count[Fields]{},first[Fields]{};
  int startLimit=0,origin=0;
  int key=-1;
  char input[16]{};
  static constexpr const char* names[]={"Timing","Velocity","Pitch","Start","Reverb","Delay"};
  static int tickUs(float rate,int ticks) {
    return int(std::lround(1000000.*ticks/std::max(1.f,rate)));
  }
  static int offset(const PhraseRow& row,float rate) {
    return tickUs(rate,row.timing)+row.dynamics.timingUs(rate);
  }
  static bool playable(const Project& p,const PhraseRow& row) {
    return row.note<p.pitchTable.length && !row.dynamics.rest;
  }
  static int safeStart(Project& p,const PhraseRow& row,int transpose) {
    if (!evolveStartEligible(p,row)) return 0;
    const auto& s=p.instruments[row.instrument].chip.sample;
    SampleStart maximum{};
    maximum.baseMicros=SampleStart::maxMs*1000;
    const auto& cut=row.dynamics.cut;
    auto frames=sampleMotion::matches(s,row,cut) ?
      maximum.offset(cut.last-cut.first,s.sampleRate):evolveStartFrames(p,row,transpose,maximum);
    return SampleStart::micros(frames,s.sampleRate);
  }
  // Check the published transport snapshot, never the mixer's mutable track.
  // A mixed groove cannot guarantee the fine scheduler on every occurrence.
  static bool differentSpeed(const Project& p,const PlaybackTrackState* t) {
    return t && t->mode!=PlaybackMode::none && t->mode!=PlaybackMode::stopped &&
      t->speedRatio!=(p.signedTrackSpeed ? 0:9);
  }
  static bool fineClock(Project& p,const PlaybackTrackState* t) {
    int id=0;
    if (t && t->mode!=PlaybackMode::none && t->mode!=PlaybackMode::stopped) {
      if (t->mode==PlaybackMode::phraseRow || t->midiHeld || t->midiPending ||
          differentSpeed(p,t) || t->euclidean.active ||
          t->note.fx[fxDEL].isOn || t->pendingGrooveIdx!=t->grooveIdx) return false;
      for (auto index:{t->note.instrumentTable.tableIdx,t->note.auxTable.tableIdx})
        if (index!=EMPTY_VALUE_8 && !tableIsEmpty(&p,index)) return false;
      id=t->grooveIdx;
    }
    if (id>=PROJECT_MAX_GROOVES) return false;
    const auto& groove=p.grooves[id];
    for (auto speed:groove.speed) {
      if (speed==EMPTY_VALUE_8) break;
      if (speed!=6) return false;
    }
    return groove.speed[0]==6;
  }
  void select(Project& p,StepMask mask,int transpose,const PlaybackTrackState* live=nullptr) {
    for (int j=0;j<Fields;++j) { count[j]=0; first[j]=-1; targets[j]={}; }
    speedLimited=differentSpeed(p,live);
    fine=clockOK=fineClock(p,live);
    startLimit=SampleStart::maxMs*1000;
    auto add=[&](Field j,int i) {
      if (!count[j]++) first[j]=i;
      targets[j]|=StepMask::single(i);
    };
    for (int i=0;i<draft.steps();++i) if (mask.has(i)) {
      const auto& row=draft.rows[i];
      if (!playable(p,row)) continue;
      add(Timing,i);
      add(Velocity,i);
      add(Reverb,i);
      add(Delay,i);
      fine &= evolveVelocityEligible(p,row);
      if (evolvePitchEligible(p,row)) add(Pitch,i);
      if (int limit=safeStart(p,row,transpose)) {
        add(Start,i);
        startLimit=std::min(startLimit,limit);
      }
    }
    focus=first[Timing];
    choose(preferred);
    key=-1;
  }
  void begin(Project& p,int id,int t,uint64_t rev,StepMask mask,int transpose,bool multi,
             const PlaybackTrackState* live=nullptr) {
    phrase=id; track=t; revision=rev; draft=p.phrases[id];
    multiple=multi;
    // A model-only edit (e.g. the relative swipe) uses absolute time.
    // The dock chooses Beats on entry and keeps that choice across rows.
    preferred=Milliseconds;
    inherited[0]=p.trackReverbSend[t];
    inherited[1]=p.trackDelaySend[t];
    ticks=direct=pending=previewSent=false;
    select(p,mask,transpose,live);
  }
  bool active() const { return phrase>=0; }
  void published(const Project& p) {
    // Even if a later edit returns to neutral, a changed draft may be queued.
    previewSent=previewSent || changed(p);
    pending=false;
  }
  void close() { phrase=-1; direct=pending=previewSent=false; key=-1; }
  static int limitUs(float rate) {
    // Same horizon as timingTicks() in phrase_timing.inc, rounded once.
    const double hz=std::max(1.f,rate);
    return std::min(StepDynamics::maxMicros,int(std::lround(1e6*std::clamp(.25*hz,24.,50.)/hz)));
  }
  int upper(int field,float rate) const {
    if (field==Timing) {
      if (inBeats(field)) return beat;
      if (!ticks) return limitUs(rate);
      if (!fine) return 5;
      int whole=std::min(50,int(std::lround(limitUs(rate)*double(rate)/1e6)));
      if (tickUs(rate,whole)>limitUs(rate)) --whole;
      return std::max(5,whole);
    }
    if (send(field)) return 100;
    return field==Velocity ? 127:field==Pitch ? EvolveSettings::maxPitch:startLimit;
  }
  int lower(int field,float rate) const {
    return field==Timing || field==Pitch ? -upper(field,rate):0;
  }
  int read(int field,float rate,const PhraseRow& row) const {
    if (send(field)) {
      const int k=slot(row,field);
      return k<0 ? inherited[field-Reverb]:row.fx[k].value*100/255;
    }
    if (inBeats(field)) {
      if (row.dynamics.wideTiming==StepDynamics::beatTiming && !row.timing) return row.dynamics.micros;
      return int(std::lround(offset(row,rate)*double(rate)*beat/24000000.));
    }
    if (field==Timing) return ticks ? int(std::lround(offset(row,rate)*double(rate)/1e6)):offset(row,rate);
    if (field==Velocity) return row.volume==EMPTY_VALUE_16 ? 100:row.volume;
    return field==Pitch ? row.dynamics.pitchCents:row.dynamics.startMicros;
  }
  int value(int field,float rate) const {
    return count[field] ? read(field,rate,draft.rows[first[field]]):0;
  }
  bool mixed(int field,float rate) const {
    if (count[field]<2) return false;
    const auto& base=draft.rows[first[field]];
    const auto n=read(field,rate,base);
    for (int i=first[field]+1;i<draft.steps();++i) if (targets[field].has(i)) {
      const auto& row=draft.rows[i];
      if (send(field) && (slot(row,field)<0)!=(slot(base,field)<0)) return true;
      if (field==Timing ? offset(row,rate)!=offset(base,rate):
          field==Velocity ? row.volume!=base.volume:read(field,rate,row)!=n) return true;
    }
    return false;
  }
  bool ms(int field) const { return field==Start || (field==Timing && !ticks && !inBeats(field)); }
  const char* unit(int field) const {
    if (send(field)) return "%";
    if (inBeats(field)) return "Beat";
    return ms(field) ? "ms":field==Timing ? "ticks":field==Pitch ? "ct":"";
  }
  void set(const Project& p,int field,int requested) {
    const auto rate=p.tickRate;
    if (full(field)) return; // Atomic selection even when one note has no free slot.
    int n=std::clamp(requested,lower(field,rate),upper(field,rate));
    for (int i=0;i<draft.steps();++i) if (targets[field].has(i)) {
      auto& row=draft.rows[i];
      const auto& original=p.phrases[phrase].rows[i];
      auto& d=row.dynamics;
      if (send(field)) {
        int k=slot(row,field);
        if (k<0) k=freeSlot(row);
        // Keep the original byte if several encodings give the same mixer level.
        const int old=slot(original,field);
        row.fx[k]=old>=0 && n==read(field,rate,original) ? original.fx[old] :
          FXCell{command(field),uint8_t((n*255+99)/100)};
      } else if (inBeats(field)) {
        row.timing=0;
        d.micros=n;
        d.wideTiming=n ? StepDynamics::beatTiming:0;
      } else if (field==Timing) {
        // Preserve the exact tick / fine split when returning to the starting point.
        const int before=offset(original,rate);
        const int total=ticks ? tickUs(rate,n):n;
        if (original.dynamics.wideTiming!=StepDynamics::beatTiming &&
            ((!ticks && requested==before) || (total==before && (!ticks || fine)))) {
          row.timing=original.timing;
          d.micros=original.dynamics.micros;
          d.wideTiming=original.dynamics.wideTiming;
        } else {
          // The legacy row field holds five ticks either way. Longer whole
          // ticks use the same wide scheduler as a printed millisecond offset.
          const bool native=ticks && std::abs(n)<=5;
          row.timing=native ? n:0;
          d.micros=native ? 0:total;
          d.wideTiming=d.micros!=0;
        }
      } else if (field==Velocity) {
        row.setLevel(n);
        if (n==original.volume) {
          d.gain=original.dynamics.gain;
          d.input=original.dynamics.input;
          d.sourceGain=original.dynamics.sourceGain;
        }
      } else if (field==Pitch) d.pitchCents=n;
      else d.startMicros=n; // never discard a printed cut or change the slice
    }
    pending=true;
  }
  bool changed(const Project& p) const {
    if (!active()) return false;
    for (int i=0;i<draft.steps();++i) {
      const auto& a=draft.rows[i];
      const auto& b=p.phrases[phrase].rows[i];
      for (int k=0;k<3;++k)
        if (a.fx[k].command!=b.fx[k].command ||
            (a.fx[k].command!=FX_ID_EMPTY && a.fx[k].value!=b.fx[k].value)) return true;
      if (a.note!=b.note || a.instrument!=b.instrument || a.volume!=b.volume || a.timing!=b.timing ||
          a.dynamics.micros!=b.dynamics.micros || a.dynamics.wideTiming!=b.dynamics.wideTiming ||
          a.dynamics.pitchCents!=b.dynamics.pitchCents || a.dynamics.startMicros!=b.dynamics.startMicros)
        return true;
    }
    return false;
  }
  int thumb(int field,float rate) const {
    const int lo=lower(field,rate),hi=upper(field,rate);
    if (!count[field] || full(field) || hi<=lo) return -1;
    if (field==Timing && !fine && draft.rows[focus].dynamics.micros) return -1;
    const int v=std::clamp(value(field,rate),lo,hi);
    if (inBeats(field)) {
      return int(std::lround(127.5*(1+std::copysign(std::sqrt(std::abs(v)/double(beat)),v))));
    }
    if (field==Timing && !ticks) {
      const double u=std::abs(v);
      const double position=u<=100000 ? u/150000.:(2+(u-100000)/(hi-100000))/3;
      return int(std::lround(127.5*(1+std::copysign(position,v))));
    }
    return int(std::lround(255.*(v-lo)/(hi-lo)));
  }
  void slide(const Project& p,int field,int x,int width) {
    int lo=lower(field,p.tickRate),hi=upper(field,p.tickRate);
    auto n=int(std::lround(lo+double(hi-lo)*std::clamp(x,0,width-1)/std::max(1,width-1)));
    // Give the central two thirds of the timing rail to +/-100 ms.
    if (inBeats(field)) {
      // Quadratic travel gives the smallest nudges room near the centre.
      const double u=std::abs(n)/double(beat);
      int units=int(std::lround(u*u*1000))* (beat/1000);
      for (int div=1;div<=128;div*=2)
        if (std::abs(u-std::sqrt(1./div))<=.02) { units=beat/div; break; }
      n=n<0 ? -units:units;
    } else if (field==Timing && !ticks) {
      const double u=3.*std::abs(n)/hi;
      n=int(std::lround(std::copysign(u<=2 ? u*50000:100000+(u-2)*(hi-100000),n)));
    }
    if (ms(field)) n=int(std::lround(n/100.))*100;
    if (x<=0) n=lo;
    if (x>=width-1) n=hi;
    if (lo<0 && std::abs(2*x-width+1)<=2) n=0;
    set(p,field,n);
  }
  // Relative swipes are independent of FX column widths. 20% of the screen
  // is 50 ms, or one tick on an instrument without fine scheduling.
  void swipe(const Project& p,int dx,int width) {
    const int delta=int(std::lround(double(dx)*(ticks ? 5:2500)/width))*(ticks ? 1:100);
    // A faster tempo can put a saved offset outside today's playback range.
    // Preserve it at rest and on outward swipes. Walk back in small increments.
    const int hi=upper(Timing,p.tickRate);
    if (!delta || (std::abs(origin)>=hi && (origin>0)==(delta>0))) {
      auto& row=draft.rows[focus];
      const auto& source=p.phrases[phrase].rows[focus];
      row.timing=source.timing;
      row.dynamics.micros=source.dynamics.micros;
      row.dynamics.wideTiming=source.dynamics.wideTiming;
      pending=true;
    } else if (!ticks && std::abs(origin)>hi && std::abs(origin+delta)>hi) {
      auto& row=draft.rows[focus];
      row.timing=0;
      row.dynamics.micros=std::clamp(origin+delta,-StepDynamics::maxMicros,StepDynamics::maxMicros);
      row.dynamics.wideTiming=1;
      pending=true;
    } else set(p,Timing,origin+delta);
  }
  void digit(char ch) {
    const size_t n=std::strlen(input);
    if (ch=='<') { if (n) input[n-1]=0; return; }
    if (ch=='-') {
      if (key!=Timing && key!=Pitch) return;
      if (*input=='-') std::memmove(input,input+1,n);
      else if (n+1<sizeof input) { std::memmove(input+1,input,n+1); *input='-'; }
      return;
    }
    auto dot=std::strchr(input,'.');
    if (ch=='.' && ((!ms(key) && !inBeats(key)) || dot)) return;
    if (n>=10 || (dot && input+n-dot>(inBeats(key) ? 7:3))) return;
    input[n]=ch; input[n+1]=0;
  }
  bool accept(const Project& p) {
    char* end=nullptr;
    auto n=std::strtod(input,&end)*(inBeats(key) ? beat:ms(key)?1000.:1.);
    if (end==input || *end || n<lower(key,p.tickRate)-.001 || n>upper(key,p.tickRate)+.001) return false;
    set(p,key,int(std::lround(n)));
    key=-1;
    return true;
  }
};
}
