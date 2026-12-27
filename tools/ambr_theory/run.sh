#!/bin/sh
set -eu
cd "$(dirname "$0")/../.."
d=$(mktemp -d)
trap 'rm -f "$d/probe" "$d/base"; rmdir "$d"' EXIT
g++ -std=c++17 -DTEST -O1 -ffunction-sections -fdata-sections -I chipnomad_lib \
  -I chipnomad_lib/external/open303/Source/DSPCode chipnomad_lib/project.cpp \
  chipnomad_lib/scale.cpp chipnomad_lib/synth/sample_voice.cpp tools/ambr_theory/probe.cpp \
  -Wl,--gc-sections -o "$d/probe"
"$d/probe" > "$d/base"
node tools/ambr_theory/check.js < "$d/base"
