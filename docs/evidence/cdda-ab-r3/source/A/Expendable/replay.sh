#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
set -euo pipefail
D=$(dirname "$(realpath "$0")")
S=$(realpath "$1")
L=$(realpath "$2")
PRIVATE=$(realpath "$3")
RECORDS=$(realpath "$4")
export PATH="$S/.deps/sh-elf/bin:$PATH" PYTHONDONTWRITEBYTECODE=1
W=$(mktemp -d)
trap 'rm -rf -- "$W"' EXIT
cd "$W"
ln -s "$RECORDS" records
for k in 424 742; do
    for suffix in .bin .ip -info.json -MANATEE.DRV; do
        ln -s "$PRIVATE/$k$suffix" "$k$suffix"
    done
done
python3 -Bu "$D/linked.py" "$L" "$S/docs/evidence/cdda-f1-study-2026-12-11/emu.c" 424 742
python3 -Bu "$D/driver.py" "$S" 424-MANATEE.DRV 742-MANATEE.DRV
python3 -B "$S/tests/test_toy_cdda_stack_bound.py" "$L" --player "$L/native-worker.elf" "$L/native" _kui_toy_cdda_player_visit
python3 -B "$S/tests/test_toy_cdda_card_linked.py" "$L/native-worker.elf" "$L/native" "$L/native-ra-aux.elf"
python3 -B "$S/tests/test_toy_cdda_output_linked.py" "$L/native-worker.elf"
