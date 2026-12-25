# SPDX-License-Identifier: GPL-3.0-only
"""The memory rows for the three Speed Devils programs, the 60 Hz row for the European one, and the checks on the
program that each row rests on.
usage: B2_CORPUS=DIR python3 -I -B rows.py [us|pal|jp ...] > rows.txt
Reads the programs in place. Prints addresses, expected and new halfwords and the outcome of each check: no program bytes
beyond the halfwords the rows replace."""
import os, struct, sys, zlib, hashlib
BASE = 0x8C010000
G = {'us': '1220-T17702N-SPEED-DEVILS', 'pal': '1218-T17702D-50-SPEED-DEVILS', 'jp': '1219-T17702M-SPEED-DEVILS'}
ID = {'us': ('T17702N', 'V1.004', 'U', 3564486, 0x5CC79176), 'pal': ('T17702D 50', 'V1.004', 'E', 3565030, 0x18EB83DA),
      'jp': ('T17702M', 'V1.005', 'J', 3564678, 0x6D8D7037)}
# the places, by program: the channel sizes, block 3 of the 2D engine, the two texture loaders (same address in all three),
# the race recorder and the ghost
P = {'us': dict(ch=0x8C01E198, big=0x8C0B4300, rec=0x8C060F40, gho=0x8C063780, clear=0x8C01E4FA, free=0x8C01E51C, piece=0x8C01E214),
     'pal': dict(ch=0x8C01E338, big=0x8C0B6260, rec=0x8C0610A0, gho=0x8C0638E0, clear=0x8C01E69A, free=0x8C01E6BC, piece=0x8C01E3B4),
     'jp': dict(ch=0x8C01E178, big=0x8C0B4220, rec=0x8C0608E0, gho=0x8C063120, clear=0x8C01E4DA, free=0x8C01E4FC, piece=0x8C01E1F4)}
BUF, OWN, GHOST = 0x8CFE0000, 0x8C270000, 0x8C290000
# the cell that holds the console's picture standard (0 and 2: 60 Hz; 1 and 3: 50 Hz), by program
STANDARD = {'us': 0x8C12A8F0, 'pal': 0x8C12AB10, 'jp': 0x8C12A970}
# the European program's 50/60 Hz routine, its stored choice (0 at the start: 50 Hz) and the main menu's call
SIXTY, CHOICE, MAIN_MENU = 0x8C01DD68, 0x8C1A6789, 0x8C07DF7E
CH1, BIG = 0x8B0000, 0x58A000


def path(k):
    return os.path.join(os.environ['B2_CORPUS'], 'games', G[k], '1ST_READ.BIN')


def rows(k):
    """(group, address, expected, new, what)"""
    p = P[k]
    lo = lambda v: v & 0xFFFF
    hi = lambda v: v >> 16
    r = [('menus', p['ch'] + 2, 0x0006, 0x0008, 'channel 0 asks for 131,072 bytes more'),
         ('menus', 0x8C0157E8, lo(p['clear']), lo(BUF), 'loader A: the buffer is a fixed address'),
         ('menus', 0x8C0157EA, hi(p['clear']), hi(BUF), ''),
         ('menus', 0x8C01575C, 0x430B, 0x6033, 'loader A: no request (the address goes to the result register)'),
         ('menus', 0x8C0157C4, 0x430B, 0x0009, 'loader A: no release (the file was already loaded)'),
         ('menus', 0x8C015B40, 0x420B, 0x0009, 'loader A: no release (the end)'),
         ('menus', 0x8C015C38, lo(p['clear']), lo(BUF), 'loader B: the buffer is a fixed address'),
         ('menus', 0x8C015C3A, hi(p['clear']), hi(BUF), ''),
         ('menus', 0x8C015BD0, 0x430B, 0x6033, 'loader B: no request'),
         ('menus', 0x8C015EB0, 0x430B, 0x0009, 'loader B: no release'),
         ('menus', p['big'], 0x8D80, lo(BIG), 'the 2D engine: its page block asks for 191,872 bytes less'),
         ('menus', p['big'] + 2, 0x005B, hi(BIG), ''),
         ('races', p['ch'] + 6, 0x0090, hi(CH1), 'channel 1 asks for 327,680 bytes less'),
         ('races', p['rec'] + 0xAE, 0x4C0B, 0xD0A8, 'the recorder, mode 1: a fixed address'),
         ('races', p['rec'] + 0x23E, 0x4C0B, 0xD044, 'the recorder, every other mode: the same address'),
         ('races', p['rec'] + 0x350, 0x0009, lo(OWN), 'that address, in padding'),
         ('races', p['rec'] + 0x352, 0x0009, hi(OWN), ''),
         ('races', p['gho'] + 0x80, 0x4C0B, 0xD02E, 'the ghost, mode 1: a fixed address'),
         ('races', p['gho'] + 0x13C, 0x0009, lo(GHOST), 'that address, in padding'),
         ('races', p['gho'] + 0x13E, 0x0009, hi(GHOST), '')]
    return r


