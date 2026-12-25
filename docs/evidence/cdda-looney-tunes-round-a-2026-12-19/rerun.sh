#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# Reruns this step 0 on the host. Nothing here is built for delivery; no repository file changes.
# usage: rerun.sh WORK_DIR
#   env: REPO          a clean K-UI tree at efabb32f (or any tree whose src, include, config and Makefiles equal
#                      K-UI 3b9385f0698b's)
#        MAKE_LOG      K-UI 3b9385f0698b's make log (446,407 bytes, SHA-256 f4dae8f9...e882; not stored: it names
#                      local paths). Build the K-UI as ../cdda-combined-19dec/README.md says, keep make.log.
#        B2_CORPUS     the 20 November corpus (private game files, read in place)
#        LT            folder with the Looney Tunes files: 1ST_READ.BIN, FMV.BIN, SPACERACE.BIN, IP.BIN, disc.gdi
#        IDS           file with the 426 ids (the combined round's list)
set -e
W=$(mkdir -p "${1:?}" && readlink -f "$1"); H=$(cd "$(dirname "$0")" && pwd)
: "${REPO:?}" "${MAKE_LOG:?}" "${B2_CORPUS:?}" "${LT:?}" "${IDS:?}"
EV=$REPO/docs/evidence; X=$W/scratch
# The scratch tree: a detached worktree with the two rules, switches absent.
git -C "$REPO" worktree add --detach "$X" HEAD
python3 -I "$H/scratch_patch.py" "$X"
cp "$MAKE_LOG" "$W/make-base.log"
python3 -I "$H/make_log.py" "$W/make-base.log" "$W/make-both.log"
python3 -I "$H/make_log.py" "$W/make-base.log" "$W/make-d13.log" d13
python3 -I "$H/make_log.py" "$W/make-base.log" "$W/make-e2.log" e2
printf 'LT-LAUNCHER\t%s\nLT-FMV\t%s\nLT-SPACERACE\t%s\n' "$LT/1ST_READ.BIN" "$LT/FMV.BIN" "$LT/SPACERACE.BIN" > "$W/paths.tsv"
MOD=$EV/cdda-r3-merge/retail-native-cdda-78b9fec622e6.kui
export B2_CORPUS REPO_TREE=$REPO KUI_MASK=0x37ff
P=$EV/cdda-cl-batch2-failure/real_route_prod.sh
cd "$W"
# Q4: the 426 and the Looney Tunes chain, base and four scratch variants.
for v in base:$REPO:make-base.log scr-off:$X:make-base.log d13:$X:make-d13.log e2:$X:make-e2.log both:$X:make-both.log; do
  IFS=: read -r n tr ml <<<"$v"
  bash "$P" "$tr" "$ml" "$MOD" "$n-426.jsonl" $(cat "$IDS")
  bash "$EV/cdda-a1-direct-start/route_paths.sh" "$tr" "$ml" "$MOD" "lt-$n.jsonl" paths.tsv
done
python3 -I "$H/compare.py" "$EV/cdda-combined-19dec/outputs/sdk/std-426.jsonl" {base,scr-off,d13,e2,both}-426.jsonl
# The kit readers on their own rows, both switches.
mkdir -p kits
K=$EV; for spec in "C 663 cdda-cl-batch2-port/retail-native-cdda-c-03257f9f6577.kui" \
  "D 473,1326 cdda-cl-batch1-port/retail-native-cdda-d-1926a68fb9b8.kui" "F 1395,1396 cdda-cl-batch1-port/retail-native-cdda-f-0ccfad3329b7.kui" \
  "G 170 cdda-cl-batch1-port/retail-native-cdda-g-b3ece7eaa825.kui" "H 1398 cdda-cl-batch1-port/retail-native-cdda-h-b945d92b2d6a.kui" \
  "I 131,1432,1433 cdda-cl-batch1-port/retail-native-cdda-i-3a739b73687d.kui" "J 032,033,220 cdda-cl-batch2-port/retail-native-cdda-j-f9f17ea86b5e.kui" \
  "L 987 cdda-combined-19dec/retail-native-cdda-l-c40c5bbee67a.kui" "V 457 cdda-combined-19dec/retail-native-cdda-v-eefb4ae97ab7.kui"; do
  set -- $spec
  bash "$P" "$X" make-both.log "$K/$3" "kits/both-kit$1.jsonl" ${2//,/ }
  cmp -s "kits/both-kit$1.jsonl" "$EV/cdda-combined-19dec/outputs/sdk/kit$1.jsonl" && echo "kit $1 identical" || echo "kit $1 DIFFERS"
done
# Q1: preprocessed text with each object's real switches, and every bound reader rebuilt from the scratch tree.
bash "$H/rebuild_readers.sh" "$X" "$W/rlogs"
bash "$H/pp_compare.sh" "$REPO" "$X" make-base.log "$W/rlogs/std.log"
(cd "$REPO" && PYTHONPATH=tools python3 tools/stage_distribution.py --print-reader-inputs | tail -1)
(cd "$X" && PYTHONPATH=tools python3 tools/stage_distribution.py --print-reader-inputs | tail -1)
# The rules on the three programs (addresses only). The probe's switches are games_retail.c's KUI_NATIVE ones from
# the make log, without CDDA_MANIFEST and ZERO_TAIL_MARKS, as the study's.
STUDY_DEF=$(grep -E " src/apps/games_retail.c( |$)" make-base.log | head -1 | tr ' ' '\n' | grep -E '^-DKUI_NATIVE' | grep -v -e CDDA_MANIFEST -e ZERO_TAIL_MARKS | tr '\n' ' ')
EXTRA_DEF="${STUDY_DEF:-} -DKUI_NATIVE_HOOK_ENTRY_ROOT=1 -DKUI_NATIVE_CRT_ZERO_BSS=1" bash "$H/build_probe.sh" "$X" probe-both
EXTRA_DEF="${STUDY_DEF:-}" bash "$H/build_probe.sh" "$X" probe-off
for p in probe-off probe-both; do echo "## $p"; for f in 1ST_READ.BIN FMV.BIN SPACERACE.BIN; do echo "# $f"; ./$p "$LT/$f"; done; done
# Q2 and Q6: the IP area and the track map.
python3 -I "$H/track_facts.py" "$LT/SPACERACE.BIN" "$LT/IP.BIN" "$LT/disc.gdi"
