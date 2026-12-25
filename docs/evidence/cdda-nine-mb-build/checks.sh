#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# Checks 2, 3 and 7 of docs/cdda-nine-mb-programs-study.md 7.4 on the build itself: this tree and the final reader. They
# are the steps of ../cdda-nine-mb-programs-study/rerun.sh without its export, patch and trial builds. Each output is
# compared with the study's; only the reader's label, size and CRC may differ.
# usage: B2_CORPUS=DIR bash checks.sh BUILD_DIR SCRATCH OUT
#   DIR: the folder that holds games/. BUILD_DIR: from "build.sh m BUILD_DIR". SCRATCH, OUT: folders outside the tree.
set -eo pipefail
E=$(cd "$(dirname "$0")" && pwd); T=$(git -C "$E" rev-parse --show-toplevel); EV=$T/docs/evidence
H=$EV/cdda-nine-mb-programs-study
: "${B2_CORPUS:?}"; B=$(readlink -f "$1"); mkdir -p "${2:?}" "${3:?}"; W=$(readlink -f "$2"); O=$(readlink -f "$3")
M=$(ls "$E"/retail-native-cdda-m-*.kui); cmp "$M" "$B/retail-toy-test-105.kui"
export B2_CORPUS PYTHONDONTWRITEBYTECODE=1 TMPDIR=$W/tmp ASAN_OPTIONS=detect_leaks=0; mkdir -p "$W/tmp"
G=$B2_CORPUS/games; NM=$T/.deps/sh-elf/bin/sh-elf-nm
D=(1230-6107181-STAR-GLADIATOR-2 1231-T1204M-STAR-GLADIATOR-2 891-T1207N-PLASMA-SWORD 890-T7005D-50-PLASMA-SWORD)
cd "$T"

# 2. The room, beside the accepted everyday reader.
python3 -I -B "$H/room.py" "$NM" "$EV/cdda-run-fix/retail-native-cdda-1897440c59f4.kui" "reader m=$B" | sed 1,4d > "$O/room.txt"

# 3. The rows on the programs, through the reader's own header.
cc -std=c11 -O1 -g -Wall -Wextra -fsanitize=address,undefined -DKUI_NATIVE_SG2=1 -DKUI_NATIVE_PLASMA_E=1 -Iinclude \
  "$H/fit_rows.c" -lz -o "$W/fit_rows"
"$W/fit_rows" $(for d in "${D[@]}"; do echo "$G/$d/1ST_READ.BIN" "$G/$d/IP.BIN"; done) > "$O/fit-rows.txt"
# The reader file K-UI gives each disc, from the disc's own boot sector.
cc -std=c11 -O1 -g -Wall -Wextra -Wno-unused-function -Wno-unused-const-variable -ffunction-sections -Wl,--gc-sections \
  -Iinclude -Isrc -Isrc/dreamcast -Ifatfs/source "$H/trial_row.c" src/core/game_metadata.c src/core/japanese_text.c -lz \
  -o "$W/trial_row"
"$W/trial_row" $(for d in "${D[@]}"; do echo "$G/$d/1ST_READ.BIN" "$G/$d/IP.BIN"; done) > "$O/trial-rows.txt"
# Plasma Sword (E)'s second start on the linked worker, beside the four games that had such a row. The study's
# second_start.py puts the memory row in the program itself and patches an older test; the test of this tree does both.
KUI_HEAP_RESTART_BUILD=$B KUI_PLASMA_E_STARTUP=$G/${D[3]}/1ST_READ.BIN \
  KUI_DORAEMON_STARTUP=$G/094-T41802M-BOKU-DORAEMON/1ST_READ.BIN KUI_RAYBLADE_STARTUP=$G/1097-T42201M-RAYBLADE/1ST_READ.BIN \
  KUI_RAYBLADE_TRIAL_STARTUP=$G/1096-6107747-RAYBLADE-TRIAL1/1ST_READ.BIN \
  KUI_SENGOKU_STARTUP=$G/1102-T38805M-SENGOKUTURB-FID/1ST_READ.BIN \
  python3 tests/test_native_heap_start.py -v 2>&1 | sed -E 's/^(Ran .* tests) in .*/\1/' > "$O/second-start.txt"
