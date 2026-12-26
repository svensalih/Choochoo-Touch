#!/usr/bin/env bash
# Build the isolated model against the checked-out engine, without editing it.
set -euo pipefail
cd "$(dirname "$0")/../.."
work=$(mktemp -d "/tmp/ambr32.XXXXXXXX")
trap 'rm -rf -- "$work"' EXIT
c++ -std=c++17 -O2 -ffunction-sections -fdata-sections -Ichipnomad_lib \
  -Ichipnomad_lib/external/open303/Source/DSPCode -Ichipnomad_lib/external/signalsmith \
  -Itracker/src -Itracker/src/corelib tools/ambr_activity_study/probe.cpp \
  tracker/src/pitch_table_utils.cpp chipnomad_lib/project.cpp chipnomad_lib/scale.cpp \
  chipnomad_lib/synth/sample_voice.cpp -Wl,--gc-sections -o "$work/probe"
"$work/probe" "$@"
