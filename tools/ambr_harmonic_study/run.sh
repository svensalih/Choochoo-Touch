#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")/../.."
d=tools/ambr_harmonic_study
out=$(mktemp -d)
trap 'rm -rf -- "$out"' EXIT
"${CXX:-c++}" -std=c++17 -O2 -ffunction-sections -fdata-sections -Ichipnomad_lib \
  -Ichipnomad_lib/external/open303/Source/DSPCode -Ichipnomad_lib/external/signalsmith -Itracker/src -Itracker/src/corelib \
  "$d/native.cpp" -Wl,--gc-sections -o "$out/check"
"$out/check"
node "$d/probe.cjs"
node "$d/contrast.cjs"
node "$d/grouping.cjs"
