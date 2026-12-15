#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# Fix A1, check 2 (docs/cdda-disc-check-a1-spec.md 6): preprocessing with the switch off. Every translation unit
# (.c and .S) of each installed recipe that opens the stage (the A1 spec's recipes.sh dry runs: the CD music reader
# by round 3's recipe, the CART lease reader, the installed dual and dual-a1, Standard retail-boot, the physical-disc
# VMU readers and -a1, the Smash native menu reader) and every K-UI object (Makefile.dc's build/kui-runtime.elf as
# tools/build_distribution_gui.sh --candidate builds it, dry run), preprocessed without KUI_NATIVE_DISC_CHECK_PASS in
# the new tree and in the base tree, must be equal, line markers and whitespace aside (-E -P, runs of blanks folded).
# Each unit that opens a changed file (vmu_native_exit.h, vmu_native_passive_stage.inc, vmu_native_passive.c) is
# counted. Nothing is compiled here. The six headers a build generates from its linked parts (game_stack_symbols.h,
# hook_putback_symbols.h, vmu_maple_observe_symbols.h, vmu_maple_observe_legacy_symbols.h, smash_menu_return_symbols.h,
# disc_vmu_worker_symbols.h) are absent in a dry run; one copy of each, from the GEN_DIRs (real builds of the new tree:
# the CD music reader's switch-off build, and the Smash native menu and physical-disc VMU builds made up to that header),
# is given to both trees alike (-idirafter), so that every unit preprocesses whole. A unit whose preprocessing fails
# (exit status) in both trees with the same message is listed apart, never counted as equal.
# usage: check2.sh NEW_TREE BASE_TREE SCRATCH GEN_DIR...
export PATH=/home/user/K-UI-NeXT/.deps/sh-elf/bin:$PATH
NEW=$(readlink -f ${1:?}); BASE=$(readlink -f ${2:?}); S=$(readlink -f ${3:?}); shift 3; mkdir -p $S/dry $S/gen
for h in game_stack_symbols.h hook_putback_symbols.h vmu_maple_observe_symbols.h vmu_maple_observe_legacy_symbols.h \
         smash_menu_return_symbols.h disc_vmu_worker_symbols.h; do
  for g in "$@"; do [ -f $g/$h ] && { cp $g/$h $S/gen/$h; break; }; done; [ -f $S/gen/$h ] || { echo "no $h"; exit 1; }
  echo "generated header $h from ${g#$NEW/}: $(sha256sum < $S/gen/$h | cut -c1-16)"; done
H=$(cd "$(dirname "$0")" && pwd)
echo "# check 2: new $(git -C $NEW rev-parse --short=12 HEAD) (worktree changes $(git -C $NEW status --porcelain --untracked-files=no | wc -l)), base $(git -C $BASE rev-parse --short=12 HEAD)"
WT=$NEW DRY=$S/dry bash $NEW/docs/evidence/cdda-disc-check-a1-spec/recipes.sh > $S/recipes-new.txt 2>&1
echo "recipes.sh dry runs at the new tree: $(grep -c '^==' $S/recipes-new.txt) recipes; switch lines equal to the spec's outputs/recipes.txt: $(cmp -s $S/recipes-new.txt $NEW/docs/evidence/cdda-disc-check-a1-spec/outputs/recipes.txt && echo yes || echo NO)"
grep -h '' $S/dry/dry-*.txt | grep -E '^sh-elf-gcc .* -c [^ ]+\.(c|S)( |$)' | grep -v -- '-DKUI_NATIVE_DISC_CHECK_PASS' | sort -u > $S/lines-readers
( cd $NEW && source .deps/kos/environ.sh >/dev/null 2>&1 && make -n -B -f Makefile.dc build/kui-runtime.elf BUILD_ID=000000000000 \
    RUNTIME_MODULE_BUNDLE=/nonexistent NATIVE_STANDARD_MANIFEST=resources/updater-bindings/vga-standard.h \
    KUI_SMASH_LAUNCH_TIMING=1 KUI_GITHUB_NIGHTLY=0 KUI_UPDATE_REVIEW_FEED=0 2>/dev/null ) |
  sed -e :a -e '/\\$/N; s/\\\n//; ta' | grep -E '^kos-cc .* -c [^ ]+\.(c|S)( |$)' | sort -u > $S/lines-kui
echo "compile lines: readers $(wc -l < $S/lines-readers), K-UI $(wc -l < $S/lines-kui)"
cat $S/lines-readers $S/lines-kui > $S/lines
set +u; source /home/user/K-UI-NeXT/.deps/kos/environ.sh >/dev/null 2>&1
n=0; eq=0; bad=0; both=0; opens=0; : > $S/detail
while IFS= read -r line; do
  n=$((n+1))
  cmd=$(echo "$line" | sed -E 's/ -MMD//; s/ -MP//; s/ -MF [^ ]+//; s/ -o [^ ]+//; s/ -c / -E -P /; s/ -flto//; s/ -fcallgraph-info=su//; s/ -fstack-usage//')" -idirafter $S/gen"
  mark=$(echo "$line" | sed -E 's/ -MMD//; s/ -MP//; s/ -MF [^ ]+//; s/ -o [^ ]+//; s/ -c / -E /; s/ -flto//; s/ -fcallgraph-info=su//; s/ -fstack-usage//')" -idirafter $S/gen"
  src=$(echo "$line" | grep -oE ' -c [^ ]+' | cut -c5-)
  (cd $NEW && set -o pipefail && eval "$cmd" 2>$S/new.err | tr -s ' \t\n' ' ' > $S/new.i); rn=$?
  (cd $BASE && set -o pipefail && eval "$cmd" 2>$S/base.err | tr -s ' \t\n' ' ' > $S/base.i); rb=$?
  o=$(cd $NEW && eval "$mark" 2>/dev/null | grep -cE '^# [0-9]+ "[^"]*(vmu_native_exit\.h|vmu_native_passive_stage\.inc|vmu_native_passive\.c)"')
  [ "${o:-0}" -gt 0 ] && { opens=$((opens+1)); tag=opens; } || tag=-
  if [ $rn = 0 ] && [ $rb = 0 ] && [ -s $S/new.i ] && cmp -s $S/new.i $S/base.i; then eq=$((eq+1)); r=equal
  elif [ $rn != 0 ] && [ $rb != 0 ] && cmp -s $S/new.err <(sed "s#$BASE#$NEW#g" $S/base.err); then both=$((both+1)); r="fails alike: $(head -1 $S/new.err | sed "s#$NEW/##g" | cut -c1-120)"
  else bad=$((bad+1)); r=DIFFERENT; fi
  echo "$src $tag $r" >> $S/detail
done < $S/lines
sort $S/detail | uniq -c | sed 's/^ *//' > $S/detail-counted
echo "units: $n; equal $eq; fail alike in both trees $both; different $bad; units that open a changed file: $opens"
echo "units that open a changed file (source, count of compile lines, result):"
grep ' opens ' $S/detail | sort | uniq -c | sed 's/^ */  /'
[ $bad = 0 ] && echo "PASS preprocessed without the switch: equal to the base's in every unit that preprocesses" || { echo "FAIL $bad differ:"; grep DIFFERENT $S/detail | sed 's/^/  /'; }
[ $both = 0 ] || { echo "units that fail alike (both trees, same message):"; grep 'fails alike' $S/detail | sort | uniq -c | sed 's/^ */  /'; }
