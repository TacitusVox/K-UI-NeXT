#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# Build both CD boot variants against the host SCI2 hardware double. Only
# the fixture generator can format, and the test opens its images read-only.
set -eu
cd "$(dirname "$0")/.."
build=$(mktemp -d "${TMPDIR:-/tmp}/kui-sci2-boot.XXXXXXXX")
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
    -DKUI_SCI2_BOOT=1 -DKUI_SCI2_FTP=1 -DKUI_SCI2_STORAGE_GUI=1 \
    -DKUI_SCI2_NATIVE_GUI=1 -DKUI_SCI2_WINDOW_TEST=1 \
    tests/test_sci2_boot.c src/dreamcast/boot_storage.c src/dreamcast/sci2_session.c \
    src/core/data.c src/core/diskio.c
${CC:-cc} "$@" -DKUI_BOOT_READONLY=1 -include config/boot-readonly.h -o "$build/ro"
${CC:-cc} "$@" -DKUI_BOOT_READONLY=0 src/dreamcast/sci2_native.c -o "$build/rw"
# Boot disc 5's card port: the same double, with its own cases.
v5=
for arg in "$@"; do
    [ "$arg" = tests/test_sci2_boot.c ] && arg=tests/test_boot5_card.c
    v5="$v5 $arg"
done
# shellcheck disable=SC2086
${CC:-cc} $v5 -DKUI_BOOT5=1 -DKUI_BOOT_READONLY=1 -include config/boot-readonly.h -o "$build/v5"
for fmt in fat32 exfat; do
    "$build/format" "$fmt" "$build/$fmt.img"
    "$build/ro" "$fmt" "$build/$fmt.img"
    "$build/rw" "$fmt" "$build/$fmt.img"
    "$build/v5" "$fmt" "$build/$fmt.img"
done
