#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# The reader's production worker C for the host, with and without fix S, able to bind pd 1.09's controller driver
# (tests/native_driver_restart/harness.c with pad-harness.diff). PROOF is the patched copy, OUT the output folder.
set -e
cd "$PROOF"
CORE="src/core/vmu_native_heap.c src/core/vmu_native_runtime.c src/core/vmu_native_layout.c src/core/vmu_native_live.c src/core/vmu_native_lifetime.c src/core/vmu_native_profile.c src/core/vmu_native_discovery.c src/core/vmu_native_discovery_pd109.c src/core/vmu_native_patch.c src/core/hash.c src/core/data.c src/core/vmu_durable.c src/core/vmu_store.c src/core/vmu_emulation.c src/core/retail_image.c src/loader/vmu_readonly_overlay.c src/loader/vmu_volatile_chain.c src/loader/sd_reader.c src/loader/vmu_backing.c src/dreamcast/sci_sd_storage.c"
FLAGS="-std=c11 -O1 -g -Wall -Wextra -ffunction-sections -fdata-sections -fno-omit-frame-pointer -Iinclude -Isrc/loader -DKUI_VMU_EXPERIMENTAL=1 -DKUI_VMU_NATIVE_PERSISTENT_PROBE=1 -DKUI_VMU_NATIVE_CACHED_CODE=1 -DKUI_NATIVE_DUAL_READERS=1 -DKUI_NATIVE_RA_TICK_OFF_ISOLATION=1 -DKUI_NATIVE_SPLIT_CONTROLLER_ISOLATION=1 -DKUI_NATIVE_SPLIT_CONTROLLER_GENERAL=1 -DKUI_NATIVE_GENERAL_LEAN_LAYOUT=1 -DKUI_NATIVE_READER_DIAGNOSTIC=1 -DKUI_VMU_NATIVE_BACKGROUND=1 -DKUI_NATIVE_READAHEAD=1 -DKUI_NATIVE_TOY_MOVIE_CAPTURE=1 -DKUI_RETAIL_ASYNC_TEST=1 -DKUI_NATIVE_BACKGROUND_COMPACT=1 -DKUI_TOY_SUITE_MODE=66 -DKUI_TOY_WIRE_TITLES=1 -DKUI_TOY_SURVEY_MIXED_PAD=1 -DKUI_NATIVE_HEAP_RESTART=1 -Wno-maybe-uninitialized -fPIC -shared -DKUI_NATIVE_LAYOUT_RULES=1"
PD="-DKUI_NATIVE_EARLY_SDK=1 -DKUI_NATIVE_EARLY_SDK_DISCOVERY=1 -DKUI_NATIVE_HEAP_RESTART_CALL=1 -DKUI_NATIVE_EXIT_RULES=1 -DKUI_NATIVE_EXIT_RULE_FORMS=1 -DKUI_NATIVE_TWIN_START=1"
cc $FLAGS $PD tests/native_driver_restart/harness.c $CORE -o "$OUT/link-off.so"
cc $FLAGS $PD -DKUI_NATIVE_DRIVER_RESTART=1 tests/native_driver_restart/harness.c $CORE -o "$OUT/link-on.so"
