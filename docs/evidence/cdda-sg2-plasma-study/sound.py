# SPDX-License-Identifier: GPL-3.0-only
# usage: python3 -I -B sound.py PROGRAM DRIVER
# The sound side, read in place: the program's sound library text, any
# 0/64/0 split call of the later library (mov #64,r5 and mov #0,r6, then a
# jsr; docs/cdda-stream-ports-study.md), and the driver file's size and
# SHA-256. Prints text, addresses and counts only.
import hashlib, re, sys
p = open(sys.argv[1], 'rb').read()
d = open(sys.argv[2], 'rb').read()
for m in re.finditer(rb'sd (for DC )?Ver [0-9.]+ Build:[A-Za-z]{3} [0-9 ]{2} [0-9]{4} [0-9:]{8}', p):
    print('sound library text at %08x: %s' % (0x8c010000 + m.start(), m.group().decode()))
def hw(o):
    return p[o] | p[o + 1] << 8
n = 0
for o in range(0, len(p) - 16, 2):
    if hw(o) != 0xe540:
        continue
    for k in range(2, 8, 2):
        if hw(o + k) == 0xe600:
            if any((hw(o + j) & 0xf0ff) == 0x400b for j in range(2, 10, 2)):
                print('split call form at %08x' % (0x8c010000 + o))
                n += 1
            break
print('0/64/0 split call forms: %d' % n)
print('driver: %d bytes, SHA-256 %s' % (len(d), hashlib.sha256(d).hexdigest()))
