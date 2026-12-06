#!/bin/bash
# Option B study (docs/cdda-sakatsuku-option-b.md): what the CD music reader's stage still needs
# once the game's heap initializer has run, where it would sit with five relay-only buffers moved,
# and what Sakatsuku 1 and 2 run before their heap call. Writes every .txt in this folder.
# usage: run.sh CORPUS READER_BUILD SCRATCH
#   CORPUS: the unpacked bundle with games/ (the owner's programs; never committed)
#   READER_BUILD: the build directory of b3fd7835b486's recipe, relative to the repository
#     (docs/evidence/pal-60hz-tv/package-INVENTORY.json), e.g. build/tv60-b3fd7835b486
#   SCRATCH: a directory for the disassemblies; the games' stay there and are never committed
set -e
C=$(cd "$1" && pwd); B=$2; mkdir -p "$3"; S=$(cd "$3" && pwd)
R=$(cd "$(dirname "$0")/../../.." && pwd); E=$R/docs/evidence/cdda-sakatsuku-option-b
cd "$R"
P="python3 -I"
D1=1033-HDR-0126-SAKATUKUTOKUDAIGO; D2=1035-HDR-0183-SAKATUKUTOKUDAIGO2
{ sha256sum $B/retail-toy-test-105.kui | sed 's|  .*/| reader module |'
  sha256sum $B/stage.elf $B/stage.bin $B/stage.map | sed 's|  .*/| |'
  for d in $D1 $D2; do echo "$(sha256sum $C/games/$d/1ST_READ.BIN | cut -c1-64) $d/1ST_READ.BIN"; done; } > $E/inputs.txt
# The stage: symbols, code, image and GCC's stack sizes.
sh4-linux-gnu-nm -n -S $B/stage.elf > $S/stage.nm
sh4-linux-gnu-objdump -d $B/stage.elf > $S/stage.dis
cp $B/stage.bin $S/stage.bin
find $B/stage -name '*.su' | sort | xargs cat | sed 's/^.*://' > $S/stage-su.txt
# Step 5 (the installer, after the game's initializer) and step 3 (before it: the put-back entry
# and Time Stalkers' early-clear hook).
LATE="_kui_vmu_observe_stage_install _kui_native_preclear_stage_install _kui_native_preclear_finish"
PRE="_kui_native_hook_putback _kui_native_hook_putback_run _native_preclear_hook"
$P $E/late2.py $S/stage.nm $S/stage.dis $LATE > $E/late-set.txt
$P $E/late2.py $S/stage.nm $S/stage.dis $PRE > $E/pre-set.txt
$P $E/resolve.py $S/stage.nm $S/stage.dis $LATE > $E/resolve-late.txt
{ printf 'functions reached:'
  cat $E/late-set.txt $E/pre-set.txt | sed -n 's/^functions reached: //p' | tr ' ' '\n' | sort -u | tr '\n' ' '
  echo; } > $S/steps35-functions.txt
$P $E/handed.py $S/stage.nm $S/stage.dis $S/steps35-functions.txt > $E/handed.txt
$P $E/addrtaken.py $S/stage.nm $S/stage.dis $S/steps35-functions.txt > $E/addrtaken.txt
# The five buffers B1 moves: who names them, and who takes those functions' addresses.
$P $E/buffers.py $S/stage.nm $S/stage.dis $S/steps35-functions.txt _native_persist_read_cache \
  _scramble_index _native_persist_work _raw_boot _smash_fat_read_cache > $E/buffers.txt
$P $E/stackdepth.py $S/stage.nm $S/stage.dis $S/stage-su.txt $LATE > $E/stack-late.txt
$P $E/stackdepth.py $S/stage.nm $S/stage.dis $S/stage-su.txt _kui_native_hook_putback _kui_native_hook_putback_run > $E/stack-pre.txt
# The layout with the five relay-only buffers moved above the rest.
$P $E/relayout.py $B/stage.map sh4-linux-gnu-objdump "$R" > $E/relayout.txt
$P $E/newaddr.py $B/stage.map sh4-linux-gnu-objdump "$R" $E/late-set.txt $E/pre-set.txt > $E/newaddr.txt
# The games: start-up path, code before the heap call, the whole program's high literals.
ROOTS="8c01b5a2 8c01b328 8c025a38 8c01f3e4"
for n in 1 2; do
  d=$D1; [ $n = 2 ] && d=$D2
  sh4-linux-gnu-objdump -D -b binary -m sh4 -EL --adjust-vma=0x8c010000 $C/games/$d/1ST_READ.BIN > $S/sak$n.dis
  $P $E/gchain.py $S/sak$n.dis $C/games/$d/1ST_READ.BIN > $E/gchain-sak$n.txt
  $P $E/gdescent.py $S/sak$n.dis 8c01e944 $ROOTS > $E/gdescent-sak$n.txt
  $P $E/gscan.py $S/sak$n.dis > $E/gscan-sak$n.txt
done
# Host check 1: the SCI family finder (the install's structural SCI route) on both programs and
# three games that played with CD music in round 2.
cc -std=c11 -O2 -Wall -Wextra -Werror -Wpedantic -I include tools/native_sci_family_probe.c \
  src/core/native_sdk_sci_family.c src/core/hash.c src/core/data.c -o $S/sci-probe
for d in $D1 $D2 859-T-17713N-POD-SPEEDZONE 255-T17714D50-DISNEY-S-DONALD-DUCK-GOIN-QUACKER \
    1473-T19706M-YUME-NO-TSUBASA; do
  printf '%s ' $d; $S/sci-probe $C/games/$d/1ST_READ.BIN | python3 -I -c 'import json,sys; d=json.load(sys.stdin); print(" ".join("%s=%s" % (k, d[k] if k == "sdk_sci_family" else "%08X" % d[k]) for k in d))'
done > $E/sci-family.txt
# Host check 2: fixed addresses in the newly needed and the freed range, over all 426 programs.
B2_CORPUS=$C $P $E/litscan.py docs/evidence/cdda-sakatsuku-diagnosis/sweep.json > $E/litscan.txt
$P $E/gdiff.py $C/games/$D1/1ST_READ.BIN $S/sak1.dis $C/games/$D2/1ST_READ.BIN $S/sak2.dis 8c01e944 $ROOTS > $E/gdiff.txt
head -6 $E/late-set.txt $E/pre-set.txt $E/relayout.txt $E/newaddr.txt
tail -1 $E/newaddr.txt; head -4 $E/gdescent-sak1.txt; cat $E/gdiff.txt
