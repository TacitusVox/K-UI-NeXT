#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# The sound-memory read, check 1 (docs/cdda-sound-memory-read-spec.md 7): switch off. At commit 1 and at commit 2,
# each a clean tree, round 2b's recipe without TOY_GD_SOUND_READ (build.sh off, label 9d30e9155a1e) must give
# 9d30e9155a1e's delivered bytes (ed8915b1...d03c, docs/evidence/cdda-f1-later-round-2b/retail-native-cdda-9d30e9155a1e.kui).
# usage: check1.sh TREE...   (clean trees at commits 1 and 2)
H=$(cd "$(dirname "$0")" && pwd); D=$H/../cdda-f1-later-round-2b/retail-native-cdda-9d30e9155a1e.kui
echo "delivered 9d30e9155a1e: $(sha256sum < $D | cut -c1-64)"
for T in "$@"; do T=$(readlink -f $T)
  echo "== tree at $(git -C $T rev-parse --short=12 HEAD) (worktree changes $(git -C $T status --porcelain --untracked-files=no | wc -l))"
  REPO=$T bash $H/build.sh off > $T/build/snd-off-build.log 2>&1; echo "  build.sh off: exit $?"
  echo "  off build: $(sha256sum < $T/build/snd-off/retail-toy-test-105.kui | cut -c1-64)"
  cmp $T/build/snd-off/retail-toy-test-105.kui $D && echo "  PASS switch off: byte-identical to 9d30e9155a1e" || echo "  FAIL switch off differs"
done
