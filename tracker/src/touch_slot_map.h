#pragma once
#include <algorithm>
#include "../../chipnomad_lib/project_constants.h"
namespace touch {
// Keep the real project numbers even when the list skips empty slots.
struct SlotMap {
  int ids[PROJECT_MAX_INSTRUMENTS]{};
  int count=0;
  bool quick=false;
  int at(int index) const {
    if (index<0 || index>=(quick ? count:PROJECT_MAX_INSTRUMENTS)) return -1;
    return quick ? ids[index]:index;
  }
  int lastTop() const {
    return quick ? std::max(0,count-10):PROJECT_MAX_INSTRUMENTS-10;
  }
};
}
