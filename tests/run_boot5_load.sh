#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# The loader of boot disc 5 on FAT32 and exFAT card images (host only).
set -eu
cd "$(dirname "$0")/.."
build=$(mktemp -d "${TMPDIR:-/tmp}/kui-boot5-load.XXXXXXXX")
trap 'rm -rf "$build"' EXIT
export ASAN_OPTIONS=${ASAN_OPTIONS:-detect_leaks=1}
export UBSAN_OPTIONS=${UBSAN_OPTIONS:-halt_on_error=1}
fat=.deps/fatfs/source
[ -d "$fat" ] || fat=fatfs/source
set -- -std=c11 -O1 -g -Wall -Wextra -Werror -Wpedantic \
    -fsanitize=address,undefined -fno-omit-frame-pointer -fno-pie -no-pie \
    -Iinclude -I"$fat" "$fat/ff.c" "$fat/ffunicode.c"
sed 's/^#define FF_USE_MKFS 0$/#define FF_USE_MKFS 1/' config/ffconf.h >"$build/formatter.h"
${CC:-cc} "$@" -include "$build/formatter.h" tests/format_fatfs_fixture.c -o "$build/format"
${CC:-cc} "$@" -ffunction-sections -fdata-sections -Wl,--gc-sections -Wl,--wrap=aligned_alloc \
    -Isrc/bootdisc tests/test_boot5_load.c src/bootdisc/check.c src/bootdisc/load.c src/bootdisc/pack.c \
    src/core/boot_image.c src/core/boot_volume.c src/core/storage_policy.c src/core/runtime_image.c \
    src/core/data.c src/core/diskio.c -o "$build/load"
# Getting over a failed read: the same loader behind a double for the ports.
${CC:-cc} "$@" -ffunction-sections -fdata-sections -Wl,--gc-sections -Wl,--wrap=aligned_alloc \
    -DKUI_BOOT5=1 -Isrc/bootdisc -Isrc/dreamcast -Itests/stubs tests/test_boot5_session.c \
    src/bootdisc/check.c src/bootdisc/load.c src/bootdisc/pack.c src/bootdisc/session.c \
    src/core/boot_image.c src/core/boot_volume.c src/core/storage_policy.c src/core/runtime_image.c \
    src/core/data.c src/core/diskio.c -o "$build/session"
for fmt in fat32 exfat; do
    "$build/format" "$fmt" "$build/$fmt.img"
    cp "$build/$fmt.img" "$build/fresh.img"
    "$build/load" "$build/$fmt.img"
    "$build/session" "$build/fresh.img"
done
