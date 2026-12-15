#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# The spec's line split and after estimate (outputs/lines-cd.jsonl, outputs/index426.jsonl, outputs/after-est.jsonl),
# as run for the spec. Counts only; no program bytes are kept.
#   WORK must hold the -O2 harness `count` built by kspeed_count.sh for the mode (CD music: VMU unset; VMU=1 for the
#   Virtual VMU On form) and its paths.tsv. This script adds an -O0 --coverage build of the same harness in WORK/gcov,
#   the scratch prototype of the index's building step (index_proto.c, -O2) in WORK/proto, and for each ID:
#   callgrind per-line Ir of one first launch, gcov per-line counts of the same launch, lines.py's walk/candidate
#   split, the prototype's class counts and its callgrind count of build(), then after.py's estimate.
# usage: B2_CORPUS=... [VMU=1] [REPO=...] [MODULE=...] kspeed_lines.sh TREE WORK MODE(cd|vmu) ID...
set -e
TREE=$(readlink -f "$1"); WORK=$(readlink -f "$2"); MODE=$3; shift 3
H=$(cd "$(dirname "$0")" && pwd); R=${REPO:-$(git -C "$H" rev-parse --show-toplevel)}; EV=$R/docs/evidence
M=${MODULE:-$EV/cdda-s5-cached-route-bind/retail-native-cdda-713ffc33dbcf.kui}
DEF=$(grep '^DEF=' "$H/kspeed_count.sh" | sed 's/^DEF="//; s/ ${EXTRA_DEF:-}"$//')
SRC="src/core/vmu_native_program.c src/core/vmu_native_cache_seed.c src/core/vmu_native_resolution_cache.c src/core/vmu_native_discovery.c src/core/vmu_native_layout.c src/core/vmu_native_heap.c src/core/vmu_native_exit.c src/core/vmu_native_patch.c src/core/native_sdk_sci_family.c src/core/vmu_native_discovery_pd109.c src/core/vmu_native_discovery_pd107.c"
G=$WORK/gcov; P=$WORK/proto; mkdir -p "$G" "$P"
if [ ! -x "$G/count" ]; then
  (cd "$G" && for f in $SRC; do cc -std=c11 -O0 -g -w --coverage -fno-pie -no-pie $DEF -I "$TREE/include" -I "$WORK" -I "$TREE/tests" -c "$TREE/$f" -o "$(basename "$f" .c).o"; done
   cc -std=c11 -O0 -w -fno-pie -no-pie -Wl,--wrap=kui_sha256_update $DEF -I "$TREE/include" -I "$WORK" -I "$TREE/tests" \
     "$WORK/kprep_count.c" *.o "$TREE/src/core/hash.c" "$TREE/src/core/data.c" --coverage -o count)
fi
[ -x "$P/index_proto" ] || cc -std=c11 -O2 -g "$H/index_proto.c" -o "$P/index_proto"
export SRC_DIR=$TREE/src/core
for id in "$@"; do
  F=$(grep "^$id-" "$WORK/paths.tsv" | head -1 | cut -f2); B=$(stat -c %s "$F")
  valgrind --tool=callgrind --callgrind-out-file="$WORK/cg.out" "$WORK/count" "$M" "$id" "$F" >/dev/null 2>&1
  callgrind_annotate --auto=yes --show-percs=no "$WORK/cg.out" > "$WORK/ann-$MODE-$id.txt" 2>/dev/null
  SC=$(callgrind_annotate --inclusive=yes --threshold=100 "$WORK/cg.out" 2>/dev/null | awk '
    / [^ ]*:kui_vmu_native_resolution_cache_build_heap( |$)| [^ ]*:kui_vmu_native_program_extent( |$)| [^ ]*:kui_vmu_native_heap_start_row_extent( |$)/ {
      gsub(",","",$1); s+=$1} END {print s+0}')
  rm -f "$G"/*.gcda; (cd "$G" && ./count "$M" "$id" "$F" >/dev/null)
  O=$G/o-$MODE-$id; rm -rf "${O:?}"; mkdir -p "$O"; (cd "$O" && for f in ../*.gcno; do gcov -o .. "${f%.gcno}.c" >/dev/null 2>&1; done)
  L=$(python3 -I "$H/lines.py" "$WORK/ann-$MODE-$id.txt" "$O" "$B")
  X=$("$P/index_proto" "$F" "$id")
  valgrind --tool=callgrind --callgrind-out-file="$WORK/cgi.out" "$P/index_proto" "$F" x >/dev/null 2>&1
  II=$(callgrind_annotate --inclusive=yes "$WORK/cgi.out" 2>/dev/null | grep "index_proto.c:build " | head -1 | awk '{gsub(",","",$1);print $1}')
  A=$(python3 -I "$H/after.py" "$WORK/ann-$MODE-$id.txt" "$O" "$B" "$X" "$SC" "$II")
  echo "{\"mode\":\"$MODE\",\"id\":\"$id\",\"bytes\":$B,\"lines\":$L,\"index\":$X,\"r\":$A}"
  for c in cg.out cgi.out; do rm -rf "${WORK:?}/${c:?}"; done
done
