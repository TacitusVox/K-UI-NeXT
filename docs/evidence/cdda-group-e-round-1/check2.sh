#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# CD music group E round 1, check 2 (docs/cdda-group-e-round-1-spec.md 5): preprocessing with the switch off. Fix
# S5's check2.sh (docs/evidence/cdda-s5-cached-route-bind/check2.sh) with this round's switch and changed files.
# Every translation unit (.c and .S compile lines) of every recipe in the S1 spec's recipes.sh (the source inventory
# of 11 December, A1's CD music recipe, the CART lease recipe, K-UI's runtime and the others), preprocessed without
# KUI_NATIVE_ENTRY_ROOT in the new tree and in the base tree, must be equal, line markers and whitespace aside (-E -P,
# runs of blanks folded). Only K-UI's runtime lines may carry the switch (Makefile.dc's GUI_ENTRY_ROOT, default 1, on
# its layout-rule objects and vmu_native_heap.o); it is removed from them here, which is the build with
# GUI_ENTRY_ROOT=0. Each unit that opens a changed file (vmu_native_layout.c or .h, vmu_native_heap.c,
# games_native_cache.inc, games_native_repeat.inc) is counted. Nothing is compiled. The six headers a build generates
# from its linked parts are given to both trees alike (-idirafter), one copy each, from the GEN_DIRs (real builds of
# the new tree). A unit whose preprocessing fails in both trees with the same message is listed apart, never counted
# as equal.
# usage: check2.sh NEW_TREE BASE_TREE SCRATCH GEN_DIR...
export PATH=/home/user/K-UI-NeXT/.deps/sh-elf/bin:$PATH
NEW=$(readlink -f ${1:?}); BASE=$(readlink -f ${2:?}); S=$(readlink -f ${3:?}); shift 3; mkdir -p $S/dry $S/gen
for h in game_stack_symbols.h hook_putback_symbols.h vmu_maple_observe_symbols.h vmu_maple_observe_legacy_symbols.h \
         smash_menu_return_symbols.h disc_vmu_worker_symbols.h; do
  for g in "$@"; do [ -f $g/$h ] && { cp $g/$h $S/gen/$h; break; }; done; [ -f $S/gen/$h ] || { echo "no $h"; exit 1; }
  echo "generated header $h from ${g#$NEW/}: $(sha256sum < $S/gen/$h | cut -c1-16)"; done
echo "# check 2: new $(git -C $NEW rev-parse --short=12 HEAD) (worktree changes $(git -C $NEW status --porcelain --untracked-files=no | wc -l)), base $(git -C $BASE rev-parse --short=12 HEAD)"
SPEC=$NEW/docs/evidence/cdda-s1-zero-tail-cache-spec
WT=$NEW DRY=$S/dry bash $SPEC/recipes.sh > $S/recipes-new.txt 2>&1
echo "recipes.sh dry runs at the new tree: $(grep -c '^==' $S/recipes-new.txt) recipes; equal to the spec's outputs/recipes.txt: $(cmp -s $S/recipes-new.txt $SPEC/outputs/recipes.txt && echo yes || echo NO)"
grep -h '' $S/dry/dry-*.txt | grep -E '^(sh-elf-gcc|kos-cc) .* -c [^ ]+\.(c|S)( |$)' | sort -u > $S/lines
echo "compile lines (sh-elf-gcc and kos-cc, .c and .S, all recipes, unique): $(wc -l < $S/lines); with the new switch: $(grep -c -- '-DKUI_NATIVE_ENTRY_ROOT' $S/lines)"
for f in $S/dry/dry-*.txt; do k=$(grep -c -- '-DKUI_NATIVE_ENTRY_ROOT' $f.cc); [ "$k" = 0 ] || { echo "  recipe ${f##*/dry-} lines with the switch: $k:"; grep -- '-DKUI_NATIVE_ENTRY_ROOT' $f.cc | grep -oE ' -c [^ ]+' | sed 's/^ -c /    /' | sort -u; }; done
set +u; source /home/user/K-UI-NeXT/.deps/kos/environ.sh >/dev/null 2>&1
n=0; eq=0; bad=0; both=0; opens=0; : > $S/detail
while IFS= read -r line; do
  n=$((n+1))
  cmd=$(echo "$line" | sed -E 's/ -DKUI_NATIVE_ENTRY_ROOT=1//g; s/ -MMD//; s/ -MP//; s/ -MF [^ ]+//; s/ -o [^ ]+//; s/ -c / -E -P /; s/ -flto//; s/ -fcallgraph-info=su//; s/ -fstack-usage//')" -idirafter $S/gen"
  mark=$(echo "$line" | sed -E 's/ -DKUI_NATIVE_ENTRY_ROOT=1//g; s/ -MMD//; s/ -MP//; s/ -MF [^ ]+//; s/ -o [^ ]+//; s/ -c / -E /; s/ -flto//; s/ -fcallgraph-info=su//; s/ -fstack-usage//')" -idirafter $S/gen"
  src=$(echo "$line" | grep -oE ' -c [^ ]+' | cut -c5-)
  (cd $NEW && set -o pipefail && eval "$cmd" 2>$S/new.err | tr -s ' \t\n' ' ' > $S/new.i); rn=$?
  (cd $BASE && set -o pipefail && eval "$cmd" 2>$S/base.err | tr -s ' \t\n' ' ' > $S/base.i); rb=$?
  o=$(cd $NEW && eval "$mark" 2>/dev/null | grep -cE '^# [0-9]+ "[^"]*(vmu_native_layout\.(c|h)|vmu_native_heap\.c|games_native_cache\.inc|games_native_repeat\.inc)"')
  [ "${o:-0}" -gt 0 ] && { opens=$((opens+1)); tag=opens; } || tag=-
  if [ $rn = 0 ] && [ $rb = 0 ] && [ -s $S/new.i ] && cmp -s $S/new.i $S/base.i; then eq=$((eq+1)); r=equal
  elif [ $rn != 0 ] && [ $rb != 0 ] && cmp -s $S/new.err <(sed "s#$BASE#$NEW#g" $S/base.err); then both=$((both+1)); r="fails alike: $(head -1 $S/new.err | sed "s#$NEW/##g" | cut -c1-120)"
  else bad=$((bad+1)); r=DIFFERENT; fi
  echo "$src $tag $r" >> $S/detail
done < $S/lines
echo "units: $n; equal $eq; fail alike in both trees $both; different $bad; units that open a changed file: $opens"
echo "units that open a changed file (source, count of compile lines, result):"
grep ' opens ' $S/detail | sort | uniq -c | sed 's/^ */  /'
[ $bad = 0 ] && echo "PASS preprocessed without the switch: equal to the base's in every unit that preprocesses" || { echo "FAIL $bad differ:"; grep DIFFERENT $S/detail | sed 's/^/  /'; }
[ $both = 0 ] || { echo "units that fail alike (both trees, same message):"; grep 'fails alike' $S/detail | sort | uniq -c | sed 's/^ */  /'; }
