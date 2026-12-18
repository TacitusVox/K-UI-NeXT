#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
set -eu
cd "$(dirname "$0")/.."
build=$(mktemp -d "${TMPDIR:-/tmp}/kui-boot-bench.XXXXXXXX")
trap 'rm -rf "$build"' EXIT
export ASAN_OPTIONS=${ASAN_OPTIONS:-detect_leaks=0}
export UBSAN_OPTIONS=${UBSAN_OPTIONS:-halt_on_error=1}
fat=.deps/fatfs/source
[ -d "$fat" ] || fat=fatfs/source
set -- -std=c11 -O1 -g -Wall -Wextra -Werror -Wpedantic \
    -fsanitize=address,undefined -fno-omit-frame-pointer -fno-pie -no-pie \
    -Iinclude -I"$fat" -Itests/stubs -Isrc/dreamcast \
    -Ifirmware/kui-wifi/components/kwlink/include src/dreamcast/bench.c
${CC:-cc} "$@" -DKUI_SCI2_BOOT=1 -DKUI_BOOT_READONLY=0 tests/test_boot_bench_adapter.c -o "$build/boot"
"$build/boot"
${CC:-cc} "$@" tests/test_bench_adapter.c -o "$build/original"
"$build/original"
${CC:-cc} "$@" -DKUI_SCI2_STORAGE_GUI=1 -c -o "$build/gui.o"
