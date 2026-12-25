#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
set -eu
cd "$(dirname "$0")/.."
export ASAN_OPTIONS=${ASAN_OPTIONS:-detect_leaks=0}
export UBSAN_OPTIONS=${UBSAN_OPTIONS:-halt_on_error=1}
out=build/boot5/v4/test-art
${CC:-cc} -std=c11 -Wall -Wextra -Wpedantic -Werror -O1 -g \
    -fsanitize=address,undefined -fno-omit-frame-pointer -fno-pie -no-pie \
    -Iinclude -Itests/stubs -Ithird_party/miniz -DKUI_BOOT_V4=1 \
    -DKUI_SCI2_BOOT=1 -DKUI_BOOT_READONLY=0 -DMINIZ_NO_ARCHIVE_APIS \
    -DMINIZ_NO_STDIO -DMINIZ_NO_TIME -DMINIZ_NO_ZLIB_APIS -DMINIZ_NO_MALLOC \
    tests/test_boot_v4.c src/apps/splash_art.c src/core/boot_ui.c \
    src/dreamcast/boot_draw.c src/dreamcast/shell_font.c third_party/miniz/miniz.c -o "$out"
for n in 0 1 2; do "$out" "$n" 0; done
"$out" 1 1
"$out" 2 2
"$out" 0 1
