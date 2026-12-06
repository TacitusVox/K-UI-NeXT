#!/bin/bash
# Check 6: K-UI 389f5acbe5d2's own window functions (sweep_b1.c, compiled at that commit) and the diagnosis's
# placement check, with the pool-watch reader's bytes, on both Sakatsuku programs. usage: check6.sh READER
set -e
S=/tmp/claude-0/-home-user-K-UI-NeXT/ab916df9-0d73-5544-8f98-7ed71687a0dd/scratchpad; M=$(cd $(dirname $1) && pwd)/$(basename $1)
G=$S/cdaudio-20nov/games; EV=/home/user/K-UI-NeXT/docs/evidence; cd $S/pw/kui
echo "K-UI source $(git rev-parse --short=12 HEAD); reader $(sha256sum $M | cut -c1-64)"
DEF="-DKUI_NATIVE_READAHEAD=1 -DKUI_NATIVE_GENERAL_LEAN_LAYOUT=1 -DKUI_NATIVE_SPLIT_CONTROLLER_GENERAL=1 \
 -DKUI_NATIVE_SPLIT_CONTROLLER_ISOLATION=1 -DKUI_NATIVE_RA_TICK_OFF_ISOLATION=1 -DKUI_NATIVE_DUAL_READERS=1 \
 -DKUI_VMU_NATIVE_CACHED_CODE=1 -DKUI_VMU_NATIVE_PERSISTENT_PROBE=1 -DKUI_NATIVE_BACKGROUND_COMPACT=1 \
 -DKUI_NATIVE_EXIT_RULE_FORMS=1 -DKUI_NATIVE_EXIT_RULES=1 -DKUI_NATIVE_DATA_WORD_PROOF=1"
REST="src/core/vmu_native_program.c src/core/vmu_native_discovery.c src/core/vmu_native_layout.c \
 src/core/vmu_native_runtime.c src/core/vmu_native_heap.c src/core/vmu_native_stage_placement.c \
 src/core/hash.c src/core/data.c src/core/vmu_native_exit.c src/core/vmu_native_resolution_cache.c \
 src/core/vmu_native_patch.c"
cc -std=c11 -O2 -Wall -Wextra -Werror $DEF -I include -I src/core $EV/cdda-sakatsuku-b1/sweep_b1.c $REST -o $S/pw/sweep_b1
cc -std=c11 -O2 -Wall $DEF -I include -I src/core $EV/cdda-sakatsuku-diagnosis/placement.c $REST -o $S/pw/placement
for d in 1033-HDR-0126-SAKATUKUTOKUDAIGO 1035-HDR-0183-SAKATUKUTOKUDAIGO2; do
  echo "== $d, 1ST_READ.BIN sha256 $(sha256sum $G/$d/1ST_READ.BIN | cut -c1-64)"
  echo "sweep_b1 (pool-watch reader, installed reader b3fd7835b486, stage end 8ce80000):"
  $S/pw/sweep_b1 $G/$d/1ST_READ.BIN $M $EV/pal-60hz-tv/retail-native-cdda-b3fd7835b486.kui 8ce80000
  echo "the same with B1's reader 41d5b94ad737:"
  $S/pw/sweep_b1 $G/$d/1ST_READ.BIN $EV/cdda-sakatsuku-b1/retail-native-cdda-41d5b94ad737.kui $EV/pal-60hz-tv/retail-native-cdda-b3fd7835b486.kui 8ce80000
  echo "placement, stage ending at 8ce80000:"
  $S/pw/placement $G/$d/1ST_READ.BIN 8ce00000 8ce80000
done
