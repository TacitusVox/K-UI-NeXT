#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# Fix S2, check 6 (docs/cdda-s2-prefix-sha-spec.md 8): K-UI's room under round 3's section 0 rule, by the S2 spec's
# room.py. The base is the merged base's own K-UI (50a471027a98, built at 50a47102 by build_distribution_gui.sh
# --candidate), which already crosses 8C21E000 (Main 12bda8fa's +544 code bytes); S2 must stay below 8C220000 with no
# second 8 KiB step: runtime.kui's growth is the read-only and data growth alone.
# usage: room.sh BASE.elf BASE.kui S2.elf S2.kui [NAME=ELF,KUI ...]
H=$(cd "$(dirname "$0")" && pwd)
python3 -I $H/../cdda-s2-prefix-sha-spec/room.py /home/user/K-UI-NeXT/.deps/sh-elf/bin/sh-elf-readelf \
    base-50a471027a98=$1,$2 s2=$3,$4 "${@:5}"
echo "24e67e824a4c (recorded, the S2 spec's outputs/room.txt): runtime.kui 3897980 bytes; .text ends 8C21DFC0, 64 below 8C21E000; payload 3897916, memory 8265668"
