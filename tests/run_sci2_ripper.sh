#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# Host tests only. The image trial formats private temporary files.
set -eu
cd "$(dirname "$0")/.."
export CC=${CC:-cc}
export ASAN_OPTIONS=${ASAN_OPTIONS:-detect_leaks=0}
export UBSAN_OPTIONS=${UBSAN_OPTIONS:-halt_on_error=1}
for tool in python3 mkfs.fat fsck.fat mkfs.exfat fsck.exfat; do
    command -v "$tool" >/dev/null || { echo "Missing SCI2 test tool: $tool" >&2; exit 1; }
done
build=$(mktemp -d "${TMPDIR:-/tmp}/kui-sci2-ripper.XXXXXXXX")
trap 'rm -rf "$build"' EXIT

compile_host() {
    $CC -std=c11 -O1 -g -Wall -Wextra -Werror -Wpedantic \
        -fsanitize=address,undefined -fno-omit-frame-pointer \
        -Iinclude -I.deps/fatfs/source -Itests/stubs -Isrc/dreamcast \
        -Ifirmware/kui-wifi/components/kwlink/include "$@"
}

compile_host -DKUI_SCI2_RIPPER=1 -DKUI_SCI_SD_TEST -Isrc/loader \
    src/loader/sci_sd_bus.c tests/test_sci_sd_bus.c -o "$build/lease"
"$build/lease"

compile_host -Isrc/experimental/sci2 tests/test_sci2_ftp_rx.c -o "$build/ftp-rx"
"$build/ftp-rx"

for suite in card writer reader; do
    compile_host -Isrc/experimental/sci2 "tests/test_sci2_$suite.c" \
        src/experimental/sci2/card.c src/experimental/sci2/reader.c -o "$build/$suite"
    "$build/$suite"
done

compile_host -Isrc/experimental/sci2 tests/test_sci2_frames.c src/experimental/sci2/reader.c -o "$build/frames"
"$build/frames"

compile_host -Isrc/experimental/sci2 tests/test_sci2_sh4.c -o "$build/hardware"
"$build/hardware"

for enabled in 0 1; do
    echo "Capture adapter with KUI_SCI2_RIPPER=$enabled"
    compile_host -DKUI_SCI2_RIPPER="$enabled" tests/test_capture_adapter.c \
        src/dreamcast/capture.c src/core/destination.c src/core/data.c -o "$build/capture"
    "$build/capture"
done

compile_host -DKUI_SCI2_RIPPER=1 -Isrc/loader -Isrc/experimental/sci2 \
    -ffunction-sections -fdata-sections -Wl,--gc-sections tests/test_sci2_session.c \
    src/dreamcast/sci2_session.c src/core/data.c src/core/diskio.c src/loader/vmu_backing.c \
    -o "$build/session"
for mode in open bounded read write arm pending-read pending-write pending-sync close; do
    echo "SCI2 session with fault on $mode"
    "$build/session" "$mode"
done

compile_host -DKUI_SCI2_RIPPER=1 -Isrc/loader tests/test_sci2_gate.c \
    src/dreamcast/sci2_gate.c -o "$build/gate"
"$build/gate"

# Expected faults produce verbose logs. Retain the full trace on failure.
python3 tests/test_sci2_trial.py >"$build/trial.log" 2>&1 || {
    cat "$build/trial.log" >&2
    exit 1
}
grep '^PASS ' "$build/trial.log"
