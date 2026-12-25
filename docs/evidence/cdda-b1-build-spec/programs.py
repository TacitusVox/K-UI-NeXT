#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""The six programs of round B1, read in place from the owner's corpus (B2_CORPUS). Addresses, sizes, hashes and header
strings only.
usage: programs.py paths              ID<TAB>PATH lines for b1_records
       programs.py facts              size, CRC-32, SHA-256, file end, the hook's literal, product/version/region
       programs.py callers ID ADDR..  every BSR/BRA/JSR/JMP that reaches ADDR
       programs.py refs ID ADDR..     every 32-bit word equal to ADDR, and what loads it"""
import hashlib, json, os, struct, sys, zlib
sys.dont_write_bytecode = True
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, '..', 'cdda-b2-study-2026-12-05'))
import corpus  # noqa: E402
B = 0x8C010000
SLOT = {'1147': 0x8C010384, '1322': 0x8C010384, '1324': 0x8C010384, '1358': 0x8C0BD448, '1359': 0x8C0BC984, '449': 0x8C010E88}
C = corpus.load()
G = {g['id']: g for g in json.load(open(os.path.join(HERE, '..', 'cd-audio-corpus-2026-11-20', 'games.json')))}
def find(n):
    return [c for c in C.values() if c['id'].split('-')[0] == n][0]
def main(a):
    if a[0] == 'paths':
        for n in SLOT: print(find(n)['id'] + '\t' + find(n)['path'])
    elif a[0] == 'facts':
        for n, s in SLOT.items():
            c = find(n); b = open(c['path'], 'rb').read(); g = G[c['id']]
            print('%s | product "%s" version "%s" region "%s" | %d bytes | CRC-32 %08X | file end %08X | [%08X]=%08X\n    SHA-256 %s' % (
                c['id'], g['product'], g['version'], g['region'], len(b), zlib.crc32(b), B + len(b), s,
                struct.unpack_from('<I', b, s - B)[0], hashlib.sha256(b).hexdigest()))
    else:
        b = open(find(a[1])['path'], 'rb').read(); end = B + (len(b) & ~3)
        w = lambda x: struct.unpack_from('<H', b, x - B)[0]
        l = lambda x: struct.unpack_from('<I', b, x - B)[0]
        for t in (int(x, 16) for x in a[2:]):
            print('== %s %08X' % (a[1], t))
            for x in range(B, end - 2, 2):
                o = w(x)
                if (o & 0xE000) == 0xA000:
                    d = o & 0xFFF; d -= 0x1000 if d & 0x800 else 0
                    if x + 4 + 2 * d == t: print('  %s at %08X' % ('bsr' if o & 0x1000 else 'bra', x))
                if (o & 0xF000) != 0xD000: continue
                q = (x & ~3) + 4 + 4 * (o & 255)
                if q + 4 > end or (l(q) & 0x1FFFFFFF) != (t & 0x1FFFFFFF): continue
                r = (o >> 8) & 15; use = None
                for k in range(x + 2, min(x + 82, end - 2), 2):
                    if w(k) in (0x400B | r << 8, 0x402B | r << 8): use = '%s at %08X' % ('jmp' if w(k) & 0x20 else 'jsr', k); break
                    if (w(k) & 0xFF00) == (0xD000 | r << 8) or w(k) == 0x000B: break
                print('  literal %08X loaded at %08X, %s' % (q, x, use or 'no call found within 40 instructions'))
main(sys.argv[1:])
