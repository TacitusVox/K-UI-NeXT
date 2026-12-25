#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# Exercise the diagnostic on disposable, host-only images. Only the fixture
# generator gets formatting support. The test opens both images read-only.
set -eu
cd "$(dirname "$0")/.."
build=$(mktemp -d "${TMPDIR:-/tmp}/kui-sci2-compare.XXXXXXXX")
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
${CC:-cc} "$@" -ffunction-sections -fdata-sections -Wl,--gc-sections \
    -Wl,--wrap=f_mount,--wrap=disk_write \
    -Itests/stubs -Isrc/dreamcast -Isrc/loader -Isrc/experimental/sci2 \
    -Ifirmware/kui-wifi/components/kwlink/include \
    -DKUI_SCI2_RIPPER=1 -DKUI_SCI2_FTP=1 -DKUI_SCI2_STORAGE_GUI=1 \
    tests/test_sci2_compare.c src/dreamcast/sci2_check.c src/dreamcast/sci2_gate.c \
    src/core/data.c src/core/diskio.c -o "$build/compare"
for fmt in fat32 exfat; do
    "$build/format" "$fmt" "$build/$fmt.img"
    "$build/compare" "$fmt" "$build/$fmt.img"
done
