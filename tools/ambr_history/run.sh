#!/usr/bin/env bash
# Linux, GCC and GNU ld. No phone, files from the user or recorded audio.
set -eu
cd "$(dirname "$0")/../.."
export LC_ALL=C
ulimit -s 65536
tmp=$(mktemp -d "${TMPDIR:-/tmp}/ambr-history.XXXXXXXX")
trap 'rm -rf -- "$tmp"' EXIT
export TMPDIR="$(cd "$tmp" && pwd)"
function build_history_probe() {
  make -s -C tracker -j"${JOBS:-3}" -f ../tools/ambr_history/study.mk \
    BUILD_DIR="$TMPDIR/b" 'CFLAGS=-std=c++17 -O2 -g0 -DTEST -DTEST_PORTMASTER_INPUT' \
    'LDFLAGS=-lm -pthread -s' "$1"
}
build_history_probe history-study
(cd "$TMPDIR" && ./b/history-study)
