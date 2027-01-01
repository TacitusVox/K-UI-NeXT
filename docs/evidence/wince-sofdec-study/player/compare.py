# SPDX-License-Identifier: GPL-3.0-only
"""compare.py SURF.EXE WINCE.EXE ARMADA.EXE   how much of the Sofdec player is the same code in the three programs.
Functions come from each program's own table (.pdata). The player is one block in each program; its bounds are below.
Surfer and Tomb Raider: functions are paired in order and compared word by word; only words that are addresses inside both
programs may differ. Surfer and Armada: the older player is compared by its instructions without registers and constants."""
import collections
import difflib
import struct
import sys
from pathlib import Path

SURFER, TOMB, ARMADA = (0x837ec, 0xa88dc), (0xaab00, 0xd68dc), (0xbe000, 0xddfff)     # first and last function, from the base


class Program:
    def __init__(self, path):
        data = Path(path).read_bytes()
        pe, = struct.unpack_from('<I', data, 0x3c)
        assert data[pe:pe + 4] == b'PE\0\0'
        count, = struct.unpack_from('<H', data, pe + 6)
        optional, = struct.unpack_from('<H', data, pe + 20)
        opt = pe + 24
        self.base, = struct.unpack_from('<I', data, opt + 28)
        self.size, = struct.unpack_from('<I', data, opt + 56)
        image = bytearray(self.size)
        for i in range(count):
            virtual, at, raw, where = struct.unpack_from('<IIII', data, opt + optional + 40 * i + 8)
            n = min(raw, virtual) if virtual else raw
            image[at:at + n] = data[where:where + n]
        self.image = bytes(image)
        table, size = struct.unpack_from('<II', data, opt + 96 + 8 * 3)
        self.functions = []
        for at in range(table, table + size // 8 * 8, 8):
            begin, info = struct.unpack_from('<II', self.image, at)
            if begin:
                self.functions.append((begin - self.base, (info >> 8 & 0x3fffff) * (4 if info >> 30 & 1 else 2)))

    def player(self, bounds):
        return [f for f in self.functions if bounds[0] <= f[0] <= bounds[1]]

    def address(self, value):
        return self.base + 0x1000 <= value < self.base + self.size

    def code(self, at, size):
        """instructions without registers, immediates and displacements; words of the literal pools that are addresses count as one"""
        words = struct.unpack_from('<%dH' % (size // 2), self.image, at)
        pool = set()
        for i, w in enumerate(words):
            if w >> 12 == 0xd:
                t = ((at + 2 * i) & ~3) + 4 + (w & 255) * 4
                if at <= t < at + size - 2 and self.address(struct.unpack_from('<I', self.image, t)[0]):
                    pool |= {(t - at) // 2, (t - at) // 2 + 1}
        keep = {0: 0xff, 4: 0xff, 2: 0xf, 3: 0xf, 6: 0xf, 15: 0xf, 8: 0xf00, 12: 0xf00}
        return [-1 if i in pool else (w >> 12) << 12 | w & keep.get(w >> 12, 0) for i, w in enumerate(words)]

    def literal(self, at, size):
        """the words as they are, with the pool's addresses left out: equal means the same code"""
        words = struct.unpack_from('<%dH' % (size // 2), self.image, at)
        return tuple(None if c == -1 else w for c, w in zip(self.code(at, size), words))


def differ(x, y, a, b, size):
    """words that differ and are not addresses in both programs"""
    out = 0
    for o in range(-(a & 2), size, 4):
        u, = struct.unpack_from('<I', x.image, a + o)
        v, = struct.unpack_from('<I', y.image, b + o)
        out += u != v and not (x.address(u) and y.address(v))
    return out


if __name__ == '__main__':
    surfer, tomb, armada = [Program(p) for p in sys.argv[1:4]]
    for name, p in (('Surfer', surfer), ('Tomb Raider', tomb), ('Armada', armada)):
        print('%-12s %d functions in the program' % (name, len(p.functions)))
    s, t = surfer.player(SURFER), tomb.player(TOMB)
    print('\nSurfer and Tomb Raider: %d and %d functions, %d and %d bytes' % (len(s), len(t), sum(n for _, n in s), sum(n for _, n in t)))
    same = []
    other = []
    left_s, left_t = set(s), set(t)
    for i, j, k in difflib.SequenceMatcher(None, [n for _, n in s], [n for _, n in t], autojunk=False).get_matching_blocks():
        for q in range(k):
            (a, size), (b, _) = s[i + q], t[j + q]
            left_s.discard(s[i + q])
            left_t.discard(t[j + q])
            (other if differ(surfer, tomb, a, b, size) else same).append(size)
    print('  paired in order: %d the same but for addresses (%d bytes), %d different' % (len(same), sum(same), len(other)))
    moved = []
    for a, size in sorted(left_s):
        b = next((b for b, n in sorted(left_t) if n == size and (a ^ b) & 2 == 0 and not differ(surfer, tomb, a, b, size)), None)
        if b is not None:
            left_t.discard((b, size))
            moved.append(size)
        else:
            print('  no partner: Surfer %x, %d bytes' % (a + surfer.base, size))
    print('  in another place: %d, the same but for addresses (%d bytes); without a partner in Tomb Raider: %d' % (len(moved), sum(moved), len(left_t)))

    r = armada.player(ARMADA)
    print('\nSurfer and Armada: %d and %d functions, %d and %d bytes' % (len(s), len(r), sum(n for _, n in s), sum(n for _, n in r)))
    codes = {f: armada.code(*f) for f in r}
    counts = {f: collections.Counter(c) for f, c in codes.items()}
    exact = {armada.literal(*f) for f in r}
    rows = collections.Counter()
    size_of = collections.Counter()
    for f in s:
        if surfer.literal(*f) in exact:
            best = 2.
        else:
            code = surfer.code(*f)
            count = collections.Counter(code)
            near = sorted(((2 * sum((count & counts[g]).values()) / (len(code) + len(codes[g])), g) for g in r if .5 <= g[1] / f[1] <= 2), reverse=True)
            best = 0.
            for upper, g in near[:6]:
                if upper <= best:
                    break
                best = max(best, difflib.SequenceMatcher(None, code, codes[g], autojunk=False).ratio())
        k = next(k for k, low in enumerate((2., .95, .9, .8, .6, 0)) if best >= low)
        rows[k] += 1
        size_of[k] += f[1]
    for k, name in enumerate(('the same code', '95% or more', '90 to 95%', '80 to 90%', '60 to 80%', 'under 60%')):
        print('  %-14s %5d functions %7d bytes' % (name, rows[k], size_of[k]))
