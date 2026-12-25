#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# Experiment only (option E2 of the study), never a source change: build_probe.sh with the scratch copy of
# vmu_native_exit.c's crt_bootstrap() also accepting a BSS clear that begins inside the image when every byte from
# there to the image end is zero. usage: EXTRA_DEF=... build_probe_e2.sh KUI_TREE OUT_BINARY
set -e
H=$(cd "$(dirname "$0")" && pwd); TREE=$(readlink -f "$1"); OUT=$(readlink -f "$2")
W=$(mktemp -d); trap 'rm -rf "${W:?}"' EXIT
python3 -I "$H/instrument.py" "$TREE/src/core/vmu_native_layout.c" "$W/vmu_native_layout.c"
python3 -I "$H/instrument.py" "$TREE/src/core/vmu_native_exit.c" "$W/exit0.c"
python3 -I - "$W/exit0.c" "$W/vmu_native_exit.c" <<'PY'
import sys
s=open(sys.argv[1]).read()
old="       physical(begin)!=physical(load)+(uint32_t)bytes ||\n"
assert s.count(old)==1
new=("       (physical(begin)!=physical(load)+(uint32_t)bytes && !(physical(begin)>physical(load) &&\n"
     "        physical(begin)<physical(load)+(uint32_t)bytes && lt_zero_from(p,bytes,physical(begin)-physical(load)))) ||\n")
s=s.replace(old,new)
s=s.replace("static bool crt_bootstrap(","static bool lt_zero_from(const uint8_t *p,size_t n,size_t at) {for(;at<n;at++) if(p[at]) return false;return true;}\nstatic bool crt_bootstrap(",1)
open(sys.argv[2],'w').write(s)
PY
cd "$TREE"
SRC="src/core/vmu_native_program.c src/core/vmu_native_cache_seed.c src/core/vmu_native_resolution_cache.c src/core/vmu_native_discovery.c $W/vmu_native_layout.c src/core/vmu_native_heap.c $W/vmu_native_exit.c src/core/vmu_native_patch.c src/core/native_sdk_sci_family.c src/core/vmu_native_discovery_pd109.c src/core/vmu_native_discovery_pd107.c src/core/hash.c src/core/data.c src/core/native_scan_index.c"
DEF="-DKUI_NATIVE_EXIT_RULE_FORMS=1 -DKUI_NATIVE_EXIT_RULES=1 -DKUI_NATIVE_LAYOUT_RULES=1 -DKUI_NATIVE_HEAP_V201=1 -DKUI_NATIVE_EARLY_SDK=1 -DKUI_NATIVE_EARLY_SDK_DISCOVERY=1 -DKUI_NATIVE_PD107=1 -DKUI_NATIVE_PD107_DISCOVERY=1 -DKUI_NATIVE_ZERO_TAIL=1 -DKUI_NATIVE_ZERO_TAIL_ALLOWED=1 -DKUI_NATIVE_HEAP_RESTART_CALL=1 -DKUI_NATIVE_HEAP_RESTART_CALL_ALLOWED=1 -DKUI_NATIVE_EARLY_P2_FORM2=1 -DKUI_NATIVE_EARLY_P2_FORM2_ALLOWED=1 -DKUI_NATIVE_LATE_ROUTE=1 -DKUI_NATIVE_LATE_ROUTE_ALLOWED=1 ${EXTRA_DEF:-}"
cc -std=c11 -O1 -g -w $DEF -I include -I src/core "$H/lt_probe.c" $SRC -o "$OUT"
