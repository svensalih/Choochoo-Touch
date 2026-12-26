#!/usr/bin/env bash
# Linux, GCC and GNU ld. No APK, session device, saved audio or live projects.
set -eu
cd "$(dirname "$0")/../.."
case "${1:-short}" in
  short|full|edges|pitch|memory|memory-pair|review25|review31|timing25|drag25|velocity) ;;
  *) echo "Usage: $0 [short|full|edges|pitch|memory|memory-pair|review25|review31|timing25|drag25|velocity]" >&2; exit 2 ;;
esac
export LC_ALL=C
ulimit -s 65536
tmp=$(mktemp -d "${TMPDIR:-/tmp}/ambr-audit.XXXXXXXX")
trap 'rm -rf -- "$tmp"' EXIT
tmp=$(cd "$tmp" && pwd)
export TMPDIR="$tmp"
make -s -C tracker -j"${JOBS:-3}" -f ../tools/ambr_stability/audit.mk \
  BUILD_DIR="$tmp/b" 'CFLAGS=-std=c++17 -O2 -g0 -DTEST -DTEST_PORTMASTER_INPUT' \
  'LDFLAGS=-lm -pthread -s' audit
(cd "$tmp" && ./b/audit "${1:-short}")
