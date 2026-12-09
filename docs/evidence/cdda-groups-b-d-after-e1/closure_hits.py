#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""B/D after E1 study: where the compact loader's closure (exec_compact_no_external_interiors, family 8's check)
finds an outside reference into the loader body. Prints the referencing offset, its kind and target offset only
(no bytes). usage: python3 -I closure_hits.py FILE LOAD_HEX LOADER_OFFSET"""
import sys
path, load, ex = sys.argv[1], int(sys.argv[2], 16), int(sys.argv[3])
p = open(path, 'rb').read()
def u16(a): return p[a] | p[a+1] << 8
def u32(a): return u16(a) | u16(a+2) << 16
def phys(v): return v & 0x1fffffff
def direct(v): return (v & 0xe0000000) in (0x80000000, 0xa0000000) or (v & 0xe0000000) == 0
first = phys(load) + ex; last = first + 0x78
hits = []
for at in range(0, len(p) - 1, 2):
    if ex <= at < ex + 0x78: continue
    op = u16(at); disp = None
    if (op & 0xf000) in (0xa000, 0xb000): disp = ((op & 4095) ^ 2048) - 2048
    elif (op & 0xff00) in (0x8900, 0x8b00, 0x8d00, 0x8f00): disp = ((op & 255) ^ 128) - 128
    if disp is not None:
        t = phys(load + at + 4 + 2 * disp)
        if first < t < last and t != first + 76: hits.append((at, 'branch %04x' % (op & 0xff00 if op & 0xf000 == 0x8000 else op & 0xf000), t - first))
    if not ((load + at) & 3) and at + 4 <= len(p):
        v = u32(at); t = phys(v)
        if (v >> 29) in (4, 5) and first < t < last and t != first + 76: hits.append((at, 'word', t - first))
    if (op & 0xf000) == 0xd000 or (op & 0xff00) == 0xc700:
        t = ((phys(load) + at + 4) & ~3) + 4 * (op & 255)
        if first <= t < last: hits.append((at, 'pc-read32/mova', t - first))
    elif (op & 0xf000) == 0x9000:
        t = phys(load) + at + 4 + 2 * (op & 255)
        if first <= t < last: hits.append((at, 'pc-read16', t - first))
for h in hits: print('at %d (%+d from loader) %s -> loader+%d' % (h[0], h[0] - ex, h[1], h[2]))
print('%d hits' % len(hits))
