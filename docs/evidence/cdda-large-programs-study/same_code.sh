#!/bin/bash
# SPDX-License-Identifier: GPL-3.0-only
# same_code.py and same_routines.py for the routines the reader hooks or follows in the four programs. Three minutes.
# usage: B2_CORPUS=... same_code.sh
cd "$(dirname "$0")"
# heap initializer, allocate (up to its literals), release, controller submit, the start-up call,
# then the disc library's six entries; the last two of 582 are the CD music's play and stop
python3 -I same_code.py 581 424 8c096da0:0xae 8c096e4e:0x90 8c096f00:0x80 8c0b5c1c:0x60 8c050220:0x14 \
  8c095dbc:0x20 8c095d8c:0x20 8c095dec:0x20 8c095c34:0x20 8c095cd6:0x40 8c095684:0x40
python3 -I same_code.py 582 424
python3 -I same_code.py 582 581 8c096ea0:0xae 8c096f4e:0x90 8c097000:0x80 8c0b5d1c:0x60 8c05031c:0x14 \
  8c0481fe:0x3a 8c048238:0x50
python3 -I same_code.py 1098 424 8c0b4c60:0xae 8c0b4d0e:0x90 8c0b4dc0:0x80 8c0e2cfc:0x60 8c01493a:0x14
for p in "581 583" "582 583" "1098 742" "424 742" "662 583"; do python3 -I same_code.py $p; done
echo "== L.O.L.'s heap initializer, release and controller submit in the owner's other programs (same_routines.py)"
for a in 8c072d44:0x60 8c072ef4:0x40 8c0ca840:0x30; do printf '%s  ' "$a"; python3 -I same_routines.py 662 $a | sed -n 1p; done
