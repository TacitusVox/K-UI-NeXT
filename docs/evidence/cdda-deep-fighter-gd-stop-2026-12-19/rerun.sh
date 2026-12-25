#!/bin/sh
# SPDX-License-Identifier: GPL-3.0-only
# Deep Fighter GD STOP study, 20 December 2026 (CST): reproduce every file
# in outputs/. Host only. The owner's programs and the corpus extractor's
# files are read in place with python3 -I and sh-elf-objdump, never copied;
# outputs hold addresses, offsets, counts, file names and decoded
# instructions without their bytes.
#
# usage: sh rerun.sh <games folder>
#   <games folder>: the corpus folders (226-T17704D-05-DEEP-FIGHTER/...),
#                   checked against the hashes in README.md
set -eu
HERE=$(cd "$(dirname "$0")" && pwd)
REPO=$(cd "$HERE/../../.." && pwd)
G=$1
O="$HERE/outputs"
OBJDUMP="$REPO/.deps/sh-elf/bin/sh-elf-objdump"
mkdir -p "$O"

# 1. The owner's launch records 59-65: reader, module, order.
python3 -I "$HERE/launch_records.py" "$REPO" >"$O/launch-records.txt"

# 2. The delivered fix A resident: the places that show GD STOP.
python3 -I "$HERE/resident_sites.py" "$REPO" >"$O/resident-sites.txt"

# 3. The pages' LBAs on the four pressings; the programs compared.
python3 -I "$HERE/photo_lba_map.py" "$G" >"$O/photo-lba-map.txt"

# 4. The game's read routine that builds the requests.
python3 -I "$HERE/game_read_routine.py" "$G" "$OBJDUMP" >"$O/game-read-routine.txt"

# 5. The on-chip registers the game names that the card bus depends on.
python3 -I "$HERE/game_hw_refs.py" "$G" "$OBJDUMP" >"$O/game-hw-refs.txt"

# 6. The source lines the diagnosis cites.
sh "$HERE/source_refs.sh" "$REPO" >"$O/source-refs.txt"

(cd "$O" && sha256sum game-hw-refs.txt game-read-routine.txt launch-records.txt \
    photo-lba-map.txt resident-sites.txt source-refs.txt)
