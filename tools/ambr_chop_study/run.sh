#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/../.."
d=tools/ambr_chop_study
dsp=chipnomad_lib/external/open303/Source/DSPCode
out=$(mktemp -d)
trap 'rm -rf -- "$out"' EXIT
"${CXX:-c++}" -std=c++17 -O1 -ffunction-sections -fdata-sections -I"$d" \
  -I"$dsp" -Ichipnomad_lib -Ichipnomad_lib/synth -Ichipnomad_lib/external/signalsmith \
  -Itracker/src -Itracker/src/corelib "$d/probe.cpp" \
  chipnomad_lib/synth/{sample_voice,stretch_processor,multimode_filter,audio_math}.cpp \
  "$dsp"/rosic_{TeeBeeFilter,OnePoleFilter}.cpp -Wl,--gc-sections -o "$out/check"
"$out/check" "$out/vectors"
if [[ "${1:-}" != --native-only ]]; then node "$d/check.cjs" "$out/vectors"; fi
