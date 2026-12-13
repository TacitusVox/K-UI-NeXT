#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# pd 1.07 round 3, check 2 (docs/cdda-early-sdk-pd107-round-3-spec.md 5): switch off. The reader built without
# TOY_PD107_RAM_END (build.sh off, label 372697beaff9) must equal 372697beaff9's bytes (df4e520a...); beside it,
# vmu_native_heap.c and vmu_native_stage_placement.c preprocessed without the switch, by every compile line the off
# build ran for them (the stage's and the worker's), equal 3ec361b0's preprocessed by the same lines, whitespace
# aside (preprocessor line markers dropped). The build folder's generated headers are the new worktree's for both.
# usage: check2.sh NEW_WORKTREE BASE_WORKTREE BUILD_LOG
export PATH=/home/user/K-UI-NeXT/.deps/sh-elf/bin:$PATH
NEW=$(readlink -f ${1:?}); BASE=$(readlink -f ${2:?}); LOG=$(readlink -f ${3:?})
echo "off build:  $(sha256sum < $NEW/build/ramend-off/retail-toy-test-105.kui | cut -c1-64)"
echo "recorded:   df4e520a60e1f4ac12cb75713266a30a8663103894070774033c2fe1d65dbba5"
cmp $NEW/build/ramend-off/retail-toy-test-105.kui \
  /home/user/K-UI-NeXT/docs/evidence/cdda-early-sdk-pd107-round-2/retail-native-cdda-372697beaff9.kui \
  && echo "PASS switch off: byte-identical to 372697beaff9" || echo "FAIL switch off differs"
T=$(mktemp -d); trap 'rm -rf "$T"' EXIT
# Some compile lines print over two lines (a flag value ends in a newline): join a line that starts with " -".
awk '/^ -/ {sub(/ \\$/,"",prev); prev=prev $0; next} {if(prev!="") print prev; prev=$0} END {print prev}' $LOG |
  grep -E '^sh-elf-gcc .* -c src/core/(vmu_native_heap|vmu_native_stage_placement)\.c -o build/ramend-off/' > $T/lines
echo "compile lines for the two files in the off build: $(wc -l < $T/lines)"
n=0; bad=0
while IFS= read -r line; do
  n=$((n+1)); src=$(echo "$line" | grep -oE 'src/core/[a-z_]+\.c'); out=$(echo "$line" | grep -oE '\-o [^ ]+' | cut -c4-)
  cmd=$(echo "$line" | sed -E 's/ -MMD -MP//; s/ -o [^ ]+//; s/ -c / -E -P /; s/ -flto//; s/ -fcallgraph-info=su//; s# -Ibuild/# -I'"$NEW"'/build/#g')
  (cd $NEW && eval "$cmd" 2>/dev/null | tr -s ' \t\n' ' ' > $T/new.$n) ; (cd $BASE && eval "$cmd" 2>/dev/null | tr -s ' \t\n' ' ' > $T/base.$n)
  if [ -s $T/new.$n ] && cmp -s $T/new.$n $T/base.$n; then r=equal; else r=DIFFERENT; bad=$((bad+1)); fi
  echo "  $src -> $out: $r ($(wc -c < $T/new.$n) bytes)"
done < $T/lines
[ $n -gt 0 ] && [ $bad = 0 ] && echo "PASS preprocessed without the switch: equal to 3ec361b0's in $n of $n" || echo "FAIL $bad of $n differ"
