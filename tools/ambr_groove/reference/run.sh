#!/bin/sh
set -eu
cd "$(dirname "$0")/../../.."
d=$(mktemp -d)
trap 'rm -f "$d/probe" "$d/results" "$d/placements"; rmdir "$d"' EXIT
base=tools/ambr_groove/reference
g++ -std=c++17 -DTEST -O1 -ffunction-sections -fdata-sections \
  -I tracker/src -I chipnomad_lib/external/signalsmith -I chipnomad_lib -I chipnomad_lib/external/open303/Source/DSPCode \
  chipnomad_lib/project.cpp chipnomad_lib/scale.cpp chipnomad_lib/synth/sample_voice.cpp \
  "$base/transport.cpp" -Wl,--gc-sections -o "$d/probe"
"$d/probe" "$d/placements" > "$d/results"
node "$base/check.js" "$d/placements" >> "$d/results"
cat "$d/results"
diff -u "$base/results.txt" "$d/results"
