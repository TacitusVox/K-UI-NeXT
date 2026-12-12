#!/bin/bash
# Spec 6.2, "Switch off": the baseline's recipe at label 99d6c6eb6b93 in a clean worktree of each
# commit must give 81a6e354...444ee1fd. usage: SCRATCH=... switch_off.sh COMMIT...
S=${SCRATCH:?}; E=/home/user/K-UI-NeXT/docs/evidence/cdda-stream-ports-round-1
cd /home/user/K-UI-NeXT
for c in "$@"; do
  w=$S/off-$c; [ -d $w ] || git worktree add --detach $w $c >/dev/null 2>&1; ln -sfn /home/user/K-UI-NeXT/.deps $w/.deps
  REPO=$w bash $E/build.sh build/off 99d6c6eb6b93 TOY_CDDA_SHARE=1 > $S/off-$c.log 2>&1; rc=$?
  echo "$c ($(git log -1 --format=%s $c | cut -c1-60)): rc=$rc, clean=$(git -C $w status --porcelain --untracked-files=no | wc -l) changes"
  echo "  $(sha256sum < $w/build/off/retail-toy-test-105.kui | cut -d' ' -f1)  $(stat -c %s $w/build/off/retail-toy-test-105.kui) bytes"
  echo "  toy-suite-config sha256 $(sha256sum < $w/build/off/toy-suite-config | cut -d' ' -f1)"
done
echo "accepted 99d6c6eb6b93: $(sha256sum < /home/user/K-UI-NeXT/docs/evidence/cdda-room-round-2-build/retail-native-cdda-99d6c6eb6b93.kui | cut -d' ' -f1)"
