#!/usr/bin/env bash
# Standalone control experiment for Preview 24. No audio or Android build.
set -euo pipefail
cd "$(dirname "$0")/../.."
work=$(mktemp -d "${TMPDIR:-/tmp}/ambr-healing.XXXXXXXX")
trap 'rm -rf -- "$work"' EXIT
"${CXX:-c++}" -std=c++17 -O2 -ffunction-sections -fdata-sections -Ichipnomad_lib \
  -Ichipnomad_lib/external/open303/Source/DSPCode -Ichipnomad_lib/external/signalsmith \
  -Itracker/src -Itracker/src/corelib tools/ambr_memory_healing/probe.cpp \
  tracker/src/pitch_table_utils.cpp chipnomad_lib/project.cpp \
  chipnomad_lib/synth/sample_voice.cpp \
  -Wl,--gc-sections -o "$work/probe"
"$work/probe" "$@"
