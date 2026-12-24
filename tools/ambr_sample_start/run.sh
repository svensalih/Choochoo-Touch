#!/usr/bin/env bash
# Host-only study. Keep the executable outside the tree and the app build.
set -eu
cd "$(dirname "$0")/../.."
dsp=chipnomad_lib/external/open303/Source/DSPCode
bin=$(mktemp "${TMPDIR:-/tmp}/ambr-start.XXXXXXXX")
trap 'rm -f -- "$bin"' EXIT
"${CXX:-c++}" -std=c++17 -O1 -ffunction-sections -fdata-sections -I"$dsp" \
  -Ichipnomad_lib -Ichipnomad_lib/external/signalsmith -Itracker/src -Itracker/src/corelib \
  tools/ambr_sample_start/probe.cpp tracker/src/pitch_table_utils.cpp chipnomad_lib/project.cpp \
  chipnomad_lib/synth/{sample_voice,stretch_processor,multimode_filter,audio_math}.cpp \
  "$dsp"/rosic_{TeeBeeFilter,OnePoleFilter}.cpp -Wl,--gc-sections -o "$bin"
"$bin"
