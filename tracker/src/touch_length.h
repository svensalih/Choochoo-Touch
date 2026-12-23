#pragma once
#include "project.h"
#include <algorithm>

namespace touch {
struct LengthEdit {
  int original=16, value=16, id=-1;
  bool typing=false, repeat=false, shared=false, unique=false, confirm=false;

  void digit(int n) {
    int next=typing ? value*10+n:n;
    if (next>PHRASE_STEPS) return;
    value=next;
    typing=true;
    confirm=false;
  }
  bool losesData(const Phrase& ph) const {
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
    if (value<1 || value>PHRASE_STEPS || original!=ph.steps() ||
        (!confirm && losesData(ph))) return false;
    Phrase blank;
    phraseClear(&blank);
    for (int i=std::min(value,original);i<std::max(value,original);++i)
      ph.rows[i]=(repeat && value>original) ? ph.rows[i%original]:blank.rows[0];
    ph.length=value;
    return true;
  }
};
}
