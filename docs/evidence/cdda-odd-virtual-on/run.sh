#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# Reruns every output of the Virtual-On study. One process at a time; about a minute and a half.
# usage: B2_CORPUS=<corpus folder> run.sh SCRATCH_FOLDER   (from a checkout whose .deps holds the toolchain)
set -e
: "${B2_CORPUS:?name the corpus folder}"
H=$(cd "$(dirname "$0")" && pwd);R=$(cd "$H/../../.." && pwd);T=$(mkdir -p "$1" && readlink -f "$1");O=$H/outputs
S=$R/docs/evidence/cdda-b2-study-2026-12-05;mkdir -p "$O" "$T/proto/src/core" "$T/proto/include/kui"
py() { python3 -I "$@"; }
# paths of the two programs, then of all
py - "$S" "$T" <<'P'
import sys;sys.dont_write_bytecode=True;sys.path.insert(0,sys.argv[1]);import corpus
c=corpus.load();k=sorted(c,key=lambda i:int(i.split('-')[0]))
open(sys.argv[2]+'/all.tsv','w').writelines('%s\t%s\n'%(i,c[i]['path']) for i in k)
open(sys.argv[2]+'/two.tsv','w').writelines('%s\t%s\n'%(i,c[i]['path']) for i in k if i.split('-')[0] in('183','239'))
P
# the prototype: copies of the four files with island-half.patch, never the checkout's own
for f in src/core/vmu_native_patch.c src/core/vmu_native_exit.c include/kui/vmu_native_patch.h include/kui/vmu_native_exit.h;do cp "$R/$f" "$T/proto/$f";done
(cd "$T/proto" && patch -s -p1 < "$H/island-half.patch")
py "$H/rows.py" "$S" 8c1d9000 8cf77000 > "$T/rows.h" 2> "$O/programs.txt"
bash "$H/build.sh" "$R" "$T/today" "$T/rows.h"
bash "$H/build.sh" "$R" "$T/half" "$T/rows.h" "$T/proto"
{ echo "== today's source";"$T/today/vo_records" 37ff < "$T/two.tsv" || true;echo "== with the two-pool proof of island-half.patch";"$T/half/vo_records" 37ff < "$T/two.tsv"; } > "$O/records.txt"
bash "$H/build_count.sh" "$R" "$R" "$T/today/lines.txt" "$T/count-before" ""
bash "$H/build_count.sh" "$T/proto" "$R" "$T/today/lines.txt" "$T/count-after" "-DKUI_NATIVE_ISLAND_HALF=1"
"$T/count-before/count_exits" 37ff < "$T/all.tsv" > "$O/exits-426-before.tsv"
"$T/count-after/count_exits" 37ff < "$T/all.tsv" > "$O/exits-426-after.tsv"
{ wc -l < "$O/exits-426-after.tsv";diff "$O/exits-426-before.tsv" "$O/exits-426-after.tsv" || true; } > "$O/exits-426-moved.txt"
# the US exits: which pool refuses, and why
py "$H/islands.py" 183 8C02163C 8C02166C 8C02169C > "$O/islands-us.txt"
# fixed addresses above the file, both programs
{ echo "== 183";py "$H/names.py" 183 8C19ED4C 8D000000;echo "== 239";py "$H/names.py" 239 8C24CC2C 8D000000; } > "$O/fixed-addresses.txt"
# the US routines the study reads, found again in the Japanese program
py "$H/match.py" 8C01D0A0 8C01D0E0 8C1701A0 8C170210 8C16F540 8C16F5F0 8C0192F2 8C019380 8C019098 8C019130 8C16EF36 8C16EF80 \
  8C16F140 8C16F200 8C16F7A0 8C16F810 8C02163C 8C0216C0 8C012E42 8C012E6A 8C012EA2 8C012EB6 8C012EB6 8C012EF0 8C012F88 8C013020 8C0DA7A0 8C0DA800 8C0D2700 8C0D2726 8C0D9942 8C0D9960 \
  8C0D99DC 8C0D9B40 > "$O/us-in-japan.txt"
