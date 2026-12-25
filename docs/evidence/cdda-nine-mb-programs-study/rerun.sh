#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# Every check of docs/cdda-nine-mb-programs-study.md again, from a clean export: five trial builds (about 15 seconds
# each), then each script. The outputs land in SCRATCH/out under this folder's names; compare them with diff.
# usage: B2_CORPUS=DIR bash rerun.sh SCRATCH
#   DIR: the folder that holds games/. SCRATCH: an empty folder outside the repository, about 350 MB. A run that was cut
#   off can be started again on the same SCRATCH: builds that finished are kept.
#   The repository needs its .deps toolchain and the commit named in BASE.
set -eo pipefail
BASE=${BASE:-8f2bfe5d}
H=$(cd "$(dirname "$0")" && pwd); R=$(git -C "$H" rev-parse --show-toplevel); EV=$R/docs/evidence
: "${B2_CORPUS:?}"; mkdir -p "${1:?usage: B2_CORPUS=DIR bash rerun.sh SCRATCH}"; W=$(readlink -f "$1"); O=$W/out; T=$W/tree
export B2_CORPUS PYTHONDONTWRITEBYTECODE=1 TMPDIR=$W/tmp; mkdir -p "$O" "$T" "$W/tmp" "$W/b"
G=$B2_CORPUS/games; NM=$R/.deps/sh-elf/bin/sh-elf-nm
D=(1230-6107181-STAR-GLADIATOR-2 1231-T1204M-STAR-GLADIATOR-2 891-T1207N-PLASMA-SWORD 890-T7005D-50-PLASMA-SWORD)

# The programs alone.
python3 -I -B "$H/facts.py" > "$O/facts.txt"
python3 -I -B "$H/places.py" > "$O/places.txt"

# The tree and the trial builds: the everyday recipe, then one switch more in each.
if [ ! -e "$W/b/tree-ready" ]; then
  git -C "$R" archive "$BASE" -- . ':!docs' | tar -x -C "$T"
  git -C "$R" archive "$BASE" -- docs/evidence/cdda-run-fix docs/evidence/cdda-edc-study-2026-12-05/switches.txt \
    docs/evidence/cdda-s3-zero-tail-store-spec/make_fixture.py | tar -x -C "$T"
  ln -sfn "$(readlink -f "$R/.deps")" "$T/.deps"
  patch -s -p1 -d "$T" < "$H/trial.patch"
  # The build asks git for a commit's name; the reader's own label is given below.
  git -C "$T" init -q
  git -C "$T" -c user.name=scratch -c user.email=scratch@localhost commit -q --allow-empty -m "scratch export of $BASE"
  touch "$W/b/tree-ready"
fi
C=$T/docs/evidence/cdda-run-fix; cp "$C/recipes/standard" "$W/b/line"
for step in std t1:TOY_SG2=1 t2:TOY_LONG_MAP=1 t3:TOY_PLASMA_E=1 t4:TOY_FREEZE_ROWS=1; do
  N=${step%%:*}; [ "$N" = std ] || printf '%s' " ${step#*:}" >> "$W/b/line"
  tr -d '\n' < "$W/b/line" > "$C/recipes/$N"
  [ -e "$W/b/$N/retail-toy-test-105.kui" ] || REPO=$T bash "$C/build.sh" "$N" "$W/b/$N" 1897440c59f4 > "$W/b/$N.log" 2>&1 ||
    { tail -5 "$W/b/$N.log"; exit 1; }
done
python3 -I -B "$H/room.py" "$NM" "$EV/cdda-run-fix/retail-native-cdda-1897440c59f4.kui" standard="$W/b/std" \
  "+ TOY_SG2:1=$W/b/t1" "+ TOY_LONG_MAP:1=$W/b/t2" "+ TOY_PLASMA_E:1=$W/b/t3" "+ TOY_FREEZE_ROWS:1=$W/b/t4" > "$O/trial-builds.txt"
M=$W/b/t4/retail-toy-test-105.kui

# The rows on the programs, through the reader's own header.
cc -std=c11 -O1 -g -Wall -Wextra -fsanitize=address,undefined -DKUI_NATIVE_SG2=1 -DKUI_NATIVE_PLASMA_E=1 -I "$T/include" \
  "$H/fit_rows.c" -lz -o "$W/b/fit_rows"
ASAN_OPTIONS=detect_leaks=0 "$W/b/fit_rows" $(for d in "${D[@]}"; do echo "$G/$d/1ST_READ.BIN" "$G/$d/IP.BIN"; done) > "$O/fit-rows.txt"

# The reader file K-UI gives each disc, from the disc's own boot sector.
( cd "$T"; cc -std=c11 -O1 -g -Wall -Wextra -Wno-unused-function -Wno-unused-const-variable -ffunction-sections -Wl,--gc-sections \
  -Iinclude -Isrc -Isrc/dreamcast -Ifatfs/source "$H/trial_row.c" src/core/game_metadata.c src/core/japanese_text.c -lz -o "$W/b/trial_row" )
