#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# Builds lt_probe.c against a K-UI tree, with instrumented copies of the layout and exit sources and build_gates.sh's
# switches plus EXTRA_DEF (games_retail.o's KUI_NATIVE switches from the K-UI make log).
# usage: EXTRA_DEF=... build_probe.sh KUI_TREE OUT_BINARY
set -e
H=$(cd "$(dirname "$0")" && pwd); TREE=$(readlink -f "$1"); OUT=$(readlink -f "$2")
W=$(mktemp -d); trap 'rm -rf "${W:?}"' EXIT
python3 -I "$H/instrument.py" "$TREE/src/core/vmu_native_layout.c" "$W/vmu_native_layout.c"
python3 -I "$H/instrument.py" "$TREE/src/core/vmu_native_exit.c" "$W/vmu_native_exit.c"
cd "$TREE"
SRC="src/core/vmu_native_program.c src/core/vmu_native_cache_seed.c src/core/vmu_native_resolution_cache.c src/core/vmu_native_discovery.c $W/vmu_native_layout.c src/core/vmu_native_heap.c $W/vmu_native_exit.c src/core/vmu_native_patch.c src/core/native_sdk_sci_family.c src/core/vmu_native_discovery_pd109.c src/core/vmu_native_discovery_pd107.c src/core/hash.c src/core/data.c src/core/native_scan_index.c"
DEF="-DKUI_NATIVE_EXIT_RULE_FORMS=1 -DKUI_NATIVE_EXIT_RULES=1 -DKUI_NATIVE_LAYOUT_RULES=1 -DKUI_NATIVE_HEAP_V201=1 -DKUI_NATIVE_EARLY_SDK=1 -DKUI_NATIVE_EARLY_SDK_DISCOVERY=1 -DKUI_NATIVE_PD107=1 -DKUI_NATIVE_PD107_DISCOVERY=1 -DKUI_NATIVE_ZERO_TAIL=1 -DKUI_NATIVE_ZERO_TAIL_ALLOWED=1 -DKUI_NATIVE_HEAP_RESTART_CALL=1 -DKUI_NATIVE_HEAP_RESTART_CALL_ALLOWED=1 -DKUI_NATIVE_EARLY_P2_FORM2=1 -DKUI_NATIVE_EARLY_P2_FORM2_ALLOWED=1 -DKUI_NATIVE_LATE_ROUTE=1 -DKUI_NATIVE_LATE_ROUTE_ALLOWED=1 ${EXTRA_DEF:-}"
cc -std=c11 -O1 -g -w $DEF -I include -I src/core "$H/lt_probe.c" $SRC -o "$OUT"
