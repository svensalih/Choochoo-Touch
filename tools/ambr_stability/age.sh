#!/usr/bin/env bash
# Compare the per-voice Age processors against AMBR Preview 19.
set -euo pipefail
cd "$(dirname "$0")/../.."
dsp=chipnomad_lib/external/open303/Source/DSPCode
tmp=$(mktemp -d "${TMPDIR:-/tmp}/ambr-age.XXXXXXXX")
trap 'rm -rf -- "$tmp"' EXIT
for version in before after; do
  if [[ $version == before ]]; then
    git show f7f100d095aaca5bfd80be21492493720d9658a2:chipnomad_lib/synth/sample_voice.cpp > "$tmp/sample_voice.cpp"
  else
    cp chipnomad_lib/synth/sample_voice.cpp "$tmp/"
  fi
  "${CXX:-c++}" -std=c++17 -O2 -ffunction-sections -fdata-sections -I"$tmp" \
    -Ichipnomad_lib/synth -I"$dsp" -Ichipnomad_lib -Ichipnomad_lib/external/signalsmith \
    -Itracker/src -Itracker/src/corelib tools/ambr_stability/age.cpp -Wl,--gc-sections -o "$tmp/$version"
  echo "$version"
  "$tmp/$version" | tee "$tmp/$version.txt"
  cut -d' ' -f1,2 "$tmp/$version.txt" > "$tmp/$version.check"
done
diff -u "$tmp/before.check" "$tmp/after.check"
