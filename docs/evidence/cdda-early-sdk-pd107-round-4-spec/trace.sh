#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# trace.sh: the pd 1.07 round 4 spec's 3.1 (which check refuses each program). Round 3's check-4
# harness (route426.c, K-UI's launch check as games_retail.o has it) compiled in TREE, run on the named
# corpus ids, with the "TRACE" lines of instrument.py (or none, on a plain tree) and K-UI's own result.
# usage, from the repository root:
#   B2_CORPUS=... [EXTRA_DEF=-DSCRATCH_PD107_D2] bash docs/evidence/cdda-early-sdk-pd107-round-4-spec/trace.sh \
#       TREE MODULE.kui ID...
# TREE: a scratch copy of the source (instrumented by instrument.py, or patched by make_r4_proto.py).
# MODULE: the CD music reader whose word and lease K-UI reads (round 3's retail-native-cdda-36dda6dc085a.kui).
# Prints the program folders, the TRACE lines (stderr) and one JSON row per program (stdout). No program bytes.
set -e
R=$(git rev-parse --show-toplevel)
TREE=$(readlink -f "$1"); MODULE=$(readlink -f "$2"); shift 2
E=$R/docs/evidence/cdda-early-sdk-pd107-round-3
W=$(mktemp -d); trap 'rm -rf "$W"' EXIT
cd "$TREE"
python3 -I - tests/test_games_native_cache.c "$W/test_games_native_cache.c" <<'PY'
import sys
s = open(sys.argv[1]).read()
head = ("    bool *proof,uint32_t *layout_rule,bool heap_v201) {\n    io.allocator_seen=heap_v201;\n")
assert s.count(head) == 1
s = s.replace(head, head + "    if(!io.authored_resolution) {++io.builds;return kui_vmu_native_resolution_cache_build_heap(image,bytes,"
              "address,wire,wire_bytes,out,marks,rules,proof,layout_rule,heap_v201);}\n")
open(sys.argv[2], 'w').write(s)
PY
SRC="src/core/vmu_native_program.c src/core/vmu_native_cache_seed.c src/core/vmu_native_resolution_cache.c src/core/vmu_native_discovery.c src/core/vmu_native_layout.c src/core/vmu_native_heap.c src/core/vmu_native_exit.c src/core/vmu_native_patch.c src/core/native_sdk_sci_family.c src/core/vmu_native_discovery_pd109.c src/core/vmu_native_discovery_pd107.c"
DEF="-DKUI_NATIVE_EXIT_RULE_FORMS=1 -DKUI_NATIVE_EXIT_RULES=1 -DKUI_NATIVE_LAYOUT_RULES=1 -DKUI_NATIVE_HEAP_V201=1 -DKUI_NATIVE_EARLY_SDK=1 -DKUI_NATIVE_EARLY_SDK_DISCOVERY=1 -DKUI_NATIVE_PD107=1 -DKUI_NATIVE_PD107_DISCOVERY=1 ${EXTRA_DEF:-}"
cc -std=c11 -O1 -g -w -fno-pie -no-pie -Wl,--wrap=kui_sha256_update $DEF -I include -I "$W" -I tests \
  "$E/route426.c" $SRC src/core/hash.c src/core/data.c -o "$W/route426"
python3 -I -c "
import sys;sys.path.insert(0,sys.argv[1]);import corpus
c=corpus.load();want=sys.argv[2:]
print('\n'.join(c[i]['path'] for i in sorted(c) if any(c[i]['id'].split('-')[0]==w for w in want)))" \
  "$R/docs/evidence/cdda-b2-study-2026-12-05" "$@" > "$W/paths.txt"
sed 's#.*/games/##' "$W/paths.txt" >&2
xargs -d '\n' "$W/route426" "$MODULE" < "$W/paths.txt"
