# SPDX-License-Identifier: GPL-3.0-only
# F-1 later kinds round 1b study: words of a start-up model RAM dump (16 MiB from 0C000000), by address (any
# alias). Prints addresses and values only.  usage: python3 -I dumpwords.py DUMP ADDR[:WIDTH]...
import sys
d = open(sys.argv[1], 'rb').read(); assert len(d) == 0x1000000
for a in sys.argv[2:]:
    addr, _, w = a.partition(':'); addr = int(addr, 16); w = int(w or '4')
    o = (addr & 0x1fffffff) - 0x0c000000
    print('%08x:%d %0*x' % (addr, w, 2 * w, int.from_bytes(d[o:o + w], 'little')))
