#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# Every check that needs the proposed source changes, in a scratch copy of the tree. The tree itself is not changed.
# About 5 minutes and 60 MB of scratch on an idle machine.
#   1. the copy, K-UI's make log (printed by make -n, nothing is built), make_trial_tree.py's edits, and the host-only
#      stand-in for the new reader (synth_module.py)
#   2. the reviewed records, by the changed tools/native_large_rows.sh: today's three rows must come out unchanged
#   3. K-UI's own launch check with the stand-in, with the everyday reader and with reader M, at three sizes of room,
#      and with the ordinary Background New reader, which must take none of the rows
#   4. the stage's own steps on the originals (records from record.sh)
#   5. the stage's hand-over with Expendable (J)'s memory row, today's and the proposed one (handoff.sh)
#   6. the two repository tests the new rows touch, with their proposed changes (tests_trial.sh)
#   7. only with READER_BUILD: the changed objects compiled for the console (compile_check.sh). READER_BUILD is the
#      build folder of any finished CD music reader; it is only read
# usage: [SOURCE=CHECKOUT] [OUT=DIR] trial.sh CORPUS SCRATCH [READER_BUILD]
#   answers go to outputs/ beside this script, or to OUT. SOURCE: the checkout the copy is made from, only read
#   (default: the one that holds this script); with it the proposed changes can be tried on a newer line.
set -eo pipefail
H=$(cd "$(dirname "$0")" && pwd); R=$(readlink -f "${SOURCE:-$(git -C "$H" rev-parse --show-toplevel)}")
export B2_CORPUS=$(readlink -f "$1"); mkdir -p "$2"; S=$(readlink -f "$2"); T=$S/tree; O=$(mkdir -p "${OUT:-$H/outputs}" && readlink -f "${OUT:-$H/outputs}"); P=$B2_CORPUS/games
F=$R/docs/evidence
STD=$F/cdda-run-fix/retail-native-cdda-1897440c59f4.kui
M=$F/cdda-all-tests-19dec/retail-native-cdda-m-914a28b493c2.kui
DUAL=$R/resources/distribution/apps/games/retail-native-dual.kui
B=${3:+$(readlink -f "$3")}
test -x "$R/.deps/sh-elf/bin/sh-elf-gcc" || { echo "no toolchain in $R/.deps" >&2; exit 2; }
rm -rf "${T:?}"; mkdir -p "$T" "$S/recs" "$O"
( cd "$R"; git ls-files 'Makefile*' config include src tests tools docs/evidence/cdda-s3-zero-tail-store-spec \
    docs/evidence/cdda-cl-batch2-failure docs/evidence/cdda-b2-study-2026-12-05 docs/evidence/kui-launch-prep-speed |
  grep -v '\.kui$\|\.zip$' | tar cf - -T - ) | tar xf - -C "$T"
