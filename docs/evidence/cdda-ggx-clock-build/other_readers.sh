#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# Rebuild every CD music and stand-alone reader delivered or accepted before, each with its own recipe and label, and
# compare the bytes with the kept file (the 15 without runs: with ../cdda-run-fix/results/delivered-readers.txt).
# usage: other_readers.sh TREE BUILD_ROOT PART   (TREE: a clean worktree with .deps; PART: old, runs, own or alone)
set -u
WT=$(readlink -f "$1"); mkdir -p "$2"; O=$(readlink -f "$2"); E=$WT/docs/evidence; export REPO=$WT PYTHONDONTWRITEBYTECODE=1; cd "$WT"; bad=0
check() { # NAME LABEL WANTED-FILE BUILT-FILE
  if cmp -s "$3" "$4"; then echo "same      $1 $2 $(sha256sum "$4" | cut -d' ' -f1)"; else echo "DIFFERENT $1 $2"; bad=1; fi; }
case $3 in
old) bash "$E/cdda-b1-build/readers15.sh" "$O/old" || bad=1;;
runs) bash "$E/cdda-run-fix/check-run-fix-readers.sh" "$O/runs" || bad=1;;
own) for r in "$E"/*/recipes/*; do d=$(dirname "$(dirname "$r")"); n=${r##*/}
    case $d in *cdda-run-readers|*cdda-run-fix) continue;; esac
    for f in "$d"/retail-native-cdda*.kui; do
      l=$(dd if="$f" bs=1 skip=40 count=12 2>/dev/null)
      [ "$(git log --diff-filter=A --format=%H -- "$r" | tail -1 | cut -c1-12)" = "$l" ] || continue
      bash "$d/build.sh" "$n" "$O/own" "$l" > "$O/own.log" 2>&1 < /dev/null || true
      check "${d##*/}/$n" "$l" "$f" "$O/own/retail-toy-test-105.kui"; rm -rf "$O/own"
    done; done;;
alone) export PATH=$WT/.deps/sh-elf/bin:$PATH; n=retail-native-standalone
  python3 tools/build_standalone_runs.py "$O/alone" --revision HEAD --jobs 1 > "$O/alone.log" 2>&1 && echo "same      stand-alone 8ba142e721b5" || { echo "DIFFERENT stand-alone"; bad=1; }
  for x in deep-fighter-test:f6419bb24044:cdda-deep-fighter-run-reader ram-map-run-test:115dd4e965e9:cdda-deep-fighter-map-round; do IFS=: read -r m l d <<< "$x"
    make -f Makefile.native-standalone-$m BUILD_ID=$l BUILD="$O/$m" "$O/$m/$n.kui" > "$O/$m.log" 2>&1; check $m $l "$E/$d/$n-$l.kui" "$O/$m/$n.kui"; done;;
esac
exit $bad
