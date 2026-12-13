#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# pd 1.07 round 2, checks 3 to 5: k107_run.c over the 426 programs (the corpus list), read in place, in TREE.
# The switches are K-UI's (games_retail.o's): the base tree without pd 1.07, the round's with it.
# usage: B2_CORPUS=... k107.sh TREE OUT.jsonl RULES [pd107]
set -e
TREE=$(readlink -f $1); OUT=$(readlink -f $2); RULES=$3; E=$(cd "$(dirname "$0")" && pwd)
W=$(mktemp -d); trap 'rm -rf "$W"' EXIT
cd $TREE
SRC="src/core/vmu_native_program.c src/core/vmu_native_resolution_cache.c src/core/vmu_native_cache_seed.c
 src/core/vmu_native_discovery.c src/core/vmu_native_layout.c src/core/vmu_native_heap.c src/core/vmu_native_exit.c
 src/core/vmu_native_patch.c src/core/native_sdk_sci_family.c src/core/vmu_native_discovery_pd109.c"
DEF="-DKUI_NATIVE_EXIT_RULE_FORMS=1 -DKUI_NATIVE_EXIT_RULES=1 -DKUI_NATIVE_LAYOUT_RULES=1 -DKUI_NATIVE_HEAP_V201=1 -DKUI_NATIVE_EARLY_SDK=1 -DKUI_NATIVE_EARLY_SDK_DISCOVERY=1"
if [ "$4" = pd107 ]; then SRC="$SRC src/core/vmu_native_discovery_pd107.c"; DEF="$DEF -DKUI_NATIVE_PD107=1 -DKUI_NATIVE_PD107_DISCOVERY=1"; fi
cc -std=c11 -O2 -w $DEF -I include $E/k107_run.c $SRC src/core/hash.c src/core/data.c -o $W/k107_run
echo "tree $(git rev-parse HEAD) changes $(git status --porcelain --untracked-files=no | wc -l); rules $RULES; switches: $DEF" >&2
python3 -I -c "
import sys;sys.path.insert(0,'/home/user/K-UI-NeXT/docs/evidence/cdda-b2-study-2026-12-05');import corpus
c=corpus.load();print('\n'.join(c[i]['id']+'\t'+c[i]['path'] for i in sorted(c)))" > $W/paths.tsv
test "$(wc -l < $W/paths.tsv)" = 426
while IFS=$'\t' read -r id path; do
  printf '%s\t' "$id"; $W/k107_run "$path" $RULES
done < $W/paths.tsv | python3 -I -c "
import sys,json
with open(sys.argv[1],'w') as f:
    for l in sys.stdin:
        i,j=l.rstrip('\n').split('\t',1);r=json.loads(j);r['id']=i;f.write(json.dumps(r,sort_keys=True)+'\n')
" $OUT
echo "rows $(wc -l < $OUT)" >&2
