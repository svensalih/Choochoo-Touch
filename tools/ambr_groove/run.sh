#!/bin/sh
set -eu
cd "$(dirname "$0")/../.."
d=$(mktemp -d)
trap 'rm -f "$d/probe" "$d/results"; rmdir "$d"' EXIT
g++ -std=c++17 -DTEST -O1 -ffunction-sections -fdata-sections \
  -I tracker/src -I chipnomad_lib/external/signalsmith -I chipnomad_lib -I chipnomad_lib/external/open303/Source/DSPCode \
  chipnomad_lib/project.cpp chipnomad_lib/scale.cpp chipnomad_lib/synth/sample_voice.cpp \
  tools/ambr_groove/probe.cpp -Wl,--gc-sections -o "$d/probe"
"$d/probe" > "$d/results"
node tools/ambr_groove/validate.js >> "$d/results"
cat "$d/results"
diff -u tools/ambr_groove/results.txt "$d/results"
