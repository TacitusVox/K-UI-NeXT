#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# pd 1.07 round 4, check 2 (docs/cdda-early-sdk-pd107-round-4-spec.md 5): the reader unchanged. The reader rebuilt
# at a new commit by round 3's build.sh new (label 36dda6dc085a) must equal 36dda6dc085a's bytes (9aab6ad6...);
# beside it, vmu_native_heap.c, vmu_native_layout.c and vmu_native_resolution_cache.c preprocessed by every compile
# line that build ran for them (the reader's switches) equal 98e7183e's preprocessed by the same lines, whitespace
# aside (line markers dropped). The build folder's generated headers are the new worktree's for both.
# usage: check2.sh NEW_WORKTREE BASE_WORKTREE BUILD_LOG
export PATH=/home/user/K-UI-NeXT/.deps/sh-elf/bin:$PATH
NEW=$(readlink -f ${1:?}); BASE=$(readlink -f ${2:?}); LOG=$(readlink -f ${3:?})
echo "commit:     $(git -C $NEW rev-parse --short=12 HEAD) against $(git -C $BASE rev-parse --short=12 HEAD)"
echo "reader:     $(sha256sum < $NEW/build/ramend-new/retail-toy-test-105.kui | cut -c1-64)"
echo "recorded:   9aab6ad6e7f6b7bed3bfc14f0346e230ead640aeb206276d9d7860976b6115d1"
cmp $NEW/build/ramend-new/retail-toy-test-105.kui \
  /home/user/K-UI-NeXT/docs/evidence/cdda-early-sdk-pd107-round-3/retail-native-cdda-36dda6dc085a.kui \
  && echo "PASS reader: byte-identical to 36dda6dc085a" || echo "FAIL reader differs"
T=$(mktemp -d); trap 'rm -rf "$T"' EXIT
awk '/^ -/ {sub(/ \\$/,"",prev); prev=prev $0; next} {if(prev!="") print prev; prev=$0} END {print prev}' $LOG |
  grep -E '^sh-elf-gcc .* -c src/core/(vmu_native_heap|vmu_native_layout|vmu_native_resolution_cache)\.c -o build/ramend-new/' > $T/lines
echo "compile lines for the three files in the reader build: $(wc -l < $T/lines)"
n=0; bad=0
while IFS= read -r line; do
  n=$((n+1)); src=$(echo "$line" | grep -oE 'src/core/[a-z_]+\.c'); out=$(echo "$line" | grep -oE '\-o [^ ]+' | cut -c4-)
  cmd=$(echo "$line" | sed -E 's/ -MMD -MP//; s/ -o [^ ]+//; s/ -c / -E -P /; s/ -flto//; s/ -fcallgraph-info=su//; s# -Ibuild/# -I'"$NEW"'/build/#g')
  (cd $NEW && eval "$cmd" 2>/dev/null | tr -s ' \t\n' ' ' > $T/new.$n) ; (cd $BASE && eval "$cmd" 2>/dev/null | tr -s ' \t\n' ' ' > $T/base.$n)
  if [ -s $T/new.$n ] && cmp -s $T/new.$n $T/base.$n; then r=equal; else r=DIFFERENT; bad=$((bad+1)); fi
  echo "  $src -> $out: $r ($(wc -c < $T/new.$n) bytes)"
done < $T/lines
[ $n -gt 0 ] && [ $bad = 0 ] && echo "PASS preprocessed with the reader's switches: equal to 98e7183e's in $n of $n" || echo "FAIL $bad of $n differ"
