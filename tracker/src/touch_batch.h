#pragma once
#include "project.h"
#include "synth/instrument_eq.h"
#include <algorithm>
#include <cstdint>

namespace touch {
enum class BatchOp { timing, humanize, swing, fill, eq };
struct Batch {
  BatchOp op=BatchOp::timing;
  uint16_t mask=0;
  int delta=0, jitter=1, velocity=8, amount=58, division=0,scope=0;
  int interval=4, pulses=1, fill=0,note=48,instrument=0,volume=100;
  FXCell fx{FX_ID_EMPTY,0};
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
  uint8_t groove() const { return amount ? amount+100*division : 0; }
  void apply(PhraseRow* rows,int length) {
    int start=first();
    for (int i=start;i<16;++i) {
      if (!(mask&(1u<<i))) continue;
      auto& row=rows[i];
      if (op==BatchOp::fill) {
        if ((i-start)%interval>=pulses) continue;
        if (fill==0 || fill==1) row.note=std::clamp(note,0,length-1);
        if (fill==0 || fill==2) row.instrument=instrument;
        if (fill==0 || fill==3) row.volume=volume;
        if (fill==4) row.timing=delta;
        if (fill>=5 && fill<=7 && fx.command<fxTotalCount) {
          auto& dest=row.fx[fill-5];
          if (dest.command==FX_ID_EMPTY || dest.command==fx.command) dest=fx;
        }
        continue;
      }
      if (op==BatchOp::swing) { row.swing=groove(); continue; }
      if (row.note>=length) continue;
      if (op==BatchOp::timing) row.timing=std::clamp(int(row.timing)+delta,-5,5);
      if (op==BatchOp::humanize) {
        row.timing=std::clamp(int(row.timing)+randOffset(jitter),-5,5);
        if (velocity && row.volume) {
          int v=row.volume==EMPTY_VALUE_16 ? 100:row.volume;
          row.volume=std::clamp(v+randOffset(velocity),1,127);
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
}
