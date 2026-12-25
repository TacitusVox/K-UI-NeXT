# SPDX-License-Identifier: GPL-3.0-only
"""H9's second half: the VGA-named stage symbols of two linked readers compared by size and content.
Each aligned 32-bit word must be equal, or, when both point into the stage's memory, point at the same
thing: the same NUL-terminated printable string (the merged, unnamed string section), or the same
(symbol, offset). Trailing bytes compare raw. usage: vga_catalog_cmp.py BUILD_A BUILD_B"""
import bisect, struct, subprocess, sys
STAGE = 0x8CE00000
def load(b):
    s = {}
    for l in subprocess.run(['sh-elf-nm', '-S', b + '/stage.elf'], capture_output=True, text=True).stdout.split('\n'):
        t = l.split()
        if len(t) == 4: s[t[3]] = (int(t[0], 16), int(t[1], 16))
    return s, open(b + '/stage.bin', 'rb').read(), sorted((a, n) for n, (a, z) in s.items())
def target(img, starts, w):
    o = w - STAGE
    if o < len(img):
        e = img.find(b'\0', o, o + 512)
        if e > o and all(32 <= c < 127 for c in img[o:e]): return ('str', img[o:e].decode())
    i = bisect.bisect_right(starts, (w, '\xff')) - 1
    return (starts[i][1], w - starts[i][0])
def words(img, starts, a, z):
    if a - STAGE + z > len(img): return None
    return [struct.unpack_from('<I', img, a - STAGE + k)[0] for k in range(0, z - z % 4, 4)], img[a - STAGE + z - z % 4:a - STAGE + z]
def same(A, B, n):
    (sa, ia, ta), (sb, ib, tb) = A, B
    if n not in sb or sa[n][1] != sb[n][1]: return False
    wa, wb = words(ia, ta, *sa[n]), words(ib, tb, *sb[n])
    if wa is None or wb is None: return wa is None and wb is None
    if wa[1] != wb[1]: return False
    for x, y in zip(wa[0], wb[0]):
        if x == y: continue
        if not (STAGE <= x < 0x8CF00000 and STAGE <= y < 0x8CF00000): return False
        if target(ia, ta, x) != target(ib, tb, y): return False
    return True
A, B = load(sys.argv[1]), load(sys.argv[2])
names = sorted(n for n in A[0] if 'vga' in n.lower() and A[0][n][1])
bad = [n for n in names if not same(A, B, n)]
print('VGA-named stage symbols, %s against %s: %d compared, %d differ in content%s' % (
    sys.argv[1], sys.argv[2], len(names), len(bad), (': ' + ' '.join(bad)) if bad else ''))
