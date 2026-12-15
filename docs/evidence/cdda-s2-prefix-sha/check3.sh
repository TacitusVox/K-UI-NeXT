#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# Fix S2, check 3 (docs/cdda-s2-prefix-sha-spec.md 6, 7): tests/run_native_exit_rules.sh in every state (the new
# `marks` state included) in worktree WT, with the originals' 1ST_READ.BIN given by path, read in place (V8 and MDK2
# for the second start-up form, the five late programs; 206 and 207 are Dave Mirra's zero-tail rows). The paths are
# looked up from the corpus list with python3 -I; no game bytes are kept.
# usage: B2_CORPUS=... SCRATCH=... check3.sh WT OUT.txt
set -u
WT=$(readlink -f "$1"); OUT=$(readlink -f "$2"); EV=$WT/docs/evidence
P=$(python3 -I -c "
import sys;sys.path.insert(0,sys.argv[1]);import corpus
c=corpus.load()
for i in sorted(c):
    print(i.split('-')[0]+'\t'+c[i]['path'])" "$EV/cdda-b2-study-2026-12-05")
p() { printf '%s\n' "$P" | awk -F'\t' -v k="$1" '$1==k{print $2}'; }
export KUI_TEST_V8_J=$(p 1398) KUI_TEST_V8_PAL=$(p 1399) KUI_TEST_V8_US=$(p 1400) KUI_TEST_MDK2_PAL=$(p 681) KUI_TEST_MDK2_US=$(p 682)
export KUI_TEST_LATE_425=$(p 425) KUI_TEST_LATE_1284=$(p 1284) KUI_TEST_LATE_1285=$(p 1285) KUI_TEST_LATE_206=$(p 206) KUI_TEST_LATE_207=$(p 207)
cd "$WT"
sh tests/run_native_exit_rules.sh "${SCRATCH:?}/exit-rules" > "$OUT" 2>&1; rc=$?
sed -i "s#$B2_CORPUS#<corpus>#g; s#${SCRATCH}#<scratch>#g" "$OUT"
echo "rc $rc" >> "$OUT"; tail -2 "$OUT"
rm -rf "${SCRATCH:?}/exit-rules"
