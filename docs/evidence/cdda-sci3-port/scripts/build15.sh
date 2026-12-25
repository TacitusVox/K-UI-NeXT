#!/bin/bash
# Rebuild the 15 accepted CD music readers in the scratch tree WT (the merge model: 2236bae7 plus
# 814d9fb7's files, scripts/overlay.sh) by their own recorded recipes, and compare with
# docs/evidence/cdda-looney-tunes-l1-build/reader-builds-c3.txt. usage: build15.sh WT OUTDIR
WT=$(readlink -f "$1"); O=$(mkdir -p "$2" && readlink -f "$2")
cd "$WT" || exit 1
source .deps/kos/environ.sh >/dev/null 2>&1
( VPRIME=639839a7adba bash docs/evidence/cdda-looney-tunes-round-a-2026-12-19/build-checks/build_readers.sh "$WT" "$O/logs"
  REPO=$WT bash docs/evidence/cdda-looney-tunes-l1-build/build_s.sh build/r-S 08d46058a9ed > "$O/logs/S.log" 2>&1 || echo FAIL S
  printf '%-5s %s\n' S "$(sha256sum < build/r-S/retail-toy-test-105.kui | cut -c1-64)" ) > "$O/readers.txt" 2>&1
E=/home/user/K-UI-NeXT/docs/evidence/cdda-looney-tunes-l1-build/reader-builds-c3.txt
if diff <(grep -v -e "^tree" -e "^DONE" "$E") <(grep -v -e '^tree' -e '^DONE' "$O/readers.txt" | grep -v '^$') > "$O/diff.txt"; then
  echo "all 15 equal reader-builds-c3.txt" | tee -a "$O/readers.txt"
else echo "DIFFERS (diff.txt)" | tee -a "$O/readers.txt"; fi
