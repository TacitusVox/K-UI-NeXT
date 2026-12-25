# SPDX-License-Identifier: GPL-3.0-only
"""Which routines can each part of the three Speed Devils programs reach?
usage: B2_CORPUS=DIR python3 -I -B reach.py [us|pal|jp ...] > reach.txt
Follows every call, every long branch, every code address a routine loads and every table of code addresses it names. That
finds too much rather than too little; a call through an address worked out at run time from data would be missed. Reads the
programs in place. Prints addresses and counts only."""
import collections, json, os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import rows as R
from heap_run import A, FONTS, LOADER_A, LOADER_B, lit

CODE_LO = 0x8C010000
CODE_END = {'us': 0x8C1152B4, 'pal': 0x8C1154C8, 'jp': 0x8C115334}  # after the last routine
SLOTS = 11 * 0xC7B8  # the menu engine's font pictures
TOP = 0x8CFE0000  # the picture block's new place, to the end of memory
# the registers that switch a transfer on or start it: picture, sort, controllers, disc, sound and expansion, picture chip
SWITCHES = (0x6808, 0x6820, 0x6C14, 0x6C18, 0x7418, 0x7814, 0x7818, 0x7834, 0x7838, 0x7854, 0x7858, 0x7C14, 0x7C18)
# the game's main switch and the routine of each of its states
STATES = {'us': dict(switch=0x8C022DA0, start=0x8C020980, race=0x8C059A60, exit=0x8C060D22, end=0x8C020AE0, menu_start=0x8C07B2B8, menus=0x8C07B5A0, menu_end=0x8C07AFFC),
          'pal': dict(switch=0x8C022F40, start=0x8C020B20, race=0x8C059BC0, exit=0x8C060E82, end=0x8C020C80, menu_start=0x8C07B418, menus=0x8C07B700, menu_end=0x8C07B15C),
          'jp': dict(switch=0x8C022DA0, start=0x8C020980, race=0x8C059520, exit=0x8C0606C2, end=0x8C020AE0, menu_start=0x8C07AC98, menus=0x8C07AF80, menu_end=0x8C07A9DC)}
# the disc: the library's open and read, the game's stream (three opens), its plain file open and read, the CD track call;
# the sound library's stream open; the race start's music call; who swaps the two recordings
DISC = {'us': dict(gd_open=0x8C0DF8F6, gd_read=0x8C0DF2A4, stream=(0x8C017480, 0x8C017520, 0x8C017620), file_open=0x8C0C1BC0, file_read=0x8C0C1DE4, play=0x8C0DF9DC, sound_stream=0x8C0C6D60, music=0x8C046418),
        'pal': dict(gd_open=0x8C0DFAF6, gd_read=0x8C0DF4A4, stream=(0x8C017480, 0x8C017520, 0x8C017620), file_open=0x8C0C1DC0, file_read=0x8C0C1FE4, play=0x8C0DFBDC, sound_stream=0x8C0C6F60, music=0x8C046578),
        'jp': dict(gd_open=0x8C0DF976, gd_read=0x8C0DF324, stream=(0x8C017480, 0x8C017520, 0x8C017620), file_open=0x8C0C1AE0, file_read=0x8C0C1D04, play=0x8C0DFA5C, sound_stream=0x8C0C6C80, music=0x8C045E18)}


# the sound library's routine that plays one sound straight from the disc
FROM_DISC = {'us': 0x8C0C8FE0, 'pal': 0x8C0C91E0, 'jp': 0x8C0C8F00}
INIT = {'us': 0x8C0BB680, 'pal': 0x8C0ACDA0, 'jp': 0x8C0BB5A0}  # the menu engine's start of its font pictures