ln -s "$(readlink -f "$R/.deps")" "$T/.deps"
( cd "$R"; source .deps/kos/environ.sh >/dev/null 2>&1; export PATH=$R/.deps/sh-elf/bin:$PATH
  make -n -B -f Makefile.dc BUILD_ID=000000000000 build/dc/src/apps/games_retail.o \
    $(ls src/core/*.c | sed 's#^#build/dc/#; s#\.c$#.o#') 2>/dev/null ) > "$S/today.log"
# Makefile.dc's proposed GUI_LARGE_FIT puts the switch on two objects; here it stands on every line.
sed -e 's| -c | -DKUI_NATIVE_LARGE_FIT=1 -c |' "$S/today.log" > "$S/trial.log"
python3 -I "$H/make_trial_tree.py" "$T"
python3 -I "$H/synth_module.py" "$STD" "$S/stand-in.kui"
program() { local d; d=$(ls -d "$P"/$1-*); echo "$d/$(python3 -I -c 'import sys;print(open(sys.argv[1],"rb").read()[0x60:0x70].decode("latin1").strip())' "$d/IP.BIN")"; }
clean() { sed -e "s|$P/||g" -e "s|$F/||g" -e "s|$S/||g" -e "s|$R/||g"; }
# 2. the rows
( cd "$T"; KUI_MASK=0x37ff bash tools/native_large_rows.sh "$S/trial.log" "$M" "$S/stand-in.kui" \
    $(for i in 1230 1231 891 581 582 662; do program $i; done) > "$S/rows.inc" 2> "$S/rows.txt" )
{ clean < "$S/rows.txt"
  python3 -I - "$R/src/apps/games_native_large_rows.inc" "$S/rows.inc" <<'P'
import re, sys
rx = r'\{(\d+)u,(0x[0-9a-f]+)u,\s*(NATIVE_LARGE_\w+,)?\s*(\{.*?\}\s*,\s*\{.*?\}\s*,\s*\{.*?\})\}'
a, b = [re.findall(rx, open(x).read(), re.S) for x in sys.argv[1:]]
strip = lambda r: [re.sub(r'\s', '', x[3]) for x in r]
print("today's %d rows come out unchanged: %s" % (len(a), strip(a) == strip(b[:len(a)])))
for x in b: print('  %s bytes, CRC-32 %s, %s' % (x[0], x[1][2:].upper(), x[2].rstrip(',')))
P
} > "$O/rows.txt"
cp "$S/rows.inc" "$T/src/apps/games_native_large_rows.inc"
# 3. K-UI's answers
{ for room in 7704576 5461000 4730880; do for r in stand-in everyday; do
    [ $r = stand-in ] && m=$S/stand-in.kui || m=$STD
    REPO=$R BOOT_LIMIT=$room bash "$H/route.sh" "$T" "$S/trial.log" "$m" "$S/r.jsonl" 581 582 583 662 1098 424 > "$S/r.log" 2>&1
    echo "== proposed K-UI, $r reader, room for a program of $room bytes"; python3 -I "$H/route_table.py" "$S/r.jsonl"
  done; done
  for r in M stand-in everyday; do
    case $r in M) m=$M ;; stand-in) m=$S/stand-in.kui ;; *) m=$STD ;; esac
    REPO=$R BOOT_LIMIT=7704576 bash "$H/route.sh" "$T" "$S/trial.log" "$m" "$S/r.jsonl" 1230 1231 891 890 662 581 > "$S/r.log" 2>&1
    echo "== proposed K-UI, $r reader, the programs of today's three rows"; python3 -I "$H/route_table.py" "$S/r.jsonl"
  done
  # The ordinary Background New reader (CD music Off) publishes no exit rules: it must take none of the rows.
  REPO=$R BOOT_LIMIT=4730880 bash "$H/route.sh" "$T" "$S/trial.log" "$DUAL" "$S/r.jsonl" 581 582 662 1230 > "$S/r.log" 2>&1
  echo "== proposed K-UI, the ordinary Background New reader, room for a program of 4730880 bytes"
  python3 -I "$H/route_table.py" "$S/r.jsonl"; } | clean > "$O/route-trial.txt"
# Today's K-UI, for comparison: the everyday reader with room for the whole program and without, and the Expendable reader.
{ echo "== today's K-UI, everyday reader, held whole"
  bash "$H/route.sh" "$R" "$S/today.log" "$STD" "$S/r.jsonl" 581 582 583 662 1098 424 742 > "$S/r.log" 2>&1; python3 -I "$H/route_table.py" "$S/r.jsonl"
  echo "== today's K-UI, everyday reader, room for a program of 4730880 bytes"
  BOOT_LIMIT=4730880 bash "$H/route.sh" "$R" "$S/today.log" "$STD" "$S/r.jsonl" 581 582 662 1098 > "$S/r.log" 2>&1; python3 -I "$H/route_table.py" "$S/r.jsonl"
  echo "== today's K-UI, the ordinary Background New reader, held whole"
  bash "$H/route.sh" "$R" "$S/today.log" "$DUAL" "$S/r.jsonl" 662 581 > "$S/r.log" 2>&1; python3 -I "$H/route_table.py" "$S/r.jsonl"
  echo "== today's K-UI, Expendable reader (0x37000), held whole"
  EXP_ROUTE=1 bash "$H/route.sh" "$R" "$S/today.log" "$F/cdda-run-fix/retail-native-cdda-exp-8bcc660ce96e.kui" "$S/r.jsonl" 581 582 1098 424 742 > "$S/r.log" 2>&1
  python3 -I "$H/route_table.py" "$S/r.jsonl"; } | clean > "$O/route-today.txt"
# 4. the records, then the stage
( cd "$R"; WIRE_OUT="$S/recs" bash "$H/record.sh" "$R" "$S/rec" "581 6" "582 6" "662 0" "1098 6" "424 6" ) | clean > "$O/records.txt"
# the stack pointer at the heap start is the start-up model's (model.sh)
REPO=$R bash "$H/stage_proof.sh" "$T" "$S/recs" 581:8c00f3c4 582:8c00f3c4 662:8c00f3a0 1098:8c00f3c4 424:8c00f3bc > "$O/stage-proof.txt"
# 5. the hand-over, 7. the objects, 6. the tests (last: they change the copy)
REPO=$R bash "$H/handoff.sh" "$T" > "$O/handoff.txt"
[ -z "$B" ] || bash "$H/compile_check.sh" "$S" "$B" > "$O/compile.txt"
bash "$H/tests_trial.sh" "$T" "$B2_CORPUS" "$S" > "$O/tests.txt"
rm -rf "${T:?}" "${S:?}/recs" "${S:?}/rec" "${S:?}/stand-in.kui" "${S:?}/r.jsonl"
echo "done: rows.txt, route-trial.txt, route-today.txt, records.txt, stage-proof.txt, handoff.txt, tests.txt${B:+, compile.txt}"
