# SPDX-License-Identifier: GPL-3.0-only
# The SDK libraries a program was linked with, by their own version text:
# the controller (pd), the interrupt table (syInt), the allocator
# (syMalloc), the sound library (sd), the graphics libraries (KAMUI, Ninja).
# Prints each library's address and version text only.
# usage: python3 -I -B libs.py PROGRAM
import re, sys

NAMES = (b'pd', b'syInt', b'syMalloc', b'sd', b'KAMUI', b'Ninja')
data = open(sys.argv[1], 'rb').read()
seen = {}
for m in re.finditer(rb'([A-Za-z]+) Ver [0-9][0-9.a-z]* Build:[A-Za-z]{3} [ 0-9]{2} [0-9]{4} [0-9:]{8}', data):
    if m.group(1) in NAMES and m.group(1) not in seen:
        seen[m.group(1)] = (0x8c010000 + m.start(), m.group().decode())
for n in NAMES:
    print('%-8s %s' % (n.decode(), ('%08x %s' % seen[n]) if n in seen else 'not found'))
