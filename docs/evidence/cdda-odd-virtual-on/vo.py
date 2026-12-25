# SPDX-License-Identifier: GPL-3.0-only
"""The two Virtual-On programs, read in place from the owner's corpus (B2_CORPUS)."""
import os, struct, sys
sys.dont_write_bytecode = True
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, '..', 'cdda-b2-study-2026-12-05'))
import corpus  # noqa: E402
B = 0x8C010000
_C = corpus.load()
class P:
    def __init__(s, n):
        s.path = [_C[i]['path'] for i in _C if i.split('-')[0] == str(n)][0]
        s.b = open(s.path, 'rb').read(); s.E = B + len(s.b)
    def w(s, a): return struct.unpack_from('<H', s.b, a - B)[0]
    def l(s, a): return struct.unpack_from('<I', s.b, a - B)[0]
def branch(o, a):
    k = o >> 12
    if k in (10, 11):
        d = o & 0xFFF; d -= 0x1000 if d & 0x800 else 0
        return a + 4 + 2 * d
    if o >> 8 in (0x89, 0x8B, 0x8D, 0x8F):
        d = o & 255; d -= 256 if d & 128 else 0
        return a + 4 + 2 * d
def load(o, a):
    """(kind, address, width) of a PC-relative load"""
    k = o >> 12
    if k == 0xD: return 'MOV.L', ((a + 4) & ~3) + 4 * (o & 255), 4
    if k == 9: return 'MOV.W', a + 4 + 2 * (o & 255), 2
    if o >> 8 == 0xC7: return 'MOVA', ((a + 4) & ~3) + 4 * (o & 255), 4
