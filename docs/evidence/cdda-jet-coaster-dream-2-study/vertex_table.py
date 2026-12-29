#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""How far into its 3D vertex table Jet Coaster Dream 2's library can reach.

usage: B2_CORPUS=<bundle> python3 vertex_table.py [-v] [--any-slot] [--maybe]

Runs ../cdda-odd-yamazaki/work_area.py unchanged but for this program's places: the program, the word that holds
the table's address (8C483498, written once, by 8C1A9198), the range of the library's code, the two tables of
polygon routines, the table of vertex routines and the fields of the library's own record (8C478F8C). That
script's own text says what it does and what it does not follow. The last lines add the longest vertex list the
library's model format can hold. Prints addresses and offsets only; the program is read in place.
"""
import contextlib
import io
import os
import re
import struct

H = os.path.dirname(os.path.abspath(__file__))
P = os.path.join(H, '..', 'cdda-odd-yamazaki', 'work_area.py')
s = open(P).read()
for old, new, n in (
        ("== '473'", "== '607'", 1),
        ("'8C2B4E8C'), 16)", "'8C483498'), 16)", 1),
        ("LO, HI = 0x8C074000, 0x8C0D3000", "LO, HI = 0x8C1A0000, 0x8C200000", 1),
        ("range(0x8C0DBD84, 0x8C0DDE00, 4)", "range(0x8C219ED8, 0x8C21BED8, 4)", 1),
        ("8C0DBD84..8C0DDE00", "8C219ED8..8C21BED8", 1),
        ("REC = 0x8C2B598C", "REC = 0x8C478F8C", 1),
        ("word(0x8C0DBCEC + 8 * i)", "word(0x8C219E8C + 4 * i)", 1),
        ("table 8C0DBCEC", "table 8C219E8C", 1),
        ("REC + 28: ('b', 0, 0), REC + 32: ('b', 0, 0), REC + 20: I(0, 32767)",
         "REC + 8: ('b', 0, 0), REC + 12: ('b', 0, 0), REC: I(0, 32767)", 1)):
    assert s.count(old) == n, old
    s = s.replace(old, new)
out = io.StringIO()
with contextlib.redirect_stdout(out):
    exec(compile(s, P, 'exec'), {'__name__': '__main__', '__file__': P})
print(out.getvalue(), end='')

# The walker 8C1B1060: a list's header is four halfwords (type, size in words of 4 bytes counting the last two
# halfwords, first entry, count); it steps to the next list by the size. So a list holds at most 65,534 words.
G = os.environ['B2_CORPUS'] + '/games/607-T41201M-JETCOASTER-DREAM2/1ST_READ.BIN'
b = open(G, 'rb').read()
half = lambda a: struct.unpack_from('<H', b, a - 0x8C010000)[0]
size = {}
for at, first, last in re.findall(r'^  (\w{8}): loop (\w{8})\.\.(\w{8})', out.getvalue(), re.M):
    n, wide = 0, 4  # bytes read through r3 in one pass; fschg (F3FD) makes a float load 8 bytes
    for a in range(int(first, 16), int(last, 16) + 4, 2):
        w = half(a)
        if w == 0xF3FD:
            wide = 12 - wide
        elif w & 0xF0FF == 0xF039:
            n += wide
        elif w >> 12 == 6 and w >> 4 & 15 == 3 and w & 15 in (4, 5, 6):
            n += 1 << ((w & 15) - 4)
    size[at] = n
small = min(size.values())
count = 65534 * 4 // small
print('\nsource bytes a vertex, by routine:', ' '.join('%s:%d' % x for x in sorted(size.items())))
print('longest list: %d vertices of %d bytes; from entry 32767 it ends before entry %d' % (count, small, 32767 + count))
for t in (0x3A9800, 0x359800):
    print('a table of %X bytes holds %d entries of 64 bytes' % (t, t // 64))
