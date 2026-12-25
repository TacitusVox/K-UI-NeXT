#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# Rebuild every CD music reader with SCI3, runs and the three fixes and compare it with
# reader-builds-run-fix.txt. Run it whenever the reader-inputs hash moves.
# usage: check-run-fix-readers.sh BUILD_ROOT   (a new folder outside the tree)
#   REPO (default: this repository) is the tree to build in, a clean worktree with .deps.
set -u
H=$(cd "$(dirname "$0")" && pwd)
O=${1:?usage: check-run-fix-readers.sh BUILD_ROOT}
R=${REPO:-$(git -C "$H" rev-parse --show-toplevel)}
[ -z "$(git -C "$R" status --porcelain --untracked-files=no)" ] || { echo "$R has changes"; exit 2; }
mkdir -p "$O" || exit 2
echo "commit $(git -C "$R" rev-parse HEAD)"
bad=0
while read -r name label want; do
  case $name in ''|'#'*) continue;; esac
  got=none
  if REPO=$R bash "$H/build.sh" "$name" "$O/$name" "$label" >"$O/$name.log" 2>&1 </dev/null; then
    got=$(sha256sum "$O/$name/retail-toy-test-105.kui" | cut -d' ' -f1)
  fi
  if [ "$got" = "$want" ]; then echo "same      $name $label"
  else echo "DIFFERENT $name $label $got"; bad=1; fi
done <"$H/reader-builds-run-fix.txt"
exit $bad
