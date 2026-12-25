#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
mkdir -p build/asi-tests
for test in overview_blips overview_draw driving map_terrain overview_crop exclusive_input map_effects map_fade_draw map_viewport water_cleanup map_quality map_navigation sprites packed_assets; do
 "${CXX:-clang++}" -std=c++17 -O1 -g -fsanitize=address,undefined "runtime/freestanding/test_$test.cpp" -o "build/asi-tests/test_$test"
 "build/asi-tests/test_$test"
done
