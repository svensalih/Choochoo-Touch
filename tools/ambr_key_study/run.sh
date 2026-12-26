#!/usr/bin/env bash
# From the repository root, bash tools/ambr_key_study/run.sh
set -euo pipefail
cd "$(dirname "$0")/../.."
d=tools/ambr_key_study
out=$(mktemp -d)
trap 'rm -f "$out/single" "$out/targets"; rmdir "$out"' EXIT
g++ -std=c++17 -O2 -Itracker/src -Ichipnomad_lib "$d/baseline.cpp" -o "$out/single"
"$out/single"
g++ -std=c++17 -O2 -ffunction-sections -fdata-sections -Wl,--gc-sections \
  -Ichipnomad_lib -Ichipnomad_lib/external/open303/Source/DSPCode \
  -Ichipnomad_lib/external/signalsmith "$d/targets.cpp" chipnomad_lib/scale.cpp \
  chipnomad_lib/synth/sample_voice.cpp -o "$out/targets"
"$out/targets"
node "$d/probe.cjs"
