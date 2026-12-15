#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# Host counts for the COLD 40 diagnosis (not console timings). Builds
# c40_counts.c with the stage's two search files and hash.c, with the flags
# the delivered reader gives them (Makefile.vmu-native-toy-suite: the stage
# object gets KUI_NATIVE_SCI_EARLY_LOOP/UNROLLED; native_sdk_sci_family.c is
# a separate STAGE_SRC without them), --coverage, in WORK (a scratch folder).
# Feeds each program with feed.py (python3 -I) and prints gcov's count of
# every line of the two search files that ran, per translation unit.
# usage: REPO=... CORPUS=... c40_run.sh WORK "id exec [find]" ...
set -euo pipefail
R=${REPO:?} C=${CORPUS:?} W=${1:?}; shift
D=$(cd "$(dirname "$0")" && pwd)
mkdir -p "$W"; cd "$W"
cp "$R"/src/core/{native_sdk_sci_route.c,native_sdk_sci_family.c,native_sdk_sci_family.inc,hash.c} "$D/c40_counts.c" .
cc -std=c11 -O0 --coverage -I"$R/include" -I"$R/src/core" -c native_sdk_sci_route.c \
  -DKUI_NATIVE_SCI_EARLY_LOOP=1 -DKUI_NATIVE_SCI_EARLY_UNROLLED=1 -o route.o
cc -std=c11 -O0 --coverage -I"$R/include" -I"$R/src/core" -c native_sdk_sci_family.c -o family.o
cc -std=c11 -O0 -I"$R/include" -I"$R/src/core" -c hash.c -o hash.o
cc -std=c11 -O0 -I"$R/include" -I"$R/src/core" -c c40_counts.c -o main.o
cc --coverage main.o route.o family.o hash.o -Wl,--unresolved-symbols=ignore-all -o c40_counts
for row in "$@"; do
  set -- $row
  rm -f ./*.gcda ./*.gcov
  python3 -I "$D/feed.py" "$C" "$1" "$2" | ./c40_counts ${3:-} | sed "s/^/$1 /"
  gcov -l route.gcda >/dev/null 2>&1 || true; gcov -l family.gcda >/dev/null 2>&1 || true
  for g in *.gcov; do
    awk -v id="$1" -v f="$g" -F: '$1 ~ /[0-9]/ && $1 !~ /-/ {c=$1; gsub(/[ *]/,"",c); if (c+0>0) printf "%s %s %s %s\n", id, f, $2+0, c}' "$g"
  done | sort -k2,2 -k3,3n
done
