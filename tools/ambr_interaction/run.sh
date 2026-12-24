#!/usr/bin/env bash
# Standalone control study. No player, app, songs or audio files are built.
set -eu
cd "$(dirname "$0")/../.."
work=$(mktemp -d "${TMPDIR:-/tmp}/ambr-interaction.XXXXXXXX")
trap 'rm -rf -- "$work"' EXIT
"${CXX:-c++}" -std=c++17 -O2 -ffunction-sections -fdata-sections -Ichipnomad_lib \
  -Ichipnomad_lib/external/open303/Source/DSPCode -Ichipnomad_lib/external/signalsmith -Itracker/src -Itracker/src/corelib \
  tools/ambr_interaction/probe.cpp tracker/src/pitch_table_utils.cpp chipnomad_lib/project.cpp \
  chipnomad_lib/synth/{sample_voice,stretch_processor,multimode_filter,audio_math}.cpp \
  chipnomad_lib/external/open303/Source/DSPCode/rosic_{TeeBeeFilter,OnePoleFilter}.cpp \
  -Wl,--gc-sections -o "$work/probe"
"$work/probe"
