#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# Real SCI2 session, gate and FatFs with simulated SH-4 hardware. Images are
# opened read-only. Tests send writes to a private sector in the child process.
set -eu
cd "$(dirname "$0")/.."
build=$(mktemp -d "${TMPDIR:-/tmp}/kui-sci2-native.XXXXXXXX")
trap 'rm -rf "$build"' EXIT
export ASAN_OPTIONS=${ASAN_OPTIONS:-detect_leaks=0}
export UBSAN_OPTIONS=${UBSAN_OPTIONS:-halt_on_error=1}
fat=.deps/fatfs/source
[ -d "$fat" ] || fat=fatfs/source
set -- -std=c11 -O1 -g -Wall -Wextra -Werror -Wpedantic \
    -fsanitize=address,undefined -fno-omit-frame-pointer -fno-pie -no-pie \
    -Iinclude -I"$fat" "$fat/ff.c" "$fat/ffunicode.c"
sed 's/^#define FF_USE_MKFS 0$/#define FF_USE_MKFS 1/' config/ffconf.h >"$build/formatter.h"
${CC:-cc} "$@" -include "$build/formatter.h" tests/format_fatfs_fixture.c -o "$build/format"
set -- "$@" -ffunction-sections -fdata-sections -Wl,--gc-sections -Wl,--wrap=f_mount,--wrap=aligned_alloc \
    -Itests/stubs -Isrc/dreamcast -Isrc/loader -Isrc/experimental/sci2 \
    -Ifirmware/kui-wifi/components/kwlink/include \
    -DKUI_SCI2_RIPPER=1 -DKUI_SCI2_FTP=1 -DKUI_SCI2_STORAGE_GUI=1 \
    -DKUI_SCI2_NATIVE_GUI=1 -DKUI_SCI2_WINDOW_TEST=1 \
    tests/test_sci2_native.c src/dreamcast/sci2_session.c src/dreamcast/sci2_gate.c \
    src/dreamcast/storage_session.c src/dreamcast/sci2_native.c \
    src/core/data.c src/core/diskio.c
${CC:-cc} "$@" -o "$build/native"
${CC:-cc} "$@" -DKUI_SCI2_SPECIAL_GUI=1 src/dreamcast/sci2_check.c -o "$build/special"
for fmt in fat32 exfat; do
    "$build/format" "$fmt" "$build/$fmt.img"
    "$build/native" "$fmt" "$build/$fmt.img"
    "$build/special" "$fmt" "$build/$fmt.img"
done
