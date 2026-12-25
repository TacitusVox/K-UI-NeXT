# SPDX-License-Identifier: GPL-3.0-only
"""The race music, read from the three Speed Devils programs: who asks for a CD track, with what level, and which accepted
games hold the very same CD level routine.
usage: B2_CORPUS=DIR python3 -I -B music.py > music.txt
Reads the programs in place. Prints addresses and short facts, no program bytes."""
import os, struct, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import rows as R

# the play call, the race start's music routine, the CD level routine, the settings block, the routine that fills it in
AT = {'us': dict(play=0x8C0DF9DC, start=0x8C046418, level=0x8C0D2D00, block=0x8C1A6544, first=0x8C046E68),
      'pal': dict(play=0x8C0DFBDC, start=0x8C046578, level=0x8C0D2F00, block=0x8C1A6764, first=0x8C046FC8),
      'jp': dict(play=0x8C0DFA5C, start=0x8C045E18, level=0x8C0D2D80, block=0x8C1A65C4, first=0x8C046868)}
NEAR = {'POD SpeedZone, US T-17713N': '859-T-17713N-POD-SPEEDZONE', 'Monaco Grand Prix, US 17701N': '752-17701N-MONACO-GRAND-PRIX',
        'Racing Simulation 2, PAL 17701D': '950-17701D-MONACO-GRAND-PRIX-RACING-SIMULATION-2',
        'Racing Simulation 2 On-line, PAL T-45006D50': '951-T-45006D50-MONACO-GRAND-PRIX-RACING-SIMULATION-2-ON-LINE'}
CODE = 0x8C12A000   # no program has code above this


def plain(w):
    """an instruction without the distance of a pc-relative load, branch or call"""
    t = w >> 12
    return w & 0xFF00 if t in (0xD, 0x9) else w & 0xF000 if t in (0xA, 0xB) else w


def callers(g, f):
    out = []
    for a in range(R.BASE, CODE, 2):
        w = g.h(a)
        if w >> 12 in (0xA, 0xB) and a + 4 + 2 * ((w & 0x7FF) - (w & 0x800)) == f:
            out.append(a)
        if w >> 12 == 0xD and (a & ~3) + 4 + (w & 255) * 4 < R.BASE + len(g.b) - 4 and g.w((a & ~3) + 4 + (w & 255) * 4) == f:
            out.append(a)
    return out


def first_settings(g, d):
    """run the short routine that fills the settings block: only loads of small numbers and byte stores"""
    r, a, m = {}, d['first'], {}
    while True:
        w = g.h(a)
        end = w == 0x000B                       # the return: its delay slot still runs
        for w in ([g.h(a + 2)] if end else [w]):
            n = w >> 8 & 15
            if w >> 12 == 0xE:
                r[n] = (w & 0x7F) - (w & 0x80)
            elif w >> 12 == 0xD:
                r[n] = g.w((a & ~3) + 4 + (w & 255) * 4)
            elif w & 0xF00F == 0x0004:
                m[r[0] + r[n]] = r[w >> 4 & 15] & 255
        if end:
            return m
        a += 2


same = {}
for k in ('us', 'pal', 'jp'):
    g, d = R.Prog(k), AT[k]
    print('==', k, 'Speed Devils', R.ID[k][0], R.ID[k][1])
    c = callers(g, d['play'])
    print('  a CD track is asked for at %d places: %s' % (len(c), ' '.join('%08x' % a for a in c)),
          '(the first is the race start\'s music routine at %08x)' % d['start'] if d['start'] < c[0] < d['start'] + 0x80 else '(CHECK)')
    m = first_settings(g, d)
    print('  settings with no save: music level %d of 127, music switched off: %d' % (m[d['block'] + 0x41], m[d['block'] + 0x40]))
    same[k] = [plain(g.h(d['level'] + 2 * i)) for i in range(0x42)]
print('== the CD level routine (66 instructions, compared without distances)')
print('  the same in the three programs:', same['us'] == same['pal'] == same['jp'])
g = R.Prog('us')
tail = g.b[AT['us']['level'] - R.BASE + 0x74:][:16]
for n, folder in NEAR.items():
    b = open(os.path.join(os.environ['B2_CORPUS'], 'games', folder, '1ST_READ.BIN'), 'rb').read()
    i, at = b.find(tail), None
    while i >= 0 and at is None:
        if i >= 0x74 and [plain(w) for w in struct.unpack_from('<66H', b, i - 0x74)] == same['us']:
            at = R.BASE + i - 0x74
        i = b.find(tail, i + 1)
    print('  %-46s %s' % (n, 'the same, at %08x' % at if at else 'NOT the same'))

print('== the reader\'s serial route: the game\'s routine that fills the interrupt table, and its words that name a register of')
print('   the serial ports or of the DMA channels, beside the two Monaco discs on which the reader puts its entries back')


def registers(b):
    c = {}
    for o in range(0, len(b) - 3, 4):
        v = struct.unpack_from('<I', b, o)[0]
        if v >> 8 in (0xFFA000, 0xFFE000, 0xFFE800, 0x1FA000, 0x1FE000, 0x1FE800):
            c[v] = c.get(v, 0) + 1
    return c


def same_code(b, i, c, j, n):
    """the N bytes at I in B and at J in C: the same instructions, or both a word that names a place in its own program"""
    for o in range(0, n, 4):
        x, y = struct.unpack_from('<I', b, i + o)[0], struct.unpack_from('<I', c, j + o)[0]
        if x != y and not (R.BASE <= x < R.BASE + len(b) and R.BASE <= y < R.BASE + len(c)):
            return False
    return True


FILL, SIZE, INNER = 0x8C0F9410 - R.BASE, 0x1A0, 0x64     # the routine; 14 bytes of it that name no address
us, want = R.Prog('us').b, registers(R.Prog('us').b)
print('  the routine is at %08x (us), %d bytes; the register words are %s' % (R.BASE + FILL, SIZE, ', '.join('%08x' % v for v in sorted(want))))
for n, b in [('Speed Devils, ' + k, R.Prog(k).b) for k in ('pal', 'jp')] + [
        (n, open(os.path.join(os.environ['B2_CORPUS'], 'games', NEAR[n], '1ST_READ.BIN'), 'rb').read()) for n in list(NEAR)[1:3]]:
    i = b.find(us[FILL + INNER:FILL + INNER + 14])
    ok = i >= INNER and same_code(us, FILL, b, i - INNER, SIZE)
    print('  %-46s %s; the same register words, each as often: %s' % (n, 'the same routine, at %08x' % (R.BASE + i - INNER) if ok else 'NOT the same routine', registers(b) == want))
