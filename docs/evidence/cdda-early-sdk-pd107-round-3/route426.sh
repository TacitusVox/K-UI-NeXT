#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# pd 1.07 round 3, check 4 (docs/cdda-early-sdk-pd107-round-3-spec.md 5): K-UI's launch check (route426.c) over the
# 426 programs, read in place. Round 2's check 6 harness. Compiles route426.c in TREE (a clean worktree: the base
# K-UI's source 3ec361b0, or this round's) with games_retail.o's switches for that tree (pd107: round 2's, which this
# round keeps; K-UI's RAM-end withdraw value is the test's variable, set to 1 in route426.c where the tree has it),
# and runs it with MODULE's published word and lease.
# The one change to the test's fixture: for an original program, fixture_build_heap calls the production
# builder first (before the fixture takes any flag off), as route59.sh did.
# usage: B2_CORPUS=... route426.sh TREE MODULE.kui OUT.jsonl [pd107]
set -e
TREE=$(readlink -f $1); MODULE=$(readlink -f $2); OUT=$(readlink -f $3); E=$(cd "$(dirname "$0")" && pwd)
W=$(mktemp -d); trap 'rm -rf "$W"' EXIT
cd $TREE
python3 -I - tests/test_games_native_cache.c $W/test_games_native_cache.c <<'PY'
import sys
s = open(sys.argv[1]).read()
head = ("    bool *proof,uint32_t *layout_rule,bool heap_v201) {\n    io.allocator_seen=heap_v201;\n")
assert s.count(head) == 1
s = s.replace(head, head + "    if(!io.authored_resolution) {++io.builds;return kui_vmu_native_resolution_cache_build_heap(image,bytes,"
              "address,wire,wire_bytes,out,marks,rules,proof,layout_rule,heap_v201);}\n")
open(sys.argv[2], 'w').write(s)
PY
SRC="src/core/vmu_native_program.c src/core/vmu_native_cache_seed.c src/core/vmu_native_resolution_cache.c src/core/vmu_native_discovery.c src/core/vmu_native_layout.c src/core/vmu_native_heap.c src/core/vmu_native_exit.c src/core/vmu_native_patch.c src/core/native_sdk_sci_family.c src/core/vmu_native_discovery_pd109.c"
DEF="-DKUI_NATIVE_EXIT_RULE_FORMS=1 -DKUI_NATIVE_EXIT_RULES=1 -DKUI_NATIVE_LAYOUT_RULES=1 -DKUI_NATIVE_HEAP_V201=1 -DKUI_NATIVE_EARLY_SDK=1 -DKUI_NATIVE_EARLY_SDK_DISCOVERY=1"
if [ "$4" = pd107 ]; then SRC="$SRC src/core/vmu_native_discovery_pd107.c"; DEF="$DEF -DKUI_NATIVE_PD107=1 -DKUI_NATIVE_PD107_DISCOVERY=1"; fi
cc -std=c11 -O1 -g -w -fno-pie -no-pie -Wl,--wrap=kui_sha256_update $DEF -I include -I $W -I tests \
  $E/route426.c $SRC src/core/hash.c src/core/data.c -o $W/route426
echo "tree $(git rev-parse HEAD) changes $(git status --porcelain --untracked-files=no | wc -l); module $(sha256sum < $MODULE | cut -c1-64); switches: $DEF" >&2
python3 -I -c "
import os,sys;sys.path.insert(0,'/home/user/K-UI-NeXT/docs/evidence/cdda-b2-study-2026-12-05');import corpus
c=corpus.load();print('\n'.join(c[i]['id']+'\t'+c[i]['path'] for i in sorted(c)))" > $W/paths.tsv
test "$(wc -l < $W/paths.tsv)" = 426
cut -f2 $W/paths.tsv | ASAN_OPTIONS=detect_leaks=0 xargs -d '\n' $W/route426 $MODULE > $W/rows.jsonl
python3 -I - $W/paths.tsv $W/rows.jsonl $OUT <<'PY'
import json, sys
ids = [l.split('\t')[0] for l in open(sys.argv[1])]
rows = [json.loads(l) for l in open(sys.argv[2])]
assert len(ids) == len(rows) == 426
with open(sys.argv[3], 'w') as f:
    for i, r in zip(ids, rows):
        r['id'] = i; f.write(json.dumps(r, sort_keys=True) + '\n')
PY
echo "rows $(wc -l < $OUT)" >&2
