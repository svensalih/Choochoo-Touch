#!/bin/sh
# Usage: bash tools/ambr_connect/run.sh [optional directory for the HTML and PDF]
set -eu
cd "$(dirname "$0")/../.."
d=$(mktemp -d)
trap 'rm -f "$d/probe" "$d/results"; rmdir "$d"' EXIT
g++ -std=c++17 -DTEST -O1 -ffunction-sections -fdata-sections \
  -I tracker/src -I chipnomad_lib/external/signalsmith -I chipnomad_lib -I chipnomad_lib/external/open303/Source/DSPCode \
  chipnomad_lib/project.cpp chipnomad_lib/scale.cpp chipnomad_lib/synth/sample_voice.cpp \
  tools/ambr_connect/probe.cpp -Wl,--gc-sections -o "$d/probe"
"$d/probe" > "$d/results"
tail -n 6 "$d/results"
diff -u tools/ambr_connect/results.txt "$d/results"
if [ "$#" -gt 0 ]; then
  python3 -B tools/ambr_connect/report.py "$d/results" "$1"
fi
