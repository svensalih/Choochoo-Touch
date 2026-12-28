#!/bin/sh
set -eu
cd "$(dirname "$0")/../../.."
dir=tools/ambr_groove/patterns
work=$(mktemp -d)
trap 'rm -f "$work/probe" "$work/result"; rmdir "$work"' EXIT
g++ -std=c++17 -O2 -DTEST -I tracker/src -I chipnomad_lib -I chipnomad_lib/external/signalsmith \
   -I chipnomad_lib/external/open303/Source/DSPCode "$dir/probe.cpp" -o "$work/probe"
"$work/probe" > "$work/result"
cat "$work/result"
diff -u "$dir/results.txt" "$work/result"
