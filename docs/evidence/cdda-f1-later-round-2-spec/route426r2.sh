#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# F-1 later kinds, round 2 spec: K-UI's launch check over the 426 programs, as round 1's route426zt.sh runs it
# (docs/evidence/cdda-f1-later-round-1-spec/route426zt.sh: pd 1.07 round 3's harness, round 1's zero-tail change,
# games_retail.o's switches, the production builder for an original program), with one change: the programs reach
# the harness on its standard input from feed426.py (python3 -I), in the corpus order, never by path.
# Compiled in TREE with games_retail.o's switches and EXTRA_DEF; run with MODULE's word.
# usage: B2_CORPUS=... [EXTRA_DEF=...] route426r2.sh TREE MODULE.kui OUT.jsonl
set -e
TREE=$(readlink -f "$1"); MODULE=$(readlink -f "$2"); OUT=$(readlink -f "$3"); E=$(cd "$(dirname "$0")" && pwd)
R1=$E/../cdda-f1-later-round-1-spec; R3=$E/../cdda-early-sdk-pd107-round-3
W=$(mktemp -d); trap 'rm -rf "$W"' EXIT
python3 -I "$R1/make_route426zt.py" "$R3/route426.c" "$W/route426zt.c"
python3 -I "$E/make_route426r2.py" "$W/route426zt.c" "$W/route426r2.c"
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
  "$W/route426r2.c" $SRC src/core/hash.c src/core/data.c -o "$W/route426"
echo "tree $TREE; module $(sha256sum < "$MODULE" | cut -c1-64); switches: $DEF" >&2
python3 -I -c "
import sys;sys.path.insert(0,sys.argv[1]);import corpus
c=corpus.load();print('\n'.join(c[i]['id']+'\t'+c[i]['path'] for i in sorted(c)))" "$E/../cdda-b2-study-2026-12-05" > "$W/paths.tsv"
test "$(wc -l < "$W/paths.tsv")" = 426
cut -f2 "$W/paths.tsv" | python3 -I "$E/feed426.py" | ASAN_OPTIONS=detect_leaks=0 "$W/route426" "$MODULE" > "$W/rows.jsonl"
python3 -I - "$W/paths.tsv" "$W/rows.jsonl" "$OUT" <<'PY'
import json, sys
ids = [l.split('\t')[0] for l in open(sys.argv[1])]
rows = [json.loads(l) for l in open(sys.argv[2])]
assert len(ids) == len(rows) == 426
with open(sys.argv[3], 'w') as f:
    for i, r in zip(ids, rows):
        r['id'] = i; f.write(json.dumps(r, sort_keys=True) + '\n')
PY
echo "rows $(wc -l < "$OUT")" >&2
