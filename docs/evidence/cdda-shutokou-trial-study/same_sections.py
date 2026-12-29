# SPDX-License-Identifier: GPL-3.0-only
"""Compares the sections of two SH objects that are loaded (names, sizes and hashes; nothing else of them is shown).
usage: same_sections.py ONE.o OTHER.o"""
import hashlib
import struct
import sys


def loaded(path):
    b = open(path, "rb").read()
    table, = struct.unpack_from("<I", b, 32)
    count, names = struct.unpack_from("<HH", b, 48)
    s = [struct.unpack_from("<10I", b, table + 40 * i) for i in range(count)]
    text = b[s[names][4]:s[names][4] + s[names][5]]
    out = {}
    for h in s:
        if h[2] & 2:        # SHF_ALLOC
            name = text[h[0]:text.index(b"\0", h[0])].decode()
            out.setdefault(name, []).append((h[5], "zeros" if h[1] == 8 else hashlib.sha256(b[h[4]:h[4] + h[5]]).hexdigest()))
    return out


a, b = loaded(sys.argv[1]), loaded(sys.argv[2])
moved = [k for k in sorted(set(a) | set(b)) if a.get(k) != b.get(k)]
short = [p.rsplit("/", 1)[-1] for p in sys.argv[1:3]]
size = lambda d, k: sum(n for n, _ in d.get(k, []))
print("%s and %s: %d and %d loaded sections, %d differ%s" % (short[0], short[1], len(a), len(b), len(moved),
      ": " + ", ".join("%s %d -> %d bytes" % (k, size(a, k), size(b, k)) for k in moved[:8]) if moved else ""))
