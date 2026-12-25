# SPDX-License-Identifier: GPL-3.0-only
"""match.py: find 868's model addresses in 869 and 870 by their instruction bytes.

usage: python3 -I match.py <games> <868 folder> <other folder> ADDR[,ADDR...]
For each 868 address, take the 16 bytes there (8 instructions) and list where
the same 16 bytes sit in the other program (loaded at 8C010000). Prints
addresses only, never bytes.
"""
import os, sys
LOAD = 0x8C010000
g, a, b = sys.argv[1], sys.argv[2], sys.argv[3]
pa = open(os.path.join(g, a, '1ST_READ.BIN'), 'rb').read()
pb = open(os.path.join(g, b, '1ST_READ.BIN'), 'rb').read()
for s in sys.argv[4].split(','):
    x = int(s, 16)
    w = pa[x - LOAD:x - LOAD + 16]
    hits, i = [], pb.find(w)
    while i >= 0:
        if i % 2 == 0:
            hits.append('%08x' % (LOAD + i))
        i = pb.find(w, i + 1)
    print(b, s, ' '.join(hits) if hits else 'none')
