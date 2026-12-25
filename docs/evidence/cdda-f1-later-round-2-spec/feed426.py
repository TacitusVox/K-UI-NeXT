# SPDX-License-Identifier: GPL-3.0-only
"""F-1 later kinds, round 2 spec: the owner's programs, read in place, onto standard output for the 426 harness
(make_route426r2.py): for each path on standard input, in order, a 4-byte little-endian length and then the file's
bytes. Run with python3 -I from outside the corpus folder; it writes nothing else.
usage: python3 -I feed426.py < paths | route426r2 MODULE"""
import struct, sys
out = sys.stdout.buffer
for line in sys.stdin:
    path = line.rstrip('\n')
    if not path: continue
    b = open(path, 'rb').read()
    out.write(struct.pack('<I', len(b))); out.write(b)
out.flush()
