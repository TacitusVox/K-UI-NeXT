#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# make test-games-native-cache-s3 supplies the compiler and K2 fixture flags.
set -eu
export ASAN_OPTIONS=detect_leaks=0
"$@" -DKUI_NATIVE_ZERO_TAIL_STORE=1 tests/test_vmu_native_heap_start_row.c \
    src/core/vmu_native_program.c src/core/vmu_native_exit.c src/core/vmu_native_patch.c \
    src/core/hash.c src/core/data.c -o build/test-s3-start-row
./build/test-s3-start-row
for store in 0 1; do
    "$@" -Wl,--wrap=kui_sha256_update -DKUI_NATIVE_GMCACHE_LIST=1 -DKUI_NATIVE_ZERO_TAIL_STORE="$store" \
        tests/test_games_native_cache.c $CACHE_SOURCES src/core/hash.c src/core/data.c -o "build/test-s3-cache-$store"
    "./build/test-s3-cache-$store"
done
