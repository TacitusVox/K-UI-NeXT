#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# The screens of boot disc 5 on the PC. Pictures (PPM) go to the folder
# given, or to build/boot5/pages.
set -eu
cd "$(dirname "$0")/.."
out=${1:-build/boot5/pages}
mkdir -p "$out" build/boot5
export ASAN_OPTIONS=${ASAN_OPTIONS:-detect_leaks=0}
export UBSAN_OPTIONS=${UBSAN_OPTIONS:-halt_on_error=1}
${CC:-cc} -std=c11 -Wall -Wextra -Wpedantic -Werror -O1 -g \
    -fsanitize=address,undefined -fno-omit-frame-pointer -fno-pie -no-pie \
    -Iinclude -Itests/stubs -Ithird_party/miniz -DKUI_BOOT_V5=1 -DMINIZ_NO_ARCHIVE_APIS \
    -DMINIZ_NO_STDIO -DMINIZ_NO_TIME -DMINIZ_NO_ZLIB_APIS -DMINIZ_NO_MALLOC \
    tests/test_boot5_ui.c src/bootdisc/ui.c src/bootdisc/draw.c src/apps/boot_splash.c \
    src/apps/splash_art.c src/dreamcast/shell_font.c third_party/miniz/miniz.c -o build/boot5/test-ui
for scene in 1 2 3; do build/boot5/test-ui "$scene" "$out" >/dev/null; done
build/boot5/test-ui 0 "$out"
