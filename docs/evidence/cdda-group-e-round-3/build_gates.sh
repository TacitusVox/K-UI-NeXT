#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# Group E round 3 study: the group E study's build_gates.sh (../cdda-group-e-study/build_gates.sh) with one change:
# native_scan_index.c is linked, which K-UI 0bc8f83d42a4's discovery and layout need (KUI_NATIVE_SCAN_INDEX). Builds
# that study's ge_gates.c in a K-UI tree. EXTRA_DEF: games_retail.o's KUI_NATIVE switches from the K-UI make log,
# without KUI_NATIVE_ZERO_TAIL_MARKS (ge_gates.c calls the extent with the older signature).
# usage: EXTRA_DEF=... build_gates.sh KUI_TREE OUT_BINARY
set -e
H=$(cd "$(dirname "$0")/../cdda-group-e-study" && pwd); TREE=$(readlink -f "$1"); OUT=$(readlink -f "$2")
cd "$TREE"
SRC="src/core/vmu_native_program.c src/core/vmu_native_cache_seed.c src/core/vmu_native_resolution_cache.c src/core/vmu_native_discovery.c src/core/vmu_native_layout.c src/core/vmu_native_heap.c src/core/vmu_native_exit.c src/core/vmu_native_patch.c src/core/native_sdk_sci_family.c src/core/vmu_native_discovery_pd109.c src/core/vmu_native_discovery_pd107.c src/core/hash.c src/core/data.c src/core/native_scan_index.c"
DEF="-DKUI_NATIVE_EXIT_RULE_FORMS=1 -DKUI_NATIVE_EXIT_RULES=1 -DKUI_NATIVE_LAYOUT_RULES=1 -DKUI_NATIVE_HEAP_V201=1 -DKUI_NATIVE_EARLY_SDK=1 -DKUI_NATIVE_EARLY_SDK_DISCOVERY=1 -DKUI_NATIVE_PD107=1 -DKUI_NATIVE_PD107_DISCOVERY=1 -DKUI_NATIVE_ZERO_TAIL=1 -DKUI_NATIVE_ZERO_TAIL_ALLOWED=1 -DKUI_NATIVE_HEAP_RESTART_CALL=1 -DKUI_NATIVE_HEAP_RESTART_CALL_ALLOWED=1 -DKUI_NATIVE_EARLY_P2_FORM2=1 -DKUI_NATIVE_EARLY_P2_FORM2_ALLOWED=1 -DKUI_NATIVE_LATE_ROUTE=1 -DKUI_NATIVE_LATE_ROUTE_ALLOWED=1 ${EXTRA_DEF:-}"
cc -std=c11 -O1 -g -w $DEF -I include "$H/ge_gates.c" $SRC -o "$OUT"
echo "built $OUT from $TREE ($(cat "$TREE/.commit" 2>/dev/null)); switches: $DEF"
