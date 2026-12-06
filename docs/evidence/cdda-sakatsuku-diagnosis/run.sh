#!/bin/bash
# Sakatsuku diagnosis (docs/cdda-sakatsuku-diagnosis.md): K-UI's record and the CD music reader's placement check for
# both programs, and the reader's stage objects over the pool's start. Writes placement.txt and stage-objects.txt.
# usage: run.sh CORPUS READER_BUILD SCRATCH
#   CORPUS: the unpacked bundle with games/ (the owner's programs; never committed)
#   READER_BUILD: the build directory of b3fd7835b486's recipe (docs/evidence/pal-60hz-tv/package-INVENTORY.json)
set -e
C=$1; B=$2; S=$3; R=$(cd "$(dirname "$0")/../../.." && pwd); E=$R/docs/evidence/cdda-sakatsuku-diagnosis
cd $R
DEF="-DKUI_NATIVE_READAHEAD=1 -DKUI_NATIVE_GENERAL_LEAN_LAYOUT=1 -DKUI_NATIVE_SPLIT_CONTROLLER_GENERAL=1 \
 -DKUI_NATIVE_SPLIT_CONTROLLER_ISOLATION=1 -DKUI_NATIVE_RA_TICK_OFF_ISOLATION=1 -DKUI_NATIVE_DUAL_READERS=1 \
 -DKUI_VMU_NATIVE_CACHED_CODE=1 -DKUI_VMU_NATIVE_PERSISTENT_PROBE=1 -DKUI_NATIVE_BACKGROUND_COMPACT=1 \
 -DKUI_NATIVE_EXIT_RULE_FORMS=1 -DKUI_NATIVE_EXIT_RULES=1 -DKUI_NATIVE_DATA_WORD_PROOF=1"
REST="src/core/vmu_native_program.c src/core/vmu_native_discovery.c src/core/vmu_native_layout.c \
 src/core/vmu_native_runtime.c src/core/vmu_native_heap.c src/core/vmu_native_stage_placement.c \
 src/core/hash.c src/core/data.c src/core/vmu_native_exit.c src/core/vmu_native_resolution_cache.c \
 src/core/vmu_native_patch.c"
cc -std=c11 -O2 -Wall $DEF -I include -I src/core $E/placement.c $REST -o $S/placement
sha256sum $B/retail-toy-test-105.kui | sed 's|  .*/| reader module |'
python3 -I -c "import sys;k=open(sys.argv[1],'rb').read();s=open(sys.argv[2],'rb').read();print('stage.bin inside the module at',k.find(s))" \
  $B/retail-toy-test-105.kui $B/stage.bin
END=$(sh4-linux-gnu-nm $B/stage.elf | awk '$3=="__retail_stage_bss_end"{print $1}')
{ for d in 1033-HDR-0126-SAKATUKUTOKUDAIGO 1035-HDR-0183-SAKATUKUTOKUDAIGO2; do
    echo "== $d, 1ST_READ.BIN sha256 $(sha256sum $C/games/$d/1ST_READ.BIN | cut -c1-64)"
    $S/placement $C/games/$d/1ST_READ.BIN 8ce00000 $END; done; } > $E/placement.txt
{ echo "b3fd7835b486's stage (stage.elf of its recipe): objects of 1 KiB or more in its memory past the binary"
  echo "(__retail_stage_binary_end .. __retail_stage_bss_end), address, size, name"
  sh4-linux-gnu-nm -n -S $B/stage.elf | awk '{a=strtonum("0x"$1)} a>=0x8ce55340 && a<strtonum("0x'$END'") && NF==4 && strtonum("0x"$2)>=0x400 {print $1, $2, $4}'
  sh4-linux-gnu-nm -n $B/stage.elf | awk '$3=="_start" || $3=="__retail_stage_binary_end" || $3=="__retail_stage_bss_end" {print $1, $3}'; } > $E/stage-objects.txt
cat $E/placement.txt $E/stage-objects.txt
