#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# Builds ra_probe.c against a K-UI tree (the scratch tree after scratch_patch.py, or the base tree), with the study's
# switch set (../cdda-looney-tunes-study-2026-12-19/build_probe.sh) plus EXTRA_DEF.
# usage: EXTRA_DEF=... build_probe.sh KUI_TREE OUT_BINARY
set -e
H=$(cd "$(dirname "$0")" && pwd); TREE=$(readlink -f "$1"); OUT=$(readlink -f "$2")
cd "$TREE"
SRC="src/core/vmu_native_program.c src/core/vmu_native_cache_seed.c src/core/vmu_native_resolution_cache.c src/core/vmu_native_discovery.c src/core/vmu_native_layout.c src/core/vmu_native_heap.c src/core/vmu_native_exit.c src/core/vmu_native_patch.c src/core/native_sdk_sci_family.c src/core/vmu_native_discovery_pd109.c src/core/vmu_native_discovery_pd107.c src/core/hash.c src/core/data.c src/core/native_scan_index.c"
DEF="-DKUI_NATIVE_EXIT_RULE_FORMS=1 -DKUI_NATIVE_EXIT_RULES=1 -DKUI_NATIVE_LAYOUT_RULES=1 -DKUI_NATIVE_HEAP_V201=1 -DKUI_NATIVE_EARLY_SDK=1 -DKUI_NATIVE_EARLY_SDK_DISCOVERY=1 -DKUI_NATIVE_PD107=1 -DKUI_NATIVE_PD107_DISCOVERY=1 -DKUI_NATIVE_ZERO_TAIL=1 -DKUI_NATIVE_ZERO_TAIL_ALLOWED=1 -DKUI_NATIVE_HEAP_RESTART_CALL=1 -DKUI_NATIVE_HEAP_RESTART_CALL_ALLOWED=1 -DKUI_NATIVE_EARLY_P2_FORM2=1 -DKUI_NATIVE_EARLY_P2_FORM2_ALLOWED=1 -DKUI_NATIVE_LATE_ROUTE=1 -DKUI_NATIVE_LATE_ROUTE_ALLOWED=1 ${EXTRA_DEF:-}"
cc -std=c11 -O1 -g -w $DEF -I include -I src/core "$H/ra_probe.c" $SRC -o "$OUT"
