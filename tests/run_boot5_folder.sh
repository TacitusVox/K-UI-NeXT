#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# Boot disc 5: the pack tool, the pack reader, and compare and install on
# FAT32 and exFAT card images (host only).
set -eu
cd "$(dirname "$0")/.."
build=$(mktemp -d "${TMPDIR:-/tmp}/kui-boot5-folder.XXXXXXXX")
trap 'rm -rf "$build"' EXIT
export ASAN_OPTIONS=${ASAN_OPTIONS:-detect_leaks=1}
export UBSAN_OPTIONS=${UBSAN_OPTIONS:-halt_on_error=1}
fat=.deps/fatfs/source
[ -d "$fat" ] || fat=fatfs/source
python3 -B tests/test_pack_boot_disc.py "$build"
sed 's/^#define FF_USE_MKFS 0$/#define FF_USE_MKFS 1/' config/ffconf.h >"$build/formatter.h"
set -- -std=c11 -O1 -g -Wall -Wextra -Werror -Wpedantic \
    -fsanitize=address,undefined -fno-omit-frame-pointer -Iinclude -I"$fat"
${CC:-cc} "$@" -include "$build/formatter.h" tests/format_fatfs_fixture.c "$fat/ff.c" "$fat/ffunicode.c" -o "$build/format"
${CC:-cc} "$@" -ffunction-sections -fdata-sections -Wl,--gc-sections tests/test_boot5_folder.c \
    src/bootdisc/folder.c src/bootdisc/pack.c src/core/data.c src/core/diskio.c "$fat/ff.c" "$fat/ffunicode.c" -o "$build/folder"
${CC:-cc} "$@" -Itests/stubs -Isrc/dreamcast -DKUI_BOOT5=1 -ffunction-sections -fdata-sections -Wl,--gc-sections \
    tests/test_boot5_drive.c src/bootdisc/disc_pack.c src/bootdisc/pack.c src/bootmeasure/disc_table.c src/bootstage/stage1_load.c \
    src/core/data.c -o "$build/drive"
"$build/drive"
pids=
for fmt in fat32 exfat; do
    ( "$build/format" "$fmt" "$build/$fmt.img" && "$build/folder" "$build/$fmt.img" "$build/a.bin" "$build/b.bin" ) >"$build/$fmt.log" 2>&1 &
    pids="$pids $!"
done
bad=0
for pid in $pids; do wait "$pid" || bad=1; done
cat "$build/fat32.log" "$build/exfat.log"
exit $bad
