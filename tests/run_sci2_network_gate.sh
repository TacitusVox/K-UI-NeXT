#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# Host only. The gate and session see simulated cards, never a live volume.
set -eu
cd "$(dirname "$0")/.."
build=$(mktemp -d "${TMPDIR:-/tmp}/kui-sci2-gate.XXXXXXXX")
trap 'rm -rf "$build"' EXIT
export ASAN_OPTIONS=${ASAN_OPTIONS:-detect_leaks=0}
export UBSAN_OPTIONS=${UBSAN_OPTIONS:-halt_on_error=1}
${CC:-cc} -std=c11 -O1 -g -Wall -Wextra -Werror -Wpedantic \
    -fsanitize=address,undefined -fno-omit-frame-pointer \
    -ffunction-sections -fdata-sections -Wl,--gc-sections \
    -Iinclude -I.deps/fatfs/source -Itests/stubs -Isrc/dreamcast \
    -Ifirmware/kui-wifi/components/kwlink/include -Isrc/loader -Isrc/experimental/sci2 \
    -DKUI_SCI2_RIPPER=1 -DKUI_SCI2_FTP=1 -DKUI_SCI2_STORAGE_GUI=1 -DKUI_SCI2_WINDOW_TEST=1 \
    tests/test_sci2_network_gate.c src/dreamcast/sci2_gate.c src/dreamcast/sci2_session.c \
    src/dreamcast/storage_session.c src/core/data.c src/core/diskio.c -o "$build/gate"
"$build/gate"
