#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# The after counts (docs/kui-launch-prep-speed-spec.md 9, "Instruction counts after"): the spec's kspeed_count.sh
# (docs/evidence/kui-launch-prep-speed-spec/) with native_scan_index.c linked where the tree has it, the scan index's
# open counted as well, and the program's total. Run on the delivered tree with
# EXTRA_DEF="-DKUI_NATIVE_SCAN_INDEX=1 -DKUI_NATIVE_GMCACHE_LIST=1" (K-UI's games_retail.o switches).
# The spec's text follows.
# The launch preparation speed spec's before counts (outputs/before-cdda.jsonl, outputs/before-vmu.jsonl). The
# diagnosis's kprep_run.sh, changed: the repository from REPO (default: this checkout), the S5 CD music reader
# 713ffc33dbcf by default (MODULE), and the S2 and round 2b K-UI switches (ZERO_TAIL_MARKS, HEAP_RESTART_DIRECT) on.
# Builds the diagnosis's kprep_count.c in TREE, -O2 like K-UI, and runs ONE first launch per program under callgrind.
# Prints one jsonl line per program with the harness's answer and the inclusive instruction counts (Ir) of the named
# K-UI functions. Game files are read in place; callgrind output stays in WORK and is removed. Host counts only.
# usage: B2_CORPUS=... [VMU=1] [REPO=...] [MODULE=...] kspeed_count.sh TREE WORK ID...
set -e
TREE=$(readlink -f "$1"); WORK=$(readlink -f "$2"); shift 2
H=$(cd "$(dirname "$0")" && pwd); R=${REPO:-$(git -C "$H" rev-parse --show-toplevel)}; EV=$R/docs/evidence
H=$EV/cdda-kui-launch-prep-diagnosis
MODULE=${MODULE:-$EV/cdda-s5-cached-route-bind/retail-native-cdda-713ffc33dbcf.kui}
mkdir -p "$WORK"
python3 -I "$EV/cdda-s3-zero-tail-store-spec/make_fixture.py" "$TREE/tests/test_games_native_cache.c" "$WORK/test_games_native_cache.c"
cp "$H/kprep_count.c" "$WORK/kprep_count.c"
cd "$TREE"
SRC="src/core/vmu_native_program.c src/core/vmu_native_cache_seed.c src/core/vmu_native_resolution_cache.c src/core/vmu_native_discovery.c src/core/vmu_native_layout.c src/core/vmu_native_heap.c src/core/vmu_native_exit.c src/core/vmu_native_patch.c src/core/native_sdk_sci_family.c src/core/vmu_native_discovery_pd109.c src/core/vmu_native_discovery_pd107.c"
[ -f src/core/native_scan_index.c ] && SRC="$SRC src/core/native_scan_index.c"
DEF="-DKUI_NATIVE_EXIT_RULE_FORMS=1 -DKUI_NATIVE_EXIT_RULES=1 -DKUI_NATIVE_LAYOUT_RULES=1 -DKUI_NATIVE_HEAP_V201=1 -DKUI_NATIVE_EARLY_SDK=1 -DKUI_NATIVE_EARLY_SDK_DISCOVERY=1 -DKUI_NATIVE_PD107=1 -DKUI_NATIVE_PD107_DISCOVERY=1 -DKUI_NATIVE_ZERO_TAIL=1 -DKUI_NATIVE_ZERO_TAIL_ALLOWED=1 -DKUI_NATIVE_HEAP_RESTART_CALL=1 -DKUI_NATIVE_HEAP_RESTART_CALL_ALLOWED=1 -DKUI_NATIVE_EARLY_P2_FORM2=1 -DKUI_NATIVE_EARLY_P2_FORM2_ALLOWED=1 -DKUI_NATIVE_LATE_ROUTE=1 -DKUI_NATIVE_LATE_ROUTE_ALLOWED=1 -DKUI_NATIVE_ZERO_TAIL_MARKS=1 -DKUI_NATIVE_HEAP_RESTART_DIRECT=1 -DKUI_NATIVE_HEAP_RESTART_DIRECT_ALLOWED=1 ${EXTRA_DEF:-}"
cc -std=c11 -O2 -g -w -fno-pie -no-pie -Wl,--wrap=kui_sha256_update $DEF -I include -I "$WORK" -I tests \
  "$WORK/kprep_count.c" $SRC src/core/hash.c src/core/data.c -o "$WORK/count"
python3 -I -c "
import sys;sys.path.insert(0,sys.argv[1]);import corpus
c=corpus.load();want=sys.argv[2:]
for i in sorted(c):
    if c[i]['id'].split('-')[0] in want: print(c[i]['id']+'\t'+c[i]['path'])" "$EV/cdda-b2-study-2026-12-05" "$@" > "$WORK/paths.tsv"
FN="kui_sha256_prefix_hash kui_crc32 kui_vmu_native_program_extent kui_vmu_native_heap_start_row_extent kui_vmu_native_program_zero_tail kui_sha256_prefix_digest kui_vmu_native_resolution_cache_build_heap native_repeat_read native_cache_prepare_repeat kui_sha256_update kui_native_scan_open"
while IFS=$'\t' read -r id path; do
  out=$(valgrind --tool=callgrind --callgrind-out-file="$WORK/cg.out" "$WORK/count" "$MODULE" "$id" "$path" 2>/dev/null)
  ann=$(callgrind_annotate --inclusive=yes --threshold=100 "$WORK/cg.out" 2>/dev/null)
  counts=""
  for f in $FN; do
    v=$(printf '%s\n' "$ann" | awk -v f="$f" '{for(i=1;i<=NF;i++) if($i ~ (":" f "( |$|\\[)") || $i ~ (":" f "$")) {gsub(",","",$1);print $1;exit}}')
    counts="$counts,\"$f\":${v:-0}"
  done
  total=$(printf '%s\n' "$ann" | awk '/PROGRAM TOTALS/ {gsub(",","",$1);print $1;exit}')
  counts="$counts,\"total\":${total:-0}"
  CG=cg.out; rm -rf "${WORK:?}/${CG:?}"
  echo "${out%\}}$counts}"
done < "$WORK/paths.tsv"
