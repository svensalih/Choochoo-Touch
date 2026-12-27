#!/bin/sh
set -eu
cd "$(dirname "$0")/../.."
d=$(mktemp -d)
trap 'rm -f "$d/study" "$d/output" "$d/log"; rmdir "$d"' EXIT
g++ -std=c++17 -DTEST -O1 -ffunction-sections -fdata-sections \
 -I tracker/src -I chipnomad_lib/external/signalsmith -I chipnomad_lib \
 -I chipnomad_lib/external/open303/Source/DSPCode chipnomad_lib/project.cpp \
 chipnomad_lib/scale.cpp chipnomad_lib/synth/sample_voice.cpp \
 tools/ambr_evolve_design/study.cpp -Wl,--gc-sections -o "$d/study"
"$d/study" > "$d/output" 2> "$d/log"
cat "$d/log"
diff -u tools/ambr_evolve_design/cases.txt "$d/output"
diff -u tools/ambr_evolve_design/results.txt "$d/log"
