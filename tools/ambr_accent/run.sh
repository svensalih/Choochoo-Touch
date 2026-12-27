#!/bin/sh
# Usage: bash tools/ambr_accent/run.sh [report-directory]
# Requires a C++17 compiler. Report export also uses Pandoc, Python,
# PyMuPDF, Playwright and Chromium.
set -eu
cd "$(dirname "$0")/../.."
d=$(mktemp -d)
trap 'rm -f "$d/probe" "$d/results" "$d/data"; rmdir "$d"' EXIT
g++ -std=c++17 -DTEST -O1 -ffunction-sections -fdata-sections \
  -I tracker/src -I chipnomad_lib/external/signalsmith -I chipnomad_lib -I chipnomad_lib/external/open303/Source/DSPCode \
  chipnomad_lib/project.cpp chipnomad_lib/scale.cpp chipnomad_lib/synth/sample_voice.cpp \
  tools/ambr_accent/probe.cpp -Wl,--gc-sections -o "$d/probe"
"$d/probe" > "$d/results" 2> "$d/data" || { tail "$d/data"; exit 1; }
diff -u tools/ambr_accent/results.txt "$d/results"
echo "Accent probe matched the reference results"
if [ "$#" -gt 0 ]; then
  python3 -B tools/ambr_accent/report.py "$d/data" "$1"
fi
