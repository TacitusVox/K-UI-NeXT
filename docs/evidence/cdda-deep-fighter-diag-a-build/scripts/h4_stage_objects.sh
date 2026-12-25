#!/bin/bash
# H4 "stage objects equal" (docs/cdda-deep-fighter-diag-a-spec.md 7), in the scratch replay tree
# (bcbd183b + VGA lines + fix A, with commit 1's reader-input diff applied): build the standalone with
# the same label (2397bf1951ca) and the switch off, then on, and compare every stage object. The stage
# embeds the resident: retail_stage.c includes the generated standalone_symbols.h (resident
# addresses), stage_asm.o carries resident-sci.bin and entry_asm.o carries stage.bin. For retail_stage.o
# the on build's compile is repeated with the off build's standalone_symbols.h; it must then equal off's.
# usage: h4_stage_objects.sh REPLAY_TREE OUT
T=$1; O=$2; mkdir -p $O; cd $T || exit 1; source .deps/kos/environ.sh >/dev/null 2>&1
F=build/native-standalone-general
sums(){ (cd $F; find stage -name '*.o' | sort | xargs sha256sum; sha256sum stage_asm.o entry_asm.o resident_asm.o stage.bin resident-sci.bin); }
for s in 0 1; do
  rm -rf "${T:?}/$F"
  make -j4 -f Makefile.native-standalone-general BUILD_ID=2397bf1951ca STANDALONE_DISC_HEADER=1 STANDALONE_STOP_STEP=$s $F/retail-native-standalone.kui > $O/build-$s.log 2>&1 || exit 1
  sums > $O/objects-$s.txt; cp $F/standalone_symbols.h $O/standalone_symbols-$s.h; cp $F/stage/src/loader/retail_stage.o $O/retail_stage-$s.o
done
echo "stage objects that differ, switch off vs on, same label:"; diff $O/objects-0.txt $O/objects-1.txt | grep '^>' | awk '{print "  " $3}'
echo "generated standalone_symbols.h, off vs on:"; diff $O/standalone_symbols-0.h $O/standalone_symbols-1.h | sed 's/^/  /'
cmd=$(grep -- "-o $F/stage/src/loader/retail_stage.o" $O/build-1.log)
cp $O/standalone_symbols-0.h $F/standalone_symbols.h
eval "${cmd/-o $F\/stage\/src\/loader\/retail_stage.o/-o $O/retail_stage-1-with-off-symbols.o}"
if cmp -s $O/retail_stage-0.o $O/retail_stage-1-with-off-symbols.o; then
  echo "retail_stage.o, switch on, compiled with the off build's symbols header: equal to off's (the only difference is the resident's moved addresses)"
else echo "retail_stage.o with the off symbols header: DIFFERS"; fi
