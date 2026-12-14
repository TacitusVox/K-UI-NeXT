#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# Fix A1's host cases beside tests/run_native_exit_rules.sh's disccheck state
# (docs/cdda-disc-check-a1-spec.md 5): the stage's production exit loop with
# KUI_NATIVE_DISC_CHECK_PASS on and off, and the persistent worker's host
# test (Makefile.vmu-native-persistent's persistent-host-tests build) with
# the exit rule forms, with and without the switch.
# Usage: tests/run_disc_check_pass.sh [BUILD_DIR]
set -eu
cd "$(dirname "$0")/.."
build=${1:-build/disc-check-pass}
cc=${CC:-cc}
mkdir -p "$build"
export ASAN_OPTIONS=detect_leaks=0
echo "== the stage's exit loop =="
CC="$cc" python3 tests/test_disc_check_pass_stage.py
worker() {
    out=$1; shift
    $cc -std=c11 -O1 -g -Wall -Wextra -Werror -Wpedantic -ffunction-sections -fdata-sections \
        -fsanitize=address,undefined -fno-omit-frame-pointer -fno-pie -no-pie -Iinclude -Isrc/loader \
        -DKUI_VMU_EXPERIMENTAL=1 -DKUI_NATIVE_EXIT_RULE_FORMS=1 "$@" tests/test_vmu_native_persistent.c \
        src/core/vmu_native_heap.c src/core/vmu_native_runtime.c src/core/vmu_native_layout.c src/core/vmu_native_live.c \
        src/core/vmu_native_lifetime.c src/core/vmu_native_profile.c src/core/vmu_native_discovery.c \
        src/core/vmu_native_patch.c src/core/hash.c src/core/data.c src/core/vmu_durable.c src/core/vmu_store.c \
        src/core/vmu_emulation.c src/core/retail_image.c src/loader/vmu_readonly_overlay.c \
        src/loader/vmu_volatile_chain.c src/loader/sd_reader.c src/loader/vmu_backing.c \
        src/dreamcast/sci_sd_storage.c -Wl,--gc-sections -o "$build/$out"
    "$build/$out"
}
echo "== the worker, the switch on =="
worker test-persistent-disc-check -DKUI_NATIVE_DISC_CHECK_PASS=1
echo "== the worker, the switch off =="
worker test-persistent-forms
echo "Disc check pass: the host cases passed"