"$W/b/trial_row" $(for d in "${D[@]}"; do echo "$G/$d/1ST_READ.BIN" "$G/$d/IP.BIN"; done) > "$O/trial-rows.txt"

# K-UI's own track mapper, on a card image laid out as Plasma Sword (US) lies on the owner's card.
mkdir -p "$W/b/map"; sed 's/#define FF_USE_MKFS 0/#define FF_USE_MKFS 1/' "$T/fatfs/source/ffconf.h" > "$W/b/map/ffconf.h"
sed 's/^int main(/__attribute__((unused)) static int capacity_fixture_main(/' "$T/tests/test_native_track_capacity.c" \
  > "$W/b/map/capacity-helpers.inc"
( cd "$T"; F=fatfs/source; cc -std=c11 -O1 -g -Wall -Wextra -Werror -ffunction-sections -fdata-sections -Wl,--gc-sections \
  -fsanitize=undefined -fno-sanitize-recover=all -Iinclude -Isrc/dreamcast -Itests -Isrc -I"$W/b/map" -I"$F" \
  -include "$W/b/map/ffconf.h" -DTEST_GUI=1 -DKUI_RETAIL_MANIFEST_CAPACITY=1 -DKUI_RETAIL_EXTENDED_MAP=1 -DKUI_GUI_LONG_MAP=1 \
  "$H/map_slots.c" src/core/retail_image.c src/core/destination.c $F/ff.c $F/ffunicode.c -o "$W/b/map/map_slots" )
"$W/b/map/map_slots" "$W/b/map/card.img" > "$O/map-slots.txt"; rm -f "$W/b/map/card.img"

# K-UI's compile switches, its four launch records, and its launch answer at both of the console's memory limits.
( cd "$T"; source .deps/kos/environ.sh >/dev/null 2>&1 || true; export PATH=$T/.deps/sh-elf/bin:$PATH
  make -n -B -f Makefile.dc BUILD_ID=000000000000 KUI_AVC_PREVIEWS=0 KUI_SMASH_LAUNCH_TIMING=1 KUI_GITHUB_NIGHTLY=0 \
    KUI_UPDATE_REVIEW_FEED=0 NATIVE_STANDARD_MANIFEST=resources/updater-bindings/vga-standard.h \
    build/dc/src/core/{vmu_native_program,vmu_native_cache_seed,vmu_native_resolution_cache,vmu_native_discovery,vmu_native_layout,vmu_native_heap,vmu_native_exit,vmu_native_patch,native_sdk_sci_family,vmu_native_discovery_pd109,vmu_native_discovery_pd107,native_scan_index,hash,data,vmu_native_stage_placement}.o \
    build/dc/src/apps/games_retail.o ) > "$W/b/kui-n.log"
( cd "$T"; bash tools/native_large_rows.sh "$W/b/kui-n.log" "$M" $(for d in "${D[@]}"; do echo "$G/$d/1ST_READ.BIN"; done) ) \
  > "$W/b/rows.inc" 2> "$W/b/rows.err" || { cat "$W/b/rows.err"; exit 1; }
sed -e "s|$G/||" -e "s|$W/b/t4/||" "$W/b/rows.err" > "$O/launch-records.txt"
cp "$W/b/rows.inc" "$T/src/apps/games_native_large_rows.inc"
for limit in 7704576 4730880; do
  REPO_TREE=$R KUI_MASK=0x37ff BOOT_LIMIT=$limit bash "$EV/cdda-sg2-round-1/real_route_limit.sh" "$T" "$W/b/kui-n.log" "$M" \
    "$W/b/m-$limit.jsonl" 1230 1231 891 890 > "$W/b/m-$limit.log" 2>&1 || { tail -5 "$W/b/m-$limit.log"; exit 1; }
done
python3 -I -B - "$W/b/m-7704576.jsonl" "$W/b/m-4730880.jsonl" > "$O/launch-answers.txt" <<'P'
import json, sys
print("K-UI's launch check on the trial reader (t4), first and repeat launch; free memory for one block, in bytes, first")
for path in sys.argv[1:]:
    for line in open(path):
        r = json.loads(line)
        print(path.rsplit('-', 1)[1].split('.')[0], r['id'], 'first', r['first']['result'], 'repeat', r['repeat']['result'],
              '| ' + ' | '.join(r['first']['native']))
P

# Plasma Sword (E)'s second start, and the freeze rows, on the linked worker.
python3 -I -B "$H/second_start.py" "$T" "$W/b/t4" "$G/${D[3]}/1ST_READ.BIN" 2>&1 | sed -E 's/^(Ran .* tests) in .*/\1/' > "$O/second-start.txt"
python3 -I -B "$H/freeze_rows.py" "$T" "$W/b/t4" "$NM" > "$O/freeze-rows.txt"
for f in "$O"/*; do if cmp -s "$f" "$H/$(basename "$f")"; then echo "same      $(basename "$f")"; else echo "DIFFERENT $(basename "$f")"; fi; done
echo "SCRATCH can be deleted."
