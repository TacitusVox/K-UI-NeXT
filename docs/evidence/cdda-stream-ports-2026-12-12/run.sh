#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# Make every output of this folder again.
#
#   sh docs/evidence/cdda-stream-ports-2026-12-12/run.sh GAMES_DIR [OUT_DIR]
#
# Run it from the repository root. GAMES_DIR is the `games` folder of the
# CD-audio bundle of 20 November 2026 (the owner's discs' boot files and
# sound drivers; read, never copied). OUT_DIR defaults to this folder.
# Python reads the game files with -I and writes no bytecode (-B). Needs
# the packages unicorn and capstone for driver_split.py, and a C compiler
# (cc) for sites.c, which is built in a temporary folder from this
# repository's own discovery sources. About four minutes.
set -eu
games=$1
here=$(dirname "$0")
out=${2:-$here}
repo=$(pwd)
boot() {
    for id in "$@"; do
        ls "$games"/"$id"-*/1ST_READ.BIN
    done
}
seven=$(boot 063 066 067 095 160 161 607)
eight=$(boot 063 066 067 095 160 161 606 607)
run() {
    name=$1
    shift
    python3 -I -B "$@" > "$out/$name" 2>&1 || { echo "$name: FAILED"; exit 1; }
    echo "$name: $(tail -n 1 "$out/$name")"
}
run inputs.txt "$here/inventory.py" "$games" docs/evidence/cd-audio-corpus-2026-11-20/games.json
run site-words.txt "$here/site_words.py" $seven
run library-run.txt "$here/library_run.py" "$repo" $seven
run driver-split.txt "$here/driver_split.py" "$repo" "$(ls "$games"/067-*/MANATEE.DRV)"
run driver-places.txt "$here/driver_places.py" "$(ls "$games"/067-*/MANATEE.DRV)"
run packing.txt "$here/packing.py" $seven
run zero-data.txt "$here/zero_data.py" $seven
run port-sweep.txt "$here/port_sweep.py" $eight
run port-bounds.txt "$here/port_bounds.py" $eight
run start-order.txt "$here/start_order.py" $eight
run field-stores.txt "$here/field_stores.py" "$(boot 095)" 59
run port-kinds.txt "$here/port_kinds.py" $eight
run error-report.txt "$here/error_report.py" $seven
run pool-order.txt "$here/pool_order.py" "$(ls "$games"/606-*/MANATEE.DRV)" "$(boot 606)"
tmp=$(mktemp -d)
cc -std=c11 -O2 -Wall -Wextra -Werror -DKUI_NATIVE_EXIT_RULE_FORMS=1 -DKUI_NATIVE_EXIT_RULES=1 \
    -I include "$here/sites.c" src/core/vmu_native_program.c src/core/vmu_native_discovery.c \
    src/core/vmu_native_layout.c src/core/vmu_native_runtime.c src/core/vmu_native_heap.c \
    src/core/vmu_native_exit.c src/core/vmu_native_patch.c src/core/hash.c src/core/data.c \
    -o "$tmp/sites"
run sites.txt "$here/sites_run.py" "$tmp/sites" $seven
rm -rf "$tmp"
