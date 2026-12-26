#!/usr/bin/env bash
set -eu
cd tracker
mkdir -p build
c++ -std=c++17 -DANDROID_BUILD -ffunction-sections -fdata-sections -Wl,--gc-sections \
    -Isrc -Isrc/corelib -I../chipnomad_lib -I../chipnomad_lib/chips -I../chipnomad_lib/link \
    -I../chipnomad_lib/external/ayumi -I../chipnomad_lib/external/gb_apu \
    -I../chipnomad_lib/external/mutable -I../chipnomad_lib/external/signalsmith \
    tests/android_input_check.cpp src/audio_input_manager.cpp -o build/android_input_check
build/android_input_check
c++ -std=c++17 -DANDROID_BUILD -ffunction-sections -fdata-sections -Wl,--gc-sections \
    -Isrc -Isrc/corelib -I../chipnomad_lib -I../chipnomad_lib/chips -I../chipnomad_lib/link \
    -I../chipnomad_lib/external/ayumi -I../chipnomad_lib/external/gb_apu \
    -I../chipnomad_lib/external/mutable -I../chipnomad_lib/external/signalsmith \
    tests/touch_numbering_check.cpp src/project_utils.cpp src/pattern_utils.cpp \
    ../chipnomad_lib/project.cpp -o build/touch_numbering_check
build/touch_numbering_check
c++ -std=c++17 -Isrc tests/touch_layout_check.cpp -o build/touch_layout_check
build/touch_layout_check
c++ -std=c++17 -Isrc tests/touch_instrument_check.cpp -o build/touch_instrument_check
build/touch_instrument_check
c++ -std=c++17 -pthread -Isrc -I../chipnomad_lib -I../chipnomad_lib/external/signalsmith tests/touch_root_check.cpp ../chipnomad_lib/scale.cpp -o build/touch_root_check
build/touch_root_check
c++ -std=c++17 -Isrc -I../chipnomad_lib tests/touch_chain_check.cpp -o build/touch_chain_check
build/touch_chain_check
c++ -std=c++17 -Isrc tests/touch_backup_check.cpp -o build/touch_backup_check
backup_dir=$(mktemp -d)
trap 'rm -rf "$backup_dir"' EXIT
build/touch_backup_check "$backup_dir"
c++ -std=c++17 -Isrc -I../chipnomad_lib tests/touch_sound_check.cpp -o build/touch_sound_check
build/touch_sound_check
