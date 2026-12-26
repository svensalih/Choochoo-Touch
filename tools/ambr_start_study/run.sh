#!/usr/bin/env bash
# Build an isolated experiment. The repository's engine and project remain untouched.
set -euo pipefail
cd "$(dirname "$0")/../.."
d=tools/ambr_start_study
dsp=chipnomad_lib/external/open303/Source/DSPCode
out=$(mktemp -d)
trap 'rm -rf -- "$out"' EXIT
mkdir "$out/synth"
cp chipnomad_lib/synth/sample_voice.h "$out/synth/"
python3 - "$out/synth" <<'PY'
from pathlib import Path
import sys
src=Path('chipnomad_lib/synth')
dst=Path(sys.argv[1])
def change(name,changes):
    code=(src/name).read_text()
    for before,after in changes:
        assert code.count(before)==1, before
        code=code.replace(before,after)
    (dst/name).write_text(code)
change('sample_start.h',[
    ('#pragma once','#pragma once\n#include "window.h"'),
    ('  static uint16_t micros','  study::Range trial{};\n  static uint16_t micros'),
    ('    if (!rate || (!baseMicros','    if (trial.enabled) return trial.resolve(length,rate).at(trial.depth);\n    if (!rate || (!baseMicros')])
change('sample_voice.cpp',[
    ('(start.amountMs || start.baseMicros)','(start.amountMs || start.baseMicros || start.trial.enabled)')])
PY
"${CXX:-c++}" -std=c++17 -O1 -ffunction-sections -fdata-sections -I"$out" -I"$d" \
  -I"$dsp" -Ichipnomad_lib -Ichipnomad_lib/synth -Ichipnomad_lib/external/signalsmith \
  -Itracker/src -Itracker/src/corelib "$d/probe.cpp" tracker/src/pitch_table_utils.cpp \
  chipnomad_lib/project.cpp chipnomad_lib/scale.cpp "$out/synth/sample_voice.cpp" \
  chipnomad_lib/synth/{stretch_processor,multimode_filter,audio_math}.cpp \
  "$dsp"/rosic_{TeeBeeFilter,OnePoleFilter}.cpp -Wl,--gc-sections -o "$out/check"
"$out/check" "$out/vectors"
node "$d/check.cjs" "$out/vectors"
