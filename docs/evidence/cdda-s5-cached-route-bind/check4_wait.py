#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Fix S5, check 4's last part (docs/cdda-s5-cached-route-bind-spec.md 7): the wait (_native_sdk_sci_route_wait) word
by word between S1's reader and the new one, by same_code.py's rule (a differing word is a moved stage address when the
nearest symbol at or below the old word that both builds name once carries it exactly onto the new word). Every other
differing word must be the call literal: the finder's address in the old, the finder scope's in the new.
usage: check4_wait.py OLD_ELF OLD_BIN NEW_ELF NEW_BIN   (sh-elf-nm on PATH)"""
import bisect, collections, struct, subprocess, sys
def syms(elf):
    out = collections.defaultdict(list)
    for l in subprocess.run(['sh-elf-nm', '-S', elf], capture_output=True, text=True).stdout.splitlines():
        p = l.split()
        if len(p) in (3, 4): out[p[-1]].append((int(p[0], 16), int(p[1], 16) if len(p) == 4 else 0))
    return out
oe, ob, ne, nb = sys.argv[1:5]; base = 0x8ce00000
os_, ns_ = syms(oe), syms(ne); od, nd = open(ob, 'rb').read(), open(nb, 'rb').read()
pairs = sorted((os_[k][0][0], ns_[k][0][0], k) for k in os_ if len(os_[k]) == 1 and len(ns_.get(k, [])) == 1 and base <= os_[k][0][0] < 0x8d000000)
keys = [p[0] for p in pairs]
def carried(w):
    i = bisect.bisect_right(keys, w) - 1
    return (pairs[i][1] + (w - pairs[i][0]), pairs[i][2])
(at, n), (nat, nn) = os_['_native_sdk_sci_route_wait'][0], ns_['_native_sdk_sci_route_wait'][0]
assert (at, n) == (nat, nn)
find, scope = os_['_kui_native_sdk_sci_family_find'][0][0], ns_['_kui_native_heap_cached_sdk_family'][0][0]
other = []
print('_native_sdk_sci_route_wait, word by word:')
for j in range(0, n - 3, 4):
    x, y = struct.unpack_from('<I', od, at - base + j)[0], struct.unpack_from('<I', nd, at - base + j)[0]
    if x == y: continue
    c, s = carried(x)
    if c == y: print('  %08x: %08x -> %08x  relocated (carried by %s)' % (at + j, x, y, s))
    else:
        other.append((at + j, x, y))
        print('  %08x: %08x -> %08x  %s' % (at + j, x, y, 'the call literal: _kui_native_sdk_sci_family_find (%08x) -> '
              '_kui_native_heap_cached_sdk_family (%08x)' % (find, scope) if (x, y) == (find, scope) else 'OTHER'))
assert len(other) == 1 and other[0][1:] == (find, scope)
print('PASS the wait differs from 84b6a23bde6c only in its call literal, apart from relocated words')
