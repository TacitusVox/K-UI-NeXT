#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# Step 0, question 1: with the round's two switches absent, the scratch tree's changed files preprocess to exactly
# the base tree's text. Each object is preprocessed with the -D switches its real build gave it:
#   kui     every K-UI object that compiles a changed file, from the K-UI make log (the switches at 0);
#   reader  every compile of a changed file in a reader's build log (stage, worker and the rest).
# Host check only: equal text cannot compile to different bytes. The reader rebuild (rebuild_readers.sh) checks bytes.
# usage: pp_compare.sh BASE_TREE SCRATCH_TREE KUI_MAKE_LOG READER_BUILD_LOG
set -e -o pipefail
B=$(readlink -f "$1"); X=$(readlink -f "$2"); ML=$(readlink -f "$3"); RL=$(readlink -f "$4")
FILES=${FILES:-"src/core/vmu_native_exit.c src/core/vmu_native_layout.c src/core/vmu_native_resolution_cache.c src/core/vmu_native_heap.c src/core/vmu_native_patch.c src/apps/games_retail.c"}
INC="-I include -I src/core -I src/dreamcast -I src/loader -I src/apps -I fatfs/source -I config ${EXTRA_INC:-}"
pp() { (cd "$1" && eval "cc -E -P -w $2 $INC $3" | sha256sum | cut -c1-16); }
for f in $FILES; do
  D=$(grep -E " $f( |$)" "$ML" | head -1 | tr ' ' '\n' | grep -E '^-D' | grep -v -e KUI_BUILD_ID | tr '\n' ' ' || true)
  [ -n "$D" ] || { echo "kui $f not compiled"; continue; }
  a=$(pp "$B" "$D" "$f"); b=$(pp "$X" "$D" "$f")
  echo "kui $f base $a scratch $b $([ "$a" = "$b" ] && echo same || echo DIFFERENT)"
done
python3 -I - "$RL" $FILES > "$X.reader-flags" <<'PY'
import sys
lines=open(sys.argv[1]).read().split('\n'); want=set(sys.argv[2:])
for i,l in enumerate(lines[1:],1):
    t=l.split()
    if '-c' in t and t[t.index('-c')+1] in want:
        f=t[t.index('-c')+1]; o=t[t.index('-o')+1] if '-o' in t else '?'
        d=[x for x in lines[i-1].split() if x.startswith('-D') and not x.startswith('-DKUI_BUILD_ID')]
        print(f+'\t'+o+'\t'+' '.join(d))
PY
while IFS=$'\t' read -r f o D; do
  a=$(pp "$B" "$D" "$f"); b=$(pp "$X" "$D" "$f")
  echo "reader $o base $a scratch $b $([ "$a" = "$b" ] && echo same || echo DIFFERENT)"
done < "$X.reader-flags"
rm -f "$X.reader-flags"
