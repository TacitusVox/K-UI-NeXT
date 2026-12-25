#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# Host only. Exercise the Games worker on both sides of the SCI2 handoff.
set -eu
cd "$(dirname "$0")/.."
build=$(mktemp -d "${TMPDIR:-/tmp}/kui-sci2-games.XXXXXXXX")
trap 'rm -rf "$build"' EXIT
export ASAN_OPTIONS=${ASAN_OPTIONS:-detect_leaks=0}
export UBSAN_OPTIONS=${UBSAN_OPTIONS:-halt_on_error=1}
fat=.deps/fatfs/source
[ -d "$fat" ] || fat=fatfs/source
set -- -std=c11 -O1 -g -Wall -Wextra -Werror -Wpedantic \
    -fsanitize=address,undefined -fno-omit-frame-pointer -fno-pie -no-pie \
    -ffunction-sections -fdata-sections -Wl,--gc-sections \
    -Iinclude -I"$fat" -Itests/stubs -Isrc/dreamcast -Isrc/apps \
    -DKUI_SCI2_NETWORK_GUI=1 -DKUI_SCI2_FTP=1
${CC:-cc} "$@" tests/test_sci2_games_scan.c src/apps/games_storage.c -o "$build/scan"
"$build/scan"
${CC:-cc} "$@" -DKUI_SCI2_STORAGE_GUI=1 -DKUI_SCI2_NATIVE_GUI=1 -DKUI_SCI2_SPECIAL_GUI=1 \
    tests/test_games_media_batch.c src/apps/games_storage.c src/apps/games_media.c -o "$build/native"
"$build/native"
