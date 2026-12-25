#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# Native GUI capture selection and guarded scratch against private FAT images.
set -eu
cd "$(dirname "$0")/.."
export CC=${CC:-cc}
export ASAN_OPTIONS=${ASAN_OPTIONS:-detect_leaks=0}
export UBSAN_OPTIONS=${UBSAN_OPTIONS:-halt_on_error=1}
build=$(mktemp -d "${TMPDIR:-/tmp}/kui-sci2-special-rip.XXXXXXXX")
trap 'rm -rf "$build"' EXIT

$CC -std=c11 -O1 -g -Wall -Wextra -Werror -Wpedantic \
    -fsanitize=address,undefined -fno-omit-frame-pointer \
    -Iinclude -I.deps/fatfs/source -Itests/stubs -Isrc/dreamcast \
    -Ifirmware/kui-wifi/components/kwlink/include \
    -DKUI_SCI2_RIPPER=1 -DKUI_SCI2_STORAGE_GUI=1 -DKUI_SCI2_NATIVE_GUI=1 \
    -DKUI_SCI2_SPECIAL_GUI=1 tests/test_capture_adapter.c \
    src/dreamcast/capture.c src/core/destination.c src/core/data.c -o "$build/capture"
"$build/capture"

python3 tests/test_sci2_trial.py --native >"$build/trial.log" 2>&1 || {
    tail -70 "$build/trial.log" >&2
    exit 1
}
grep '^PASS ' "$build/trial.log"
