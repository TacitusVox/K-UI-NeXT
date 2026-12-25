#!/bin/bash
# H1 (docs/cdda-deep-fighter-diag-a-spec.md 7), as fix A's H1: in a new clean worktree at REV (empty build
# folders), VPRIME=639839a7adba build_readers.sh (the 14 CD music readers) plus S by build_s.sh (label
# 08d46058a9ed); the result must equal docs/evidence/cdda-looney-tunes-l1-build/reader-builds-c3.txt
# line for line (the tree line aside). usage: h1.sh REV NAME OUTDIR
REV=$1; NAME=$2; O=$(mkdir -p "$3" && readlink -f "$3")
REPO=/home/user/K-UI-NeXT/.claude/worktrees/sci3cd
W=$O/wt-$NAME
git -C $REPO worktree add --detach $W $REV >/dev/null 2>&1 || exit 1
ln -sfn /home/user/K-UI-NeXT/.deps $W/.deps
cd $W; source .deps/kos/environ.sh >/dev/null 2>&1
( VPRIME=639839a7adba bash docs/evidence/cdda-looney-tunes-round-a-2026-12-19/build-checks/build_readers.sh $W $O/h1-$NAME-logs
  REPO=$W bash docs/evidence/cdda-looney-tunes-l1-build/build_s.sh build/r-S 08d46058a9ed > $O/h1-$NAME-logs/S.log 2>&1 || echo FAIL S
  printf '%-5s %s\n' S "$(sha256sum < build/r-S/retail-toy-test-105.kui | cut -c1-64)" ) > $O/h1-$NAME-readers.txt 2>&1
E=$REPO/docs/evidence/cdda-looney-tunes-l1-build/reader-builds-c3.txt
if diff <(grep -v '^tree' $E) <(grep -v '^tree' $O/h1-$NAME-readers.txt) > $O/h1-$NAME-diff.txt; then
  echo "H1 $NAME ($(git rev-parse HEAD)): all 15 equal reader-builds-c3.txt" | tee -a $O/h1-$NAME-readers.txt
else echo "H1 $NAME: DIFFERS (see h1-$NAME-diff.txt)" | tee -a $O/h1-$NAME-readers.txt; fi
echo "worktree changes: $(git status --porcelain --untracked-files=no | wc -l)" >> $O/h1-$NAME-readers.txt
[ -n "${KEEP:-}" ] || git -C $REPO worktree remove --force $W
