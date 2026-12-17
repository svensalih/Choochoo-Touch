#pragma once
#include "project.h"
#include "swing_ticks.h"
#include "synth/instrument_eq.h"
#include <algorithm>
#include <cstdint>
#include <cmath>

namespace touch {
enum class BatchOp { timing, humanize, swing, fill, eq };
struct Batch {
  BatchOp op=BatchOp::timing;
  uint16_t mask=0;
  int delta=0, jitter=1, velocity=8, amount=58, division=0,scope=0;
  int interval=4, pulses=1, fill=0,note=48,instrument=0,volume=100;
  FXCell fx{FX_ID_EMPTY,0};
  int feel=40,eager=0,duration=0;
  int band=0;
  bool bypass=false;
  InstrumentEQ eq{};
  uint32_t seed=1;
  int randOffset(int size) {
    if (!size) return 0;
    seed^=seed<<13; seed^=seed>>17; seed^=seed<<5;
    return int(seed%uint32_t(2*size+1))-size;
  }
  void range(int a,int b) {
    mask=0;
    for (int i=std::min(a,b);i<=std::max(a,b);i++) mask|=1u<<i;
  }
  int first() const { for (int i=0;i<16;++i) if (mask&(1u<<i)) return i; return 0; }
  int count() const { int n=0; for (int i=0;i<16;i++) n+=(mask>>i)&1; return n; }
  bool fillTarget(int row, const PhraseRow& dest) const {
    if (!(mask&(1u<<row)) || (row-first())%interval>=pulses) return false;
    if (fill<5) return true;
    if (fill>7) return false;
    const auto command=dest.fx[fill-5].command;
    return fx.command<fxTotalCount && (command==FX_ID_EMPTY || command==fx.command);
  }
  uint8_t groove() const { return amount ? amount+100*division : 0; }
  void apply(PhraseRow* rows,int length) {
    int start=first(), firstShift=99;
    bool varied=false;
    const uint32_t seedPhase=seed;
    for (int i=start;i<16;++i) {
      if (!(mask&(1u<<i))) continue;
      auto& row=rows[i];
      if (op==BatchOp::fill) {
        if (!fillTarget(i,row)) continue;
        if (fill==0 || fill==1) row.note=std::clamp(note,0,length-1);
        if (fill==0 || fill==2) row.instrument=instrument;
        if (fill==0 || fill==3) row.volume=volume;
        if (fill==4) row.timing=delta;
        if (fill>=5 && fill<=7) row.fx[fill-5]=fx;
        continue;
      }
      if (op==BatchOp::swing) { row.swing=groove(); continue; }
      if (row.note>=length) continue;
      if (op==BatchOp::timing) row.timing=std::clamp(int(row.timing)+delta,-5,5);
      if (op==BatchOp::humanize) {
        const int v=row.volume==EMPTY_VALUE_16 ? 100:row.volume;
        const bool strong=i%4==0;
        if (jitter) {
          int lo=std::max(-jitter,-5-int(row.timing));
          int hi=std::min(jitter,5-int(row.timing));
          // Smooth phase across the phrase and reduce scatter on the beat.
          float f=feel*.01f;
          float drift=(int(seedPhase%201)-100)*.0015f*(i-7.5f)/8.f;
          float random=randOffset(1000)*.001f;
          float local=random*(1.f-f*(strong?.8f:.25f))+f*(drift+std::max(0,100-v)*.004f);
          float bias=eager*.01f;
          int shift=std::clamp(int(std::round(jitter*(bias+(1.f-std::abs(bias))*local))),lo,hi);
          if (!varied && shift==firstShift && lo<hi && !eager)
            shift=shift==hi ? shift-1:shift+1;
          if (firstShift==99) firstShift=shift;
          else if (shift!=firstShift) varied=true;
          row.timing+=shift;
        }
        if (velocity && v) {
          int span=(v*velocity+50)/100;
          int accent=strong ? span*feel/200:0;
          row.volume=std::clamp(v+std::min(span,randOffset(span)+accent),1,127);
        }
        if (duration) for (auto& fx:row.fx) {
          if (fx.command==fxOFF && fx.value)
            fx.value=std::clamp(int(fx.value)+randOffset((fx.value*duration+50)/100),1,255);
        }
      }
      if (op==BatchOp::eq) {
        for (int b=0;b<3;b++) {
          row.noteEQ.hz[b]=eq.bands[b].frequency;
          row.noteEQ.gain[b]=eq.bands[b].gain;
        }
        row.noteEQ.bypass=bypass;
      }
    }
  }
};

// Each variant has a stable seed. Only Apply writes to the editor project.
struct HumanChoices {
  Batch options[3];
  int current=0;
  uint32_t sequence=0x9e3779b9u;
  int count=0;
  void shuffle(Batch& b) {
    for (int i=2;i>0;--i) options[i]=options[i-1];
    sequence=sequence*1664525u+1013904223u;
    b.seed=sequence ? sequence:1;
    options[0]=b;
    count=std::min(3,count+1);
    current=0;
  }
  void open(Batch& b) { current=-1; count=0; (void)b; }
  void suggest(Batch& b) {
    open(b);
    for (int i=0;i<3;++i) shuffle(b);
  }
  // Parameter edits should affect the same take, without re-rolling its notes.
  void adjust(Batch& b) {
    if (current<0) shuffle(b);
    else options[current]=b;
  }
  void choose(Batch& b,int index) {
    if (index < -1 || index>=count) return;
    current=index;
    if (index>=0) b=options[index];
  }
  Phrase preview(const Phrase& source,int length) const {
    Phrase copy=source;
    if (current>=0) {
      Batch selected=options[current];
      selected.apply(copy.rows,length);
    }
    return copy;
  }
};
}
