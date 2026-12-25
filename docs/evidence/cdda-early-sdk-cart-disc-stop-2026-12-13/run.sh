#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# Regenerates this folder's outputs. Game files are read only by the scripts
# here, with python3 -I or the cross disassembler, never from their folders.
# usage: run.sh <games folder> <build/cart-new of source 8f3c7cac> <repo>
#   games folder: holds 455-MK-51007-CART-RACING, 1280-HDR-0013-SUPER-SPEED-RACING
#   and 1444-T8111N-WETRIXPLUS, each with its 1ST_READ.BIN
G=${1:?}; B=${2:?}; R=${3:?}; H=$(cd "$(dirname "$0")" && pwd)
CART=$G/455-MK-51007-CART-RACING/1ST_READ.BIN
# Registers the reader's card bus depends on, named by each program. The TMU and
# DMAC channel 2 load lines are left out; their counts stay in each summary.
for d in 455-MK-51007-CART-RACING 1280-HDR-0013-SUPER-SPEED-RACING 1444-T8111N-WETRIXPLUS; do
  python3 -I "$H/hw_refs.py" "$G/$d/1ST_READ.BIN" "$d"
done | grep -v -E '\((TMU|DMAC ch2)\)' > "$H/hw_refs.txt"
# Indexed driver-table calls (slots 16 to 19 cannot be found by the earlier
# ops_calls.py), kept to the disc library's range 8C08E000-8C091400.
python3 -I "$H/indexed_slots.py" "$CART" 16 17 18 19 | python3 -I -c '
import sys
for l in sys.stdin:
    a = int(l.split("index at ")[1][:8], 16)
    if 0x8C08E000 <= a < 0x8C091400:
        print(l.rstrip() + ("   <- false match: r3 is reloaded before the jsr" if a == 0x8C08EBA0 else ""))
' > "$H/slots.txt"
bash "$H/quotes.sh" "$B" "$CART" > "$H/quotes.txt"
python3 -I "$H/module_parts.py" "$B" "$R/docs/evidence/cdda-early-sdk-cart-round/retail-native-cdda-8f3c7caca525.kui" \
  "$R/docs/evidence/cdda-early-sdk-round-1/retail-native-cdda-2e92c839c1aa.kui" 8f3c7caca525 2e92c839c1aa > "$H/module_parts.txt"
bash "$H/room.sh" "$B" "$R" > "$H/room.txt"
