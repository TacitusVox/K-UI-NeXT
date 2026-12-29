# SPDX-License-Identifier: GPL-3.0-only
"""Every pc-relative long load in a program's code whose value is an address in sound memory (00800000-009FFFFF,
in any of its mirrors 008, 808, A08), with the routine that holds it. A game that has the disc loaded straight into
sound memory needs such an address, or one its sound library hands out. Prints addresses only.
usage: B2_CORPUS=... python3 -I sound_memory_words.py ID [ID...]"""
import glob, os, struct, sys
B = 0x8c010000
for i in sys.argv[1:]:
    d = glob.glob('%s/games/%s-*' % (os.environ['B2_CORPUS'], i))[0]
    ip = open(d + '/IP.BIN', 'rb').read()
    b = open('%s/%s' % (d, ip[0x60:0x70].decode('latin1').strip()), 'rb').read()
    out = {}
    for o in range(0, min(len(b), 0x120000) - 1, 2):
        op = struct.unpack_from('<H', b, o)[0]
        if op >> 12 != 0xd: continue
        a = ((B + o + 4) & ~3) + 4 * (op & 255)
        if a - B + 4 > len(b): continue
        v = struct.unpack_from('<I', b, a - B)[0]
        if v >> 29 in (0, 4, 5) and 0x00800000 <= (v & 0x1fffffff) < 0x00a00000:
            out.setdefault(v, []).append(B + o)
    print('== %s' % os.path.basename(d))
    for v in sorted(out): print('  %08X loaded at %s' % (v, ' '.join('%08X' % x for x in out[v][:12])))
