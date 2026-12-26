#pragma once
#include "project.h"
#include <algorithm>
#include <cstdio>

namespace touch {
// Exact 4/4 grid labels. Both the keypad and project still use integer steps.
inline constexpr int lengthChoices[]={4,8,16,32,64,128};
constexpr int lengthPreset(int row,int column) { return lengthChoices[(row-8)*3+column]; }
inline void musicalTime(char (&out)[32], int steps) {
  if (steps%16==0) {
    std::snprintf(out,sizeof(out),"%d %s",steps/16,steps==16 ? "Bar":"Bars");
    return;
  }
  constexpr const char* fraction[]={"",".25",".5",".75"};
  std::snprintf(out,sizeof(out),"%d%s %s",steps/4,fraction[steps%4],steps<=4 ? "Beat":"Beats");
}

struct LengthEdit {
  int original=16, value=16, id=-1;
  bool typing=false, repeat=false, shared=false, unique=false, confirm=false;

  bool editingCycle=false, carry=false;
  void openCycle(const Phrase& ph) {
    editingCycle=true;
    value=ph.cycle;
    carry=!ph.cycle || ph.continueCycle;
  }
  void digit(int n) {
    int next=typing ? value*10+n:n;
    if (next>PHRASE_STEPS) return;
    value=next;
    typing=true;
    confirm=false;
  }
  bool losesData(const Phrase& ph) const {
    if (ph.cycle>value) return true;
    for (int i=value;i<ph.steps();++i) {
      auto& row=ph.rows[i];
      if (row.note!=EMPTY_VALUE_8 || row.instrument!=EMPTY_VALUE_8 ||
          row.volume!=EMPTY_VALUE_16 || row.timing || row.swing || row.noteEQ.bypass) return true;
      for (int b=0;b<3;++b)
        if (row.fx[b].command!=FX_ID_EMPTY || row.fx[b].value ||
            row.noteEQ.hz[b] || row.noteEQ.gain[b] || row.noteEQ.q[b]) return true;
    }
    return false;
  }
  bool apply(Phrase& ph) const {
    if (original!=ph.steps()) return false;
    if (editingCycle) {
      if (value<0 || value>original) return false;
      ph.cycle=value;
      ph.continueCycle=value && carry;
      return true;
    }
    if (value<1 || value>PHRASE_STEPS || (!confirm && losesData(ph))) return false;
    Phrase blank;
    phraseClear(&blank);
    for (int i=std::min(value,original);i<std::max(value,original);++i) {
      const bool copy=repeat && value>original;
      ph.rows[i]=copy ? ph.rows[i%original]:blank.rows[0];
      ph.evolve.select(i,copy && ph.evolve.selected(i%original));
      auto& range=ph.evolve.fill.range;
      if (range.has(i)!=(copy && range.has(i%original))) range^=StepMask::single(i);
      if (copy) {
        ph.evolve.heldLoad[i]=ph.evolve.heldLoad[i%original];
        ph.evolve.protect(i,ph.evolve.protectedHit(i%original));
      }
    }
    if (!ph.evolve.any()) ph.evolve={};
    if (ph.cycle>value) {
      ph.cycle=0;
      ph.continueCycle=false;
    }
    ph.length=value;
    return true;
  }
};
}
