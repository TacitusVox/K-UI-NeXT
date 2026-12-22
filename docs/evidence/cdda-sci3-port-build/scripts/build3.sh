#!/bin/bash
# 7.2's three builds (docs/cdda-sci3-port-spec.md), each in its own new clean worktree of REV, into a
# new folder, with the test recipe. Copies each package and its stage folder's programs to OUT.
# usage: build3.sh REV OUT
REV=$1; O=$(mkdir -p "$2" && readlink -f "$2")
SRC=/home/user/K-UI-NeXT/.claude/worktrees/sci3cd
export MAKEFLAGS=-j4 PYTHONDONTWRITEBYTECODE=1
for job in "a 78b9fec622e6 KUI_SCI3=0" "b 78b9fec622e6 KUI_SCI3=1" "c default KUI_SCI3=1"; do
  set -- $job; N=$1; L=$2; S=$3
  W=$O/wt-$N
  git -C $SRC worktree add --detach $W $REV >/dev/null 2>&1 || { echo "FAIL worktree $N"; continue; }
  ln -sfn /home/user/K-UI-NeXT/.deps $W/.deps
  ( cd $W; source .deps/kos/environ.sh >/dev/null 2>&1
    echo "tree $(git rev-parse HEAD) changes $(git status --porcelain --untracked-files=no | wc -l)"
    RECIPE=Makefile.vmu-native-toy-suite-sci3-test REPO=$W bash $SRC/docs/evidence/cdda-sci3-port-build/scripts/build.sh build/sci3-$N $L $S
    echo "exit $?"
    echo "worktree changes after: $(git status --porcelain --untracked-files=no | wc -l)" ) > $O/$N.log 2>&1
  printf '%s %s\n' $N "$(sha256sum < $W/build/sci3-$N/retail-toy-test-105.kui | cut -c1-64)" >> $O/sha.txt
done
echo DONE >> $O/sha.txt
