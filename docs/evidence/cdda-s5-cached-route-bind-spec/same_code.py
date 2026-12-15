#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""S5 spec (prototype): the linked search code is S1's. For each named function, its bytes in the S1 build
and the S5 build, compared word by word. A differing word is accepted only when it is a stage address that
moved with the link: the old word, carried by the nearest symbol at or below it that both builds name once,
lands exactly on the new word. usage: same_code.py OLD_ELF OLD_BIN NEW_ELF NEW_BIN NAME ..."""
import bisect, collections, struct, subprocess, sys
def syms(elf):
    out = collections.defaultdict(list)
    for l in subprocess.run(['sh-elf-nm', '-S', elf], capture_output=True, text=True).stdout.splitlines():
        p = l.split()
        if len(p) in (3, 4): out[p[-1]].append((int(p[0], 16), int(p[1], 16) if len(p) == 4 else 0))
    return out
oe, ob, ne, nb = sys.argv[1:5]; base = 0x8ce00000
os_, ns_ = syms(oe), syms(ne); od, nd = open(ob, 'rb').read(), open(nb, 'rb').read()
pairs = sorted((os_[k][0][0], ns_[k][0][0]) for k in os_ if len(os_[k]) == 1 and len(ns_.get(k, [])) == 1
               and 0x8ce00000 <= os_[k][0][0] < 0x8d000000)
keys = [p[0] for p in pairs]
def carried(w):
    i = bisect.bisect_right(keys, w) - 1
    return None if i < 0 else pairs[i][1] + (w - pairs[i][0])
for name in sys.argv[5:]:
    (oa, on), (na, nn) = os_[name][0], ns_[name][0]
    a, b = od[oa - base:oa - base + on], nd[na - base:na - base + nn]
    if on != nn: print('%s: SIZE DIFFERS %d %d' % (name, on, nn)); continue
    moved = other = 0
    for j in range(0, on - 3, 4):
        wa, wb = struct.unpack_from('<I', a, j)[0], struct.unpack_from('<I', b, j)[0]
        if wa == wb: continue
        if 0x8ce00000 <= wa < 0x8d000000 and carried(wa) == wb: moved += 1
        else: other += 1
    print('%s: %d bytes at %08x -> %08x; %s' % (name, on, oa, na, ('SAME CODE, %d relocated words' % moved) if not other else '%d words differ otherwise' % other))
