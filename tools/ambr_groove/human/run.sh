#!/bin/sh
set -eu
cd "$(dirname "$0")/../../.."
dir=tools/ambr_groove/human
tmp=$(mktemp -d)
trap 'rm -rf "$tmp"' EXIT
build=${AMBR_TIMING_BUILD:-"$tmp/build"}
case "$build" in /*) ;; *) echo "Use an absolute AMBR_TIMING_BUILD path" >&2; exit 1 ;; esac
ulimit -s 65536
make -s -C tracker -f Makefile.test -f ../"$dir"/probe.mk -j"${JOBS:-2}" BUILD_DIR="$build" human-probe
(cd "$tmp" && "$build/human-probe" > results.txt)
cat "$tmp/results.txt"
diff -u "$dir/results.txt" "$tmp/results.txt"
if [ "${1:-}" = --web ]; then python3 "$dir/check.py" "$tmp/results.txt"; fi
