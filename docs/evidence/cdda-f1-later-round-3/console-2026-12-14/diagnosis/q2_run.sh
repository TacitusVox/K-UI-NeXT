#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# Host counts for question 2 (not console timings). Builds q2_counts.c with
# the stage's C (src/core/vmu_native_program.c, native_sdk_sci_route.c,
# native_sdk_sci_family.c, hash.c; the reader's flags for these files:
# KUI_NATIVE_ZERO_TAIL, KUI_NATIVE_SCI_EARLY_LOOP, KUI_NATIVE_SCI_EARLY_UNROLLED)
# with --coverage in a temporary tree under /dev/shm, feeds each program with
# feed.py (python3 -I) and prints gcov's count of each scan loop's head line.
# usage: REPO=... CORPUS=... q2_run.sh
set -euo pipefail
R=${REPO:?} C=${CORPUS:?}
D=$R/docs/evidence/cdda-f1-later-round-3/console-2026-12-14/diagnosis
P=/dev/shm
d=$(mktemp -d "$P/q2.XXXXXX"); d=${d##*/}
trap 'rm -rf "${P:?}/${d:?}"' EXIT
T=$P/$d
cp "$R"/src/core/{vmu_native_program.c,native_sdk_sci_route.c,native_sdk_sci_family.c,native_sdk_sci_family.inc,hash.c} "$D/q2_counts.c" "$T/"
cd "$T"
cc -std=c11 -O0 --coverage -I"$R/include" -I"$R/src/core" -DKUI_NATIVE_ZERO_TAIL=1 \
  -DKUI_NATIVE_SCI_EARLY_LOOP=1 -DKUI_NATIVE_SCI_EARLY_UNROLLED=1 \
  q2_counts.c vmu_native_program.c native_sdk_sci_route.c native_sdk_sci_family.c hash.c \
  -Wl,--unresolved-symbols=ignore-all -o q2_counts
# id, executable bytes (the record's prefix for a zero tail; else the file)
for row in "206 3712448" "207 3755200" "1284 0" "1285 0" "425 0"; do
  set -- $row
  rm -f ./*.gcda ./*.gcov
  if [ "$2" = 0 ]; then python3 -I "$D/feed.py" "$C" "$1"; else python3 -I "$D/feed.py" "$C" "$1" "$2"; fi | ./q2_counts | sed "s/^/$1 /"
  gcov q2_counts-vmu_native_program.gcda q2_counts-native_sdk_sci_route.gcda q2_counts-native_sdk_sci_family.gcda q2_counts-hash.gcda >/dev/null 2>&1
  grep -H "for(size_t at=prefix;\|for(size_t at=0;at+4u<=prefix\|for(size_t at=0;at+2u<=prefix" vmu_native_program.c.gcov | sed "s/^/$1 /"
  grep -H "for(size_t at=" native_sdk_sci_route.c.gcov native_sdk_sci_family.c.gcov native_sdk_sci_family.inc.gcov | sed "s/^/$1 /"
  grep -H "static void compress" hash.c.gcov | sed "s/^/$1 /"
done
