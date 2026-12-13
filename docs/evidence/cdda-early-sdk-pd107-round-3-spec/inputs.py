#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""inputs.py: sizes, CRC-32 and SHA-256 of the five programs' IP.BIN and 1ST_READ.BIN, read in place,
and the product number, version, date and title from IP.BIN's header (text fields only).

usage: python3 -I inputs.py <games>
The CRC-32 of 1ST_READ.BIN is the program's CRC-32 as KUI/SURVEY/STREAM.TXT names it."""
import hashlib, os, sys, zlib

FIVE = ['583-T15001M-INCOMING', '940-6107109-PUYO4', '941-HDR-0014-PUYOPUYO4',
        '1107-T38802M-SEVENTH-CROSS', '1315-T20801M-TETRIS-4D']
games = sys.argv[1]
for d in FIVE:
    ip = open(os.path.join(games, d, 'IP.BIN'), 'rb').read()
    text = lambda at, n: ip[at:at + n].decode('ascii', 'replace').strip()
    print('%s  %s %s %s "%s"' % (d, text(0x40, 10), text(0x4a, 6), text(0x50, 8), text(0x80, 128)))
    for name in ('IP.BIN', '1ST_READ.BIN'):
        b = open(os.path.join(games, d, name), 'rb').read()
        print('  %-12s %9d bytes  CRC-32 %08X  SHA-256 %s' % (name, len(b), zlib.crc32(b) & 0xffffffff,
                                                            hashlib.sha256(b).hexdigest()))
