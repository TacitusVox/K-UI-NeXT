#!/bin/bash
# 7.1 adapters row: the Toy (raw, cooked) and MDK2 adapters by tools/build_native_cdda_compat.py's own make
# commands, in clean worktrees before (b40b84d9) and after commit 3 (0c3dccf3, which holds the amended commit 1), with one fixed build ID.
S=$1; W=/home/user/K-UI-NeXT/.claude/worktrees/sci3cd; ID=0000000ada01
TOY="PRIVATE_P2=1 LOADER_TRACE=1 DATA_PROBE=1 DATA_SCHEDULE_MODE=2 DATA_BUDGET_PROFILE=4 AD_FOLLOWUP_PROFILE=2 DATA_TUNING_PROFILE=1 STARTUP_IRQ_PROFILE=1 DATA_PIPELINE_PROFILE=2"
for side in "before b40b84d9" "after 0c3dccf3"; do set -- $side; name=$1; rev=$2
  T=$S/wt-$name; git -C $W worktree add --detach $T $rev >/dev/null 2>&1 || { echo "worktree $1 failed"; exit 1; }
  ln -sfn /home/user/K-UI-NeXT/.deps $T/.deps
  ( cd $T; source .deps/kos/environ.sh >/dev/null 2>&1; export PATH=$T/.deps/sh-elf/bin:$PATH
    for profile in toy-raw toy-cooked mdk2; do
      if [ $profile = mdk2 ]; then mk=Makefile.mdk2_cdda; fl=""; else mk=Makefile.toy_pilot; fl="$TOY"; fi
      [ $profile = toy-cooked ] && fl="$fl COOKED_DATA_PROFILE=1"
      for mode in "reference 0" "compat 1"; do set -- $mode
        d=build/native-$1-$profile
        make -f $mk BUILD=$d BUILD_ID=$ID NATIVE_COMPAT=$2 -j2 $fl all > $S/$name-$1-$profile.log 2>&1 || echo "FAIL $name $1 $profile"
      done; done
    find build -path '*native-*' -name '*.kui' | sort | xargs sha256sum ) | sed "s#^#$name #" > $S/$name.sha256
  echo "$name changes: $(git -C $T status --porcelain --untracked-files=no | wc -l)" >> $S/changes.txt
done
paste -d' ' <(awk '{print $2, $3}' $S/before.sha256) <(awk '{print $2, $3}' $S/after.sha256) | \
  awk '{v=($1==$3 && $2==$4)?"same":"DIFFERS"; print v, $2, $1}' > $S/compare.txt
cat $S/compare.txt; echo "files: $(wc -l < $S/compare.txt), differ: $(grep -c DIFFERS $S/compare.txt)"
for s in before after; do git -C $W worktree remove --force $S/wt-$s; done
