#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
set -eu
cd "$(dirname "$0")/.."
build=$(mktemp -d "${TMPDIR:-/tmp}/kui-boot-sd.XXXXXXXX")
trap 'rm -rf "$build"' EXIT
export ASAN_OPTIONS=${ASAN_OPTIONS:-detect_leaks=0}
export UBSAN_OPTIONS=${UBSAN_OPTIONS:-halt_on_error=1}
fat=.deps/fatfs/source
[ -d "$fat" ] || fat=fatfs/source
for readonly in 1 0; do
    ${CC:-cc} -std=c11 -O1 -g -Wall -Wextra -Werror -Wpedantic \
        -fsanitize=address,undefined -fno-omit-frame-pointer -fno-pie -no-pie \
        -Itests/storage_stubs -Itests/stubs -Itests/apps_stubs -Iinclude -I"$fat" \
        -Ifirmware/kui-wifi/components/kwlink/include \
        -DKUI_SCI2_BOOT=1 -DKUI_BOOT_READONLY="$readonly" \
        src/core/data.c src/core/diskio.c src/core/storage_policy.c \
        tests/test_boot_sd.c -o "$build/route"
    "$build/route"
    ${CC:-cc} -std=c11 -Wall -Wextra -Werror -Iinclude \
        -DKUI_SCI2_BOOT=1 -DKUI_BOOT_READONLY="$readonly" \
        tests/test_boot_ui.c src/core/boot_ui.c -o "$build/menu"
    "$build/menu"
done
