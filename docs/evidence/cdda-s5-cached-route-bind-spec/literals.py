#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""S5 spec (prototype): every 4-aligned word of the linked stage image (stage.bin at 8CE00000) equal to the
address of the named symbols, with the function that holds it. usage: literals.py STAGE_ELF STAGE_BIN NAME ..."""
import struct, subprocess, sys
elf, binf = sys.argv[1:3]; data = open(binf, 'rb').read(); base = 0x8ce00000
syms = []
for l in subprocess.run(['sh-elf-nm', '-S', elf], capture_output=True, text=True).stdout.splitlines():
    p = l.split()
    if len(p) == 4 and p[2] in 'tT': syms.append((int(p[0], 16), int(p[1], 16), p[3]))
addr = {s[2]: s[0] for s in syms}
def owner(a):
    for s, n, name in syms:
        if s <= a < s + n: return name
    return '?'
for name in sys.argv[3:]:
    a = addr[name]; hits = [base + i for i in range(0, len(data) - 3, 4) if struct.unpack_from('<I', data, i)[0] == a]
    print('%s %08x: %s' % (name, a, ', '.join('%08x in %s' % (h, owner(h)) for h in hits) or 'no literal'))
