#!/bin/bash
# B1's stage checks (docs/cdda-sakatsuku-b1-delivery.md): the map, the link check's mutation, the option B study's
# descent on the B1 stage, the limit check, and the diagnosis's placement.c with the stage ending at the limit.
# usage: stage.sh CORPUS READER_BUILD SCRATCH   (READER_BUILD: build directory of recipe.txt, e.g. build/b1-41d5b94ad737)
set -e
C=$(cd "$1" && pwd); B=$2; mkdir -p "$3"; S=$(cd "$3" && pwd)
R=$(cd "$(dirname "$0")/../../.." && pwd); E=$R/docs/evidence/cdda-sakatsuku-option-b; N=$R/docs/evidence/cdda-sakatsuku-b1
cd "$R"; export PATH=$R/.deps/sh-elf/bin:$PATH; P="python3 -I"
{ sha256sum $B/retail-toy-test-105.kui | sed 's|  .*/| reader module |'
  sha256sum $B/stage.elf $B/stage.bin $B/stage.map | sed 's|  .*/| |'
  echo "map:"; sh-elf-nm $B/stage.elf | grep -E "retail_stage_(live|bss)_|_live_limit"
  for n in raw_boot scramble_index native_persist_work smash_fat_read_cache native_persist_read_cache; do
    sh-elf-nm -S $B/stage.elf | grep -E " _$n$"; done
  grep -A10 '^ \*(.sbss.stage_early.\*)' $B/stage.map | grep -o '\.sbss\.stage_early\.[a-z_]*'
  echo "record (entry.elf .ce_map_capability):"; sh-elf-objdump -s -j .ce_map_capability $B/entry.elf | tail -1
  echo "allocation_safe's bottom call:"; sh-elf-objdump -d $B/stage.elf | awk '/<_allocation_safe>:/,/^$/' | grep -E "live_limit|bss_end|bottom_allocation"
  # The link check: the stage's own link line with the limit 4 bytes below the live end, at it, and at 8CE80000.
  L=$(grep -A1 -E '^sh-elf-gcc .*-Tsrc/loader/retail_stage.ld' $S/build.log | sed 's/\\$//' | tr '\n' ' ')
  for lim in 0x8ce6f6e4 0x8ce6f6e8 0x8ce80000; do
    M=$(echo "$L" | sed "s#defsym=__retail_stage_live_limit=0x8ce80000#defsym=__retail_stage_live_limit=$lim#; s#-o $B/stage.elf#-o $S/mut-stage.elf#; s#-Map,$B/stage.map#-Map,$S/mut-stage.map#")
    if eval "$M" > $S/mut.log 2>&1; then echo "link with limit $lim: links"; else echo "link with limit $lim: fails: $(grep -o 'retail stage live part.*' $S/mut.log)"; fi
  done
  sh-elf-objcopy -O binary $S/mut-stage.elf $S/mut-stage.bin; cmp -s $S/mut-stage.bin $B/stage.bin && echo "the relink at 0x8ce80000 gives stage.bin again"
} > $N/map.txt
sh4-linux-gnu-nm -n -S $B/stage.elf > $S/stage.nm; sh4-linux-gnu-objdump -d $B/stage.elf > $S/stage.dis; cp $B/stage.bin $S/stage.bin
LATE="_kui_vmu_observe_stage_install _kui_native_preclear_stage_install _kui_native_preclear_finish"
PRE="_kui_native_hook_putback _kui_native_hook_putback_run _native_preclear_hook"
$P $E/late2.py $S/stage.nm $S/stage.dis $LATE > $N/late-set.txt
$P $E/late2.py $S/stage.nm $S/stage.dis $PRE > $N/pre-set.txt
{ printf 'functions reached:'
  cat $N/late-set.txt $N/pre-set.txt | sed -n 's/^functions reached: //p' | tr ' ' '\n' | sort -u | tr '\n' ' '; echo; } > $S/steps35-functions.txt
$P $E/buffers.py $S/stage.nm $S/stage.dis $S/steps35-functions.txt _native_persist_read_cache \
  _scramble_index _native_persist_work _raw_boot _smash_fat_read_cache > $N/buffers.txt
{ for f in late pre; do
    cmp -s <(sed -n 's/^functions reached: //p' $E/$f-set.txt) <(sed -n 's/^functions reached: //p' $N/$f-set.txt) \
      && echo "$f-set: the same functions reached as on b3fd7835b486's stage" || echo "$f-set: FUNCTIONS DIFFER"; done
  $P $N/limitcheck.py $S/stage.nm 8ce80000 $N/late-set.txt $N/pre-set.txt; } > $N/limitcheck.txt
DEF="-DKUI_NATIVE_READAHEAD=1 -DKUI_NATIVE_GENERAL_LEAN_LAYOUT=1 -DKUI_NATIVE_SPLIT_CONTROLLER_GENERAL=1 \
 -DKUI_NATIVE_SPLIT_CONTROLLER_ISOLATION=1 -DKUI_NATIVE_RA_TICK_OFF_ISOLATION=1 -DKUI_NATIVE_DUAL_READERS=1 \
 -DKUI_VMU_NATIVE_CACHED_CODE=1 -DKUI_VMU_NATIVE_PERSISTENT_PROBE=1 -DKUI_NATIVE_BACKGROUND_COMPACT=1 \
 -DKUI_NATIVE_EXIT_RULE_FORMS=1 -DKUI_NATIVE_EXIT_RULES=1 -DKUI_NATIVE_DATA_WORD_PROOF=1"
REST="src/core/vmu_native_program.c src/core/vmu_native_discovery.c src/core/vmu_native_layout.c \
 src/core/vmu_native_runtime.c src/core/vmu_native_heap.c src/core/vmu_native_stage_placement.c \
 src/core/hash.c src/core/data.c src/core/vmu_native_exit.c src/core/vmu_native_resolution_cache.c \
 src/core/vmu_native_patch.c"
cc -std=c11 -O2 -Wall $DEF -I include -I src/core $R/docs/evidence/cdda-sakatsuku-diagnosis/placement.c $REST -o $S/placement
{ for d in 1033-HDR-0126-SAKATUKUTOKUDAIGO 1035-HDR-0183-SAKATUKUTOKUDAIGO2; do
    echo "== $d, 1ST_READ.BIN sha256 $(sha256sum $C/games/$d/1ST_READ.BIN | cut -c1-64)"
    $S/placement $C/games/$d/1ST_READ.BIN 8ce00000 8ce80000; done; } > $N/placement.txt
# K-UI's own functions over the 426 programs, with the window end read from each module's bytes.
cc -std=c11 -O2 -Wall -Wextra -Werror $DEF -I include -I src/core $N/sweep_b1.c $REST -o $S/sweep_b1
B2_CORPUS=$C $P $N/run_sweep_b1.py $S/sweep_b1 $B/retail-toy-test-105.kui \
  docs/evidence/pal-60hz-tv/retail-native-cdda-b3fd7835b486.kui 8ce80000 $N/sweep_b1.json
$P $N/tally_b1.py $N/sweep_b1.json docs/evidence/cdda-a2/sweep_a2.json > $N/sweep_b1.txt
cat $N/map.txt $N/limitcheck.txt $N/sweep_b1.txt