class Flow:
    def __init__(self, k):
        self.g, self.f, self.e = R.Prog(k), {}, {}
        self.end, self.hi = R.BASE + len(self.g.b), CODE_END[k]

    def word(self, a):
        return self.g.w(a) if R.BASE <= a <= self.end - 4 else None

    def code(self, v):
        return CODE_LO <= v < self.hi and not v & 1

    def target(self, a):
        w = self.g.h(a)
        if w >> 12 in (0xA, 0xB):
            d = w & 0xFFF
            return a + 4 + 2 * (d - 0x1000 if d & 0x800 else d)
        d = w & 255
        return a + 4 + 2 * (d - 256 if d & 128 else d)

    def routine(self, a, limit=0x3000):
        """the instructions of the routine that starts at A, by following its branches"""
        if a in self.f:
            return self.f[a]
        seen, todo = set(), [a]
        while todo:
            p = todo.pop()
            while p not in seen and a - limit <= p < a + limit and R.BASE <= p < self.end - 2:
                seen.add(p)
                w = self.g.h(p)
                n = w >> 8
                if w >> 12 == 0xA:
                    seen.add(p + 2)
                    todo.append(self.target(p))
                    break
                if n in (0x89, 0x8B):
                    todo.append(self.target(p))
                elif n in (0x8D, 0x8F):
                    seen.add(p + 2)
                    todo.append(self.target(p))
                    p += 2
                elif w in (0x000B, 0x002B) or w & 0xF0FF in (0x402B, 0x0023):
                    seen.add(p + 2)
                    break
                elif w >> 12 == 0xB or w & 0xF0FF in (0x400B, 0x0003):
                    seen.add(p + 2)
                    p += 2
                p += 2
        self.f[a] = seen
        return seen

    def edges(self, a):
        """(routines it can go to, addresses it names)"""
        if a in self.e:
            return self.e[a]
        out, names = set(), set()
        body = self.routine(a)
        for p in body:
            w = self.g.h(p)
            if w >> 12 == 0xB or w >> 12 == 0xA and self.target(p) not in body:
                out.add(self.target(p))
            elif w >> 12 == 0xD:
                v = self.word((p & ~3) + 4 + (w & 255) * 4)
                if v is None:
                    continue
                c = (v & 0x1FFFFFFF) | 0x80000000
                names.add(c)
                if self.code(c):
                    out.add(c)
                for i in range(64 if not v & 3 else 0):
                    x = self.word(c + 4 * i)
                    if x is None or not self.code(x):
                        break
                    out.add(x)
        self.e[a] = (out, names)
        return self.e[a]

    def reach(self, roots, stop=()):
        q, back = collections.deque(roots), {r: None for r in roots}
        while q:
            f = q.popleft()
            for t in sorted(self.edges(f)[0]):
                if t not in back and t not in stop:
                    back[t] = f
                    q.append(t)
        return back

    def calls(self, a):
        """the calls in the routine at A, by address: (place, routine)"""
        out, reg = [], {}
        for p in sorted(self.routine(a)):
            w = self.g.h(p)
            if w >> 12 == 0xD:
                reg[w >> 8 & 15] = self.word((p & ~3) + 4 + (w & 255) * 4)
            elif w >> 12 == 0xB:
                out.append((p, self.target(p)))
            elif w & 0xF0FF in (0x400B, 0x402B):
                v = ((reg.get(w >> 8 & 15) or 0) & 0x1FFFFFFF) | 0x80000000
                if self.code(v):
                    out.append((p, v))
        return out

    def naming(self, back, lo, n):
        return [f for f in back if any(lo <= c < lo + n for c in self.edges(f)[1])]


def way(back, t):
    p = []
    while t is not None:
        p.append('%08x' % t)
        t = back[t]
    return ' <- '.join(p)


