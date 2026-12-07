#!/bin/bash
# UT round 1 (docs/cdda-unreal-round-1.md): K-UI's record path before (BASE, a checkout of the commit before the round)
# and after (this tree) over the 426 programs, and the two UT records. Programs are the owner's, read in place.
#   usage: run.sh BASE_TREE CORPUS UTDC.BIN SCRATCH
set -e
BASE=$1; CORPUS=$2; UTDC=$3; R=$4; E=$(cd "$(dirname "$0")" && pwd); cd "$E/../../.."
S=docs/evidence/cdda-unreal-study/run.sh
DEF="$(sed -n 9,12p $S | sed 's/^DEF="//;s/"$//;s/\\$//' | tr -d '\n')"
REST="$(sed -n 13,16p $S | sed 's/^REST="//;s/"$//;s/\\$//' | tr -d '\n')"
mkdir -p $R
for t in base new; do src=$PWD; [ $t = base ] && src=$BASE
  (cd $src && cc -std=c11 -O2 -w $DEF -I include -I src/core $OLDPWD/docs/evidence/cdda-data-word-round-2/r2_full.c \
     $REST src/core/vmu_native_heap.c -o $R/r2_$t); done
cc -std=c11 -O2 -Wall $DEF -I include -I src/core $E/rec.c $REST src/core/vmu_native_heap.c -o $R/rec
B2_CORPUS=$CORPUS python3 $E/reach.py $R
$R/r2_new $UTDC
for f in $UTDC $CORPUS/games/1388-T15113D-50-UNREAL-TOURNAMENT/1ST_READ.BIN; do $R/rec $f; done