def tv_rows(k):
    """for the reader's 60 Hz table (television cable and NTSC console only)"""
    return [('60 Hz', MAIN_MENU, 0x6430, 0xE401, "the main menu asks for 60 Hz, not for the game's stored choice")] if k == 'pal' else []


class Prog:
    def __init__(self, k):
        self.k = k
        self.b = open(path(k), 'rb').read()
        t = ID[k]
        assert len(self.b) == t[3] and zlib.crc32(self.b) == t[4], 'not the program this table is for'

    def h(self, a):
        return struct.unpack_from('<H', self.b, a - BASE)[0]

    def w(self, a):
        return struct.unpack_from('<I', self.b, a - BASE)[0]

    def loads(self, cell, back=1028):
        """instructions whose pc-relative longword load reads this cell"""
        return [a for a in range(max(BASE, cell - back), cell, 2)
                if self.h(a) >> 12 == 0xD and (a & ~3) + 4 + (self.h(a) & 255) * 4 == cell]

    def wloads(self, cell):
        return [a for a in range(max(BASE, cell - 516), cell, 2)
                if self.h(a) >> 12 == 9 and a + 4 + (self.h(a) & 255) * 2 == cell]

    def branches(self, lo, hi):
        """branches into [lo, hi)"""
        out = []
        for a in range(max(BASE, lo - 4100), min(hi + 4100, BASE + len(self.b) - 2), 2):
            w = self.h(a)
            t = None
            if w >> 12 in (0xA, 0xB):
                d = w & 0xFFF
                t = a + 4 + 2 * (d - 0x1000 if d & 0x800 else d)
            elif w >> 8 in (0x89, 0x8B, 0x8D, 0x8F):
                d = w & 255
                t = a + 4 + 2 * (d - 256 if d & 128 else d)
            if t is not None and lo <= t < hi:
                out.append(a)
        return out

    def named(self, lo, hi):
        """aligned words of the program that hold an address in [lo, hi)"""
        return [BASE + i for i in range(0, len(self.b) - 3, 4)
                if lo <= ((struct.unpack_from('<I', self.b, i)[0] & 0x1FFFFFFF) | 0x80000000) < hi]


