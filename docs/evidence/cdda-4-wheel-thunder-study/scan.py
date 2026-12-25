#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""CD music study of cause 2 (4 Wheel Thunder): what each program file is, where its live part ends, and what names the RAM
around the game's pool. Reads the two owner's files in place; prints sizes, hashes, counts and addresses only.
Beside each file stand its IP.BIN and startup-info.json.
usage: scan.py 007/4WT.BIN 008/4WT.BIN"""
import hashlib, json, struct, sys, zlib
from pathlib import Path
BASE = 0x8c010000
CUT = 32768
def digest(b): return '%9d bytes  CRC-32 %08X  SHA-256 %s' % (len(b), zlib.crc32(b), hashlib.sha256(b).hexdigest())
for path in sys.argv[1:]:
    b = open(path, 'rb').read(); live, tail = b[:-CUT], b[-CUT:]; end = BASE + len(live)
    ip = tail[:16] == b'SEGA SEGAKATANA '
    boot = Path(path).with_name('IP.BIN').read_bytes()
    print('IP.BIN     ', digest(boot)); print('  product %r, version %r, region %r, boot file %r' % tuple(boot[a:z].decode().strip() for a, z in ((0x40, 0x4a), (0x4a, 0x50), (0x30, 0x38), (0x60, 0x70))))
    print('whole file ', digest(b)); print('live part  ', digest(live)); print('last 32 KiB', digest(tail))
    print('  the last 32 KiB begin with a boot-sector header: %s; product field %r, version %r, boot file %r' % (
        ip, tail[0x40:0x4a].decode().strip(), tail[0x4a:0x50].decode(), tail[0x60:0x70].decode().strip()))
    pool, top = end + 0x20020, 0x8cfe7960
    lit = {}
    for o in range(0, len(live) - 1, 2):          # words that a PC-relative load reads
        w = live[o] | live[o + 1] << 8
        if w >> 12 == 13:
            t = ((BASE + o + 4) & ~3) + 4 * (w & 255)
            if t - BASE + 4 <= len(live): lit.setdefault(t, []).append(BASE + o)
    def names(lo, hi):
        out = []
        for o in range(0, len(live) - 3, 4):
            v = struct.unpack_from('<I', live, o)[0]
            a = (v & 0x1fffffff) | 0x80000000
            if v >> 29 in (0, 4, 5) and lo <= a < hi and v >> 24 & 0x1f == 0xc: out.append((BASE + o, v, len(lit.get(BASE + o, []))))
        return out
    print('  words naming the end %08X:' % end, ['%08X' % a for a, v, n in names(end, end + 1)])
    for what, lo, hi in (('the cut boot image', end + 1, end + CUT), ('the rest of the gap below the pool', end + CUT, pool),
                         ('above the pool, %08X to 8D000000' % top, top, 0x8d000000)):
        r = names(lo, hi)
        print('  words naming %s: %d%s' % (what, len(r), ''.join(' %08X=%08X(loads %d)' % x for x in r[:12])))