def main(k):
    F, s, d = Flow(k), STATES[k], DISC[k]
    font = FONTS[k][0]
    g, p = F.g, R.P[k]
    rec = lit(g, p['rec'] + 0x2C)
    gho = next(lit(g, a) for a in range(p['gho'], p['gho'] + 0x40, 2) if g.h(a) >> 8 == 0xDE)
    print('%s: the font pictures %08x to %08x; the two recorders %08x and %08x' % (k, font, font + SLOTS, rec, gho))
    print('   the race buffers inside the font pictures\' memory: recorder %s, ghost %s'
          % (font <= R.OWN and R.OWN + 480000 <= font + SLOTS, font <= R.GHOST and R.GHOST + 96000 <= font + SLOTS))
    ok, parts = True, {}
    for name in ('start', 'race', 'exit', 'end', 'menu_start', 'menus', 'menu_end'):
        # each state alone: the other states are the main switch's business
        back = parts[name] = F.reach([s[name]], set(s.values()) - {s[name]})
        a, b = F.naming(back, font, SLOTS), F.naming(back, rec, 0x250) + F.naming(back, gho, 0x250)
        print('   %-10s %08x reaches %4d routines; name the font pictures: %2d; name a recorder: %2d' % (name, s[name], len(back), len(a), len(b)))
        ok &= (not a) if name in ('start', 'race', 'exit', 'end') else (not b)
    # every load in the program of an address in the font pictures' memory, and the engine's routines that work on it
    sites = [a for a in range(CODE_LO, F.hi, 2) if g.h(a) >> 12 == 0xD and (a & ~3) + 4 + (g.h(a) & 255) * 4 <= F.end - 4
             and lit(g, a) >> 24 in (0x8C, 0xAC, 0x0C) and font <= ((lit(g, a) & 0x1FFFFFFF) | 0x80000000) < font + SLOTS]
    engine = [FONTS[k][1], FONTS[k][2], INIT[k]]
    racing = set().union(*(parts[n] for n in ('start', 'race', 'exit', 'end')))
    clean = not any(any(a in F.routine(f) for a in sites + engine) for f in racing)
    print('   loads of an address in that memory in the whole program: %s, each its first byte: %s; the race\'s four states reach none of them, nor the slot search, the start and the release: %s'
          % (' '.join('%08x' % a for a in sites), all(lit(g, a) == font for a in sites), clean))
    ok &= clean and len(sites) == 4
    # who names the last 128 KB of memory, the picture block's new place, or the end of memory?
    loads, kinds = {}, collections.defaultdict(list)
    for a in range(CODE_LO, F.hi, 2):
        if g.h(a) >> 12 == 0xD:
            loads.setdefault((a & ~3) + 4 + (g.h(a) & 255) * 4, []).append(a)
    for c in range(R.BASE, F.end - 3, 4):
        v = g.w(c)
        if v >> 29 in (0, 4, 5) and TOP <= ((v & 0x1FFFFFFF) | 0x80000000) <= 0x8D000000:
            kind = 'loaded' if c in loads else 'register' if g.w(c - 4) >> 16 == 0xA05F else 'instructions' if c < F.hi else 'data'
            kinds[kind].append(c)
    print('   words that name an address from %08x to the end of memory: loaded by code %s; start values of the transfer registers %d; pairs of instructions that only look like such a word %d; other data %d'
          % (TOP, ', '.join('%08x at %s' % (g.w(c), ' '.join('%08x' % a for a in loads[c])) for c in kinds['loaded']), len(kinds['register']), len(kinds['instructions']), len(kinds['data'])))
    ok &= sorted(g.w(c) for c in kinds['loaded']) == [0x0CFF0000, 0x0CFFFFFF, 0x0D000000] and len(kinds['register']) == 7 and not kinds['data']
    # the list of start values leaves every transfer off
    a = kinds['register'][0] - 4
    while g.w(a - 8) >> 16 == 0xA05F:
        a -= 8
    pairs = []
    while g.w(a) >> 16 == 0xA05F:
        pairs.append((g.w(a) & 0xFFFF, g.w(a + 4)))
        a += 8
    off = [r for r, v in pairs if r in SWITCHES and v]
    print('      that list has %d registers, %d of them switch a transfer on or start it; not zero there: %d' % (len(pairs), sum(r in SWITCHES for r, v in pairs), len(off)))
    ok &= not off and all(r in dict(pairs) for r in SWITCHES)
    race = parts['race']
    print('   while racing (%08x):' % s['race'])
    for what, t in (('the disc library\'s open', d['gd_open']), ('the game\'s stream, open by path', d['stream'][0]), ('  open', d['stream'][1]), ('  open by area', d['stream'][2]),
                    ('its plain file open', d['file_open']), ('  read', d['file_read']), ('picture loader A', LOADER_A), ('picture loader B', LOADER_B),
                    ('the race start\'s music call', d['music']), ('the sound library\'s stream, open', d['sound_stream'])):
        print('      %-38s %08x  %s' % (what, t, 'REACHED ' + way(race, t) if t in race else 'not reached'))
        ok &= t not in race
    t = d['gd_read']
    print('      %-38s %08x  %s' % ('the disc library\'s read', t, 'reached: ' + way(race, t) if t in race else 'not reached'))
    files = [f['path'].upper() for f in json.load(open(os.path.join(os.path.dirname(R.path(k)), 'startup-info.json')))['inventory']]
    kinds = collections.Counter(f.rsplit('.', 1)[-1] for f in files if '/SOUND/' in f)
    alone = t not in F.reach([s['race']], (set(s.values()) - {s['race']}) | {FROM_DISC[k]})
    print('      and only through the sound library\'s routine that plays a sound straight from the disc (%08x): %s; the disc\'s sound folder: %s'
          % (FROM_DISC[k], alone, ', '.join('%d %s' % (n, x) for x, n in sorted(kinds.items()))))
    ok &= alone and set(kinds) == {'DAT', 'OSB', 'DRV', 'FOB', 'FPB', 'SCC'}
    # the race start asks for the music: does anything after that read the disc? (a read would end the track)
    others = set(s.values()) - {s['start']}
    chain = way(F.reach([s['start']], others), d['music']).split(' <- ')
    after = []
    for child, parent in zip(chain, chain[1:]):
        c = F.calls(int(parent, 16))
        last = max(a for a, x in c if x == int(child, 16))
        after += [x for a, x in c if a > last]
    disc = {d['gd_open'], d['gd_read'], *d['stream'], d['file_open'], d['file_read']}
    late = [x for x in after if disc & set(F.reach([x], others | {FROM_DISC[k]}))]
    print('   the race start asks for the music (%s); %d calls come after that; of them able to open or read a file: %d' % (' <- '.join(chain), len(after), len(late)))
    ok &= not late and len(after) > 10
    whole = F.reach([s['switch']])
    n = [a for a in (d['sound_stream'],) if a in whole]
    refs = [c for c in range(R.BASE, F.end - 3, 4) if g.w(c) == d['sound_stream']]
    near = g.branches(d['sound_stream'], d['sound_stream'] + 2)
    print('      the sound library\'s stream open is reached from the main switch: %s; words that name it %d, branches to it %d' % (bool(n), len(refs), len(near)))
    ok &= not n and not refs and not near
    for name, a, b in (('A', LOADER_A, LOADER_B), ('B', LOADER_B, LOADER_A)):
        back = F.reach([a])
        again = any(a in F.edges(f)[0] for f in back)
        print('   picture loader %s (%08x) reaches %d routines: the other loader %s, itself again %s; asks for the shared buffer: %s'
              % (name, a, len(back), b in back, again, p['clear'] in back))
        ok &= b not in back and not again
    callers = [a for a in range(CODE_LO, F.hi, 2) if g.h(a) >> 12 == 0xD and g.w((a & ~3) + 4 + (g.h(a) & 255) * 4) in (p['rec'], p['gho'])
               and (a & ~3) + 4 + (g.h(a) & 255) * 4 < F.end]
    print('   the recorder and the ghost are started at:', ' '.join('%08x' % a for a in callers), '(both in the race start: %s)' % all(any(a in F.routine(f) for f in parts['start']) for a in callers))
    ok &= len(callers) == 2
    return ok


if __name__ == '__main__':
    good = True
    for k in (sys.argv[1:] or ['us', 'pal', 'jp']):
        good &= main(k)
    print('AS THE PAGE SAYS' if good else 'SOMETHING DIFFERS')
    sys.exit(0 if good else 1)