def check(k):
    g = Prog(k)
    p = P[k]
    ok = True

    def say(t, good):
        nonlocal ok
        ok &= bool(good)
        print('   %-96s %s' % (t, 'yes' if good else 'NO'))
    t = ID[k]
    print('%s: %s %s %s, %d bytes, CRC-32 %08x' % (k, t[0], t[1], t[2], t[3], t[4]))
    print('   SHA-256', hashlib.sha256(g.b).hexdigest())
    R = rows(k)
    for grp, a, e, n, what in R + tv_rows(k):
        print('   %-5s %08x (file offset %06x)  %04x -> %04x%s  %s' % (grp, a, a - BASE, e, n, '' if g.h(a) == e else '  HOLDS %04x' % g.h(a), what))
        ok &= g.h(a) == e
    print('  the checks behind them')
    # 1. each literal is read only where the edit means it to be
    c = p['ch']
    say('channel 0 size word: read twice, both in the channel routine; value 0x66800', len(g.loads(c)) == 2 and g.w(c) == 0x66800)
    say('channel 1 size word: read twice, both in the channel routine; value 0x900000', len(g.loads(c + 4)) == 2 and g.w(c + 4) == 0x900000)
    say('page block size word: read once; value 6,000,000; the only such word in the program', len(g.loads(p['big'])) == 1 and g.w(p['big']) == 6000000 and g.b.count(struct.pack('<I', 6000000)) == 1)
    for name, cell, site in (('A', 0x8C0157E8, 0x8C01575C), ('B', 0x8C015C38, 0x8C015BD0)):
        L = g.loads(cell)
        reg = (g.h(L[0]) >> 8) & 15 if len(L) == 1 else -1
        # nothing between the load and the call writes that register, and the call goes through it
        clean = len(L) == 1 and all(not writes(g.h(a), reg) for a in range(L[0] + 2, site, 2)) and g.h(site) == (0x400B | reg << 8) and reg == 3
        say('loader %s: the request routine is loaded once, into r3, and called at %08x' % (name, site), clean and g.w(cell) == p['clear'])
        say('loader %s: the delay slot of that call does not use or set r0' % name, not uses_r0(g.h(site + 2)))
    for name, site in (('A, already loaded', 0x8C0157C4), ('A, end', 0x8C015B40), ('B, end', 0x8C015EB0)):
        reg = (g.h(site) >> 8) & 15
        L = [a for a in range(site - 24, site, 2) if g.h(a) >> 12 == 0xD and (g.h(a) >> 8) & 15 == reg]
        v = g.w((L[-1] & ~3) + 4 + (g.h(L[-1]) & 255) * 4) if L else 0
        say('release (%s): the call at %08x goes to the release routine' % (name, site), v == p['free'])
    # 2. the race sites
    rec, gho = p['rec'], p['gho']
    for name, site, size, lit in (('recorder, mode 1', rec + 0xAE, 0x17700, rec + 0x350), ('recorder, other modes', rec + 0x23E, 0x75300, rec + 0x350), ('ghost', gho + 0x80, 0x17700, gho + 0x13C)):
        d = g.h(site - 2)
        v = g.w(((site - 2) & ~3) + 4 + (d & 255) * 4)
        m = g.h(site + 8)
        v2 = g.w(((site + 8) & ~3) + 4 + (m & 255) * 4)
        say('%s: asks for %d bytes, then clears %d itself' % (name, v, v2), d >> 8 == 0xD4 and v == size and m >> 8 == 0xD6 and v2 == size)
        say('%s: the slot after the call is empty, then the result is stored' % name, g.h(site + 2) == 9 and g.h(site + 12) == 0x2102)
        new = {rec + 0xAE: 0xD0A8, rec + 0x23E: 0xD044, gho + 0x80: 0xD02E}[site]
        say('%s: the new load at %08x reads %08x' % (name, site, lit), (site & ~3) + 4 + (new & 255) * 4 == lit)
    for name, cell in (('recorder', rec + 0x350), ('ghost', gho + 0x13C)):
        say('%s padding %08x: two empty instructions, no load or branch reaches them' % (name, cell),
            g.w(cell) == 0x00090009 and not g.loads(cell) and not g.wloads(cell) and not g.wloads(cell + 2) and not g.branches(cell, cell + 4))
    # 3. the picture standard: who writes it after the start
    writes_, reads_ = [], []
    for cell in g.named(STANDARD[k], STANDARD[k] + 1):
        for a in g.loads(cell):
            reg = (g.h(a) >> 8) & 15
            x = next(x for x in range(a + 2, a + 60, 2) if g.h(x) & 0xF00F == 0x6002 and g.h(x) >> 4 & 15 == reg or g.h(x) & 0xFF0F == 0x2002 | reg << 8)
            (writes_ if g.h(x) >> 12 == 2 else reads_).append(x)
    if k != 'pal':
        say('the picture standard is written once, when the program starts, and only read after that (%d reads)' % len(reads_), len(writes_) == 1)
    else:
        lit = lambda a: g.w((a & ~3) + 4 + (g.h(a) & 255) * 4)
        say('the 50/60 Hz routine writes the standard too: %d writes in the program' % len(writes_), len(writes_) == 2)
        say('the main menu: the choice is loaded into r3, the routine into r2; the row; the call', lit(MAIN_MENU - 4) == CHOICE and lit(MAIN_MENU - 2) == SIXTY
            and g.h(MAIN_MENU - 4) >> 8 == 0xD3 and g.h(MAIN_MENU - 2) >> 8 == 0xD2 and g.h(MAIN_MENU + 2) == 0x420B and g.h(MAIN_MENU + 4) == 0x644C)
        say('the routine is named twice: by this command and by the options page', len(g.named(SIXTY, SIXTY + 1)) == 2 and not g.branches(SIXTY, SIXTY + 2))
        say('the stored choice is read nowhere else: three loads name it, two are the routine\'s own writes', sum(len(g.loads(c)) for c in g.named(CHOICE, CHOICE + 1)) == 3)
    say('the piece routine is what both race routines call', piece_ptr(g, rec, 12) == p['piece'] and piece_ptr(g, gho, 12) == p['piece'])
    return ok


def piece_ptr(g, f, reg):
    for a in range(f, f + 0x60, 2):
        w = g.h(a)
        if w >> 12 == 0xD and (w >> 8) & 15 == reg:
            return g.w((a & ~3) + 4 + (w & 255) * 4)
    return None


def writes(w, r):
    """does this halfword (straight-line code of a loader's start) write register r? conservative"""
    n = (w >> 8) & 15
    top = w >> 12
    if top in (0x9, 0xD, 0xE, 0x7):
        return n == r
    if top == 6 or top == 5 or top == 3 and w & 15 in (8, 0xC, 0xA, 0xE):
        return n == r
    if top == 2 or top == 1 or top == 8 or top == 0xF or w == 9:
        return top == 2 and w & 15 in (9, 0xA, 0xB) and n == r
    if top == 4 and w & 0xFF in (0x0B, 0x22, 0x12, 0x02):
        return False
    return n == r


def uses_r0(w):
    n, m, top = (w >> 8) & 15, (w >> 4) & 15, w >> 12
    if w == 9:
        return False
    if top in (0xD, 0x9, 0xE, 0x7):
        return n == 0
    return n == 0 or m == 0


if __name__ == '__main__':
    good = True
    for k in (sys.argv[1:] or ['us', 'pal', 'jp']):
        good &= check(k)
    print('ALL CHECKS PASS' if good else 'SOMETHING FAILED')
    sys.exit(0 if good else 1)
