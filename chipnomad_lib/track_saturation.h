#pragma once
#include "insert_fx.h"

// Saturation exposes four controls. Reserve the last unused project byte
// for its transfer curve, independent of mapped values and automation.
// 7c wrote zero and ignores this byte when loading a newer project.
constexpr int saturationCurveIndex = 7;
constexpr uint8_t saturationAdaptive = 1;

inline bool adaptiveSaturation(const InsertConfig& c) {
  return c.module == insertSaturation && c.values[saturationCurveIndex] == saturationAdaptive;
}

inline void selectTouchTrackInsert(InsertConfig* c, int module) {
  insertSelect(c, module);
  if (c->module == insertSaturation) c->values[saturationCurveIndex] = saturationAdaptive;
}