# The report's four lines on the linked worker: the study's script, then the test of this tree.
python3 -I -B "$H/freeze_rows.py" "$T" "$B" "$NM" > "$O/freeze-rows.txt"
python3 tests/test_toy_freeze_rows.py "$B" $(for d in "${D[@]}"; do echo "$G/$d/1ST_READ.BIN"; done) > "$O/freeze-rows-test.txt"

# K-UI's launch check with the reviewed records, at both of the console's memory limits.
bash "$E/launch_records.sh" "$W" > "$W/rows.inc" 2> "$W/rows.err"
cmp "$W/rows.inc" src/apps/games_native_large_rows.inc
sed -e "s|$G/||" -e "s|$E/||" "$W/rows.err" > "$O/launch-records.txt"
# ../cdda-sg2-round-1/real_route_limit.sh, with the newest discovery file among its sources.
mkdir -p "$W/limit"; cp "$EV/cdda-sg2-round-1/make_limit_route.py" "$W/limit/"
new=src/core/vmu_native_discovery_pd202.c
sed "s|^SRC=\"\$SRC src/core/native_scan_index.c|SRC=\"\$SRC $new src/core/native_scan_index.c|" \
  "$EV/cdda-sg2-round-1/real_route_limit.sh" > "$W/limit/real_route_limit.sh"
grep -q "SRC $new" "$W/limit/real_route_limit.sh"
for limit in 7704576 4730880; do
  REPO_TREE=$T KUI_MASK=0x37ff BOOT_LIMIT=$limit bash "$W/limit/real_route_limit.sh" "$T" "$W/kui-n.log" "$M" \
    "$W/m-$limit.jsonl" 1230 1231 891 890
done
python3 -I -B - "$W/m-7704576.jsonl" "$W/m-4730880.jsonl" > "$O/launch-answers.txt" <<'P'
import json, sys
print("K-UI's launch check on reader m, first and repeat launch; free memory for one block, in bytes, first")
for path in sys.argv[1:]:
    for line in open(path):
        r = json.loads(line)
        print(path.rsplit('-', 1)[1].split('.')[0], r['id'], 'first', r['first']['result'], 'repeat', r['repeat']['result'],
              '| ' + ' | '.join(r['first']['native']))
P

# 7. K-UI's own track mapper, on a card image laid out as Plasma Sword (US) lies on the owner's card.
# (../cdda-yamazaki-build/map_wire.sh, the map page of 224 slots, is run by itself: README.)
mkdir -p "$W/map"; sed 's/#define FF_USE_MKFS 0/#define FF_USE_MKFS 1/' fatfs/source/ffconf.h > "$W/map/ffconf.h"
sed 's/^int main(/__attribute__((unused)) static int capacity_fixture_main(/' tests/test_native_track_capacity.c \
  > "$W/map/capacity-helpers.inc"
F=fatfs/source; cc -std=c11 -O1 -g -Wall -Wextra -Werror -ffunction-sections -fdata-sections -Wl,--gc-sections \
  -fsanitize=undefined -fno-sanitize-recover=all -Iinclude -Isrc/dreamcast -Itests -Isrc -I"$W/map" -I"$F" \
  -include "$W/map/ffconf.h" -DTEST_GUI=1 -DKUI_RETAIL_MANIFEST_CAPACITY=1 -DKUI_RETAIL_EXTENDED_MAP=1 -DKUI_GUI_LONG_MAP=1 \
  "$H/map_slots.c" src/core/retail_image.c src/core/destination.c $F/ff.c $F/ffunicode.c -o "$W/map/map_slots"
"$W/map/map_slots" "$W/map/card.img" > "$O/map-slots.txt"; rm -f "$W/map/card.img"

for f in fit-rows trial-rows freeze-rows launch-records launch-answers map-slots; do
  if cmp -s "$O/$f.txt" "$H/$f.txt"; then echo "same as the study's  $f.txt"
  else echo "differs from the study's  $f.txt:"; diff "$H/$f.txt" "$O/$f.txt" | sed 's/^/    /' || true; fi
done
