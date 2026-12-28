#!/bin/sh
set -eu
cd "$(dirname "$0")/../../.."
dir=tools/ambr_groove/accent
tmp=$(mktemp -d)
trap 'rm -f "$tmp/probe" "$tmp/out" "$tmp/vectors"; rmdir "$tmp"' EXIT
g++ -std=c++17 -DTEST -O1 -ffunction-sections -fdata-sections \
  -I tracker/src -I chipnomad_lib/external/signalsmith -I chipnomad_lib \
  -I chipnomad_lib/external/open303/Source/DSPCode \
  chipnomad_lib/utils.cpp chipnomad_lib/synth/multimode_filter.cpp chipnomad_lib/synth/audio_math.cpp \
  chipnomad_lib/external/open303/Source/DSPCode/rosic_TeeBeeFilter.cpp \
  chipnomad_lib/external/open303/Source/DSPCode/rosic_OnePoleFilter.cpp \
  chipnomad_lib/project.cpp chipnomad_lib/scale.cpp chipnomad_lib/playback.cpp \
  chipnomad_lib/synth/sample_voice.cpp chipnomad_lib/synth/stretch_processor.cpp \
  "$dir/probe.cpp" -Wl,--gc-sections -o "$tmp/probe"
"$tmp/probe" "$tmp/vectors" > "$tmp/out"
cat "$tmp/out"
diff -u "$dir/results.txt" "$tmp/out"
if [ "${1:-}" = "--web" ]; then python3 "$dir/check.py" "$tmp/vectors"; fi
