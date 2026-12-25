#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# Reruns this folder's checks into outputs/. The programs stay where they are.
# usage: B2_CORPUS=<the corpus folder> run.sh WORK_DIR   (a scratch folder outside the tree; the tree needs .deps)
set -e
: "${B2_CORPUS:?set B2_CORPUS to the corpus folder}"
H=$(cd "$(dirname "$0")" && pwd);T=$(git -C "$H" rev-parse --show-toplevel);W=$(mkdir -p "${1:?usage: run.sh WORK_DIR}" && readlink -f "$1")
O=$H/outputs;mkdir -p "$O";cd "$T"
python3 -I "$H/pd202.py" > "$O/pd202.txt"
python3 -I "$H/prototype.py" "$T" "$W"
SRC="vmu_native_program vmu_native_cache_seed vmu_native_discovery vmu_native_layout vmu_native_heap vmu_native_exit vmu_native_patch native_sdk_sci_family vmu_native_discovery_pd109 vmu_native_discovery_pd107 hash data native_scan_index"
( source .deps/kos/environ.sh >/dev/null 2>&1; make -n -B -f Makefile.dc BUILD_ID=000000000000 $(for s in $SRC vmu_native_resolution_cache;do echo build/dc/src/core/$s.o;done) ) > "$W/lines.txt" 2>/dev/null
sw() { grep -E " -c src/core/$1\.c " "$W/lines.txt" | head -1 | tr ' ' '\n' | grep -E '^-DKUI_' | grep -v KUI_BUILD_ID | tr '\n' ' '; }
objs=""
for s in $SRC;do
  f=src/core/$s.c;[ -e "$W/$s.c" ] && f=$W/$s.c
  cc -std=c11 -O2 -w $(sw $s) -I "$H" -I include -I src/core -c "$f" -o "$W/$s.o";objs="$objs $W/$s.o"
done
cc -std=c11 -O2 -w $(sw vmu_native_resolution_cache) -I include -I src/core -I "$H" "$H/gates.c" "$H/proto.c" \
  src/core/vmu_native_stage_placement.c $objs -o "$W/gates"
python3 -I - "$T/docs/evidence/cdda-b2-study-2026-12-05" > "$W/paths.txt" <<'P'
import sys; sys.path.insert(0, sys.argv[1]); import corpus
c = corpus.load()
for i in sorted(c, key=lambda i: int(i.split('-')[0])): print(i.split('-')[0] + '\t' + c[i]['path'])
P
"$W/gates" "$(sed -n 's/^156\t//p' "$W/paths.txt")" 7ff < "$W/paths.txt" > "$O/gates.txt"
