"""Check the batch 2 kits' static claims against the original programs.

Run: python3 -I check_claims.py <corpus games directory>
Reads the programs only. Prints addresses, values and hashes, never game bytes.
"""
import hashlib, struct, sys

G = sys.argv[1]
L = 0x8C010000


class Prog:
    def __init__(self, path):
        self.f = open(path, 'rb').read()
        self.n = len(self.f)
        self.sha = hashlib.sha256(self.f).hexdigest()

    def h16(self, a):
        return struct.unpack_from('<H', self.f, a - L)[0]

    def h32(self, a):
        return struct.unpack_from('<I', self.f, a - L)[0]

    def lit(self, a):
        return ((a + 4) & ~3) + 4 * (self.h16(a) & 255)

    def dloads(self, slot):
        return [a for a in range(L, L + self.n - 1, 2)
                if self.h16(a) >> 12 == 0xD and self.lit(a) == slot]

    def naming_words(self, slot):
        return [a for a in range(L, L + self.n - 3, 4)
                if (self.h32(a) & 0x1FFFFFFF) == (slot & 0x1FFFFFFF)]


def row(p, load, call):
    """A start row: a D-form load of one slot, then jsr through the same register."""
    o = p.h16(load)
    reg = (o >> 8) & 15
    slot = p.lit(load)
    return {
        'load': '%08x mov.l @(%08x),r%d' % (load, slot, reg),
        'slot value': '%08x' % p.h32(slot),
        'jsr same reg at %08x' % call: p.h16(call) == (0x400B | reg << 8),
        'D-loads of slot': ['%08x' % a for a in p.dloads(slot)],
        'words naming slot': ['%08x' % a for a in p.naming_words(slot)],
    }


def show(tag, p, d):
    print('==', tag, 'size', p.n, 'sha256', p.sha)
    for k, v in d.items():
        print('  ', k, ':', v)


# C: Lake Masters Pro (J), 13-input layout call.
p = Prog(G + '/663-T42401M-LAKEMASTERSPRO-DREAMCAST-PLUS/1ST_READ.BIN')
d = {}
d['call 8c010808 jsr @r2'] = p.h16(0x8C010808) == 0x420B
d['delay slot mov #0,r4'] = p.h16(0x8C01080A) == 0xE400
d['index array'] = [p.h32(0x8C064A20 + 4 * i) for i in range(13)]
ins = [p.h32(0x8C067A14 + 4 * i) for i in range(13)]
d['inputs 8c148844+i*0x820'] = ins == [0x8C148844 + i * 0x820 for i in range(13)]
d['inputs end at tx 8c14f1e4'] = ins[-1] + 0x820 == 0x8C14F1E4
d['tx+0x6820 = 8c155a04 = 2*13*1024+32 past tx'] = 0x8C14F1E4 + 2 * 13 * 1024 + 32 == 0x8C155A04
d.update(row(p, 0x8C0107DC, 0x8C0107E8))
d['other D-load 8c0104e6 literal'] = '%08x = %08x' % (p.lit(0x8C0104E6), p.h32(p.lit(0x8C0104E6)))
d['word at 8c010594'] = '%08x' % p.h32(0x8C010594)
d['bra at 8c010522'] = '%04x' % p.h16(0x8C010522)
d['pool cell 8c1063b0 file value'] = '%08x' % p.h32(0x8C1063B0)
show('C 663', p, d)

# J: Airforce Delta (J, US) and Deadly Skies (EU), computed layout.
ROOT = [(0, 0xD649), (2, 0xE500), (4, 0xDC47), (6, 0x4D0B), (8, 0x64C2), (78, 0xD33F),
        (90, 0x430B), (92, 0x7420), (110, 0x65C2), (112, 0xD23A), (114, 0x66C2),
        (116, 0xD338), (118, 0x352C), (120, 0xD139), (122, 0x363C), (124, 0x410B),
        (126, 0xE400)]
J = {'032-T9502M-AIRFORCE-DELTA': (0x8C01FF70, 0x8C0C5320, 0x8C250180, 0x8C01FF42, 0x8C01FF4E, 0x8C988A00, 0x677600),
     '033-T9501N-AIRFORCE-DELTA': (0x8C01FF24, 0x8C0C4A90, 0x8C24F860, 0x8C01FEF6, 0x8C01FF02, 0x8C986F00, 0x679100),
     '220-T9501N-50-DEADLY-SKIES': (0x8C01FF2C, 0x8C0C8470, 0x8C27AF20, 0x8C01FEFE, 0x8C01FF0A, 0x8C9B4FA0, 0x64B060)}
for slug, (call, cell, arena, load, scall, pb, pn) in J.items():
    p = Prog(G + '/' + slug + '/0.000')
    st = call - 124
    d = {'17 root words at call-124': all(p.h16(st + o) == w for o, w in ROOT)}
    for off, reg, val in [(0, 6, 0x292F0), (4, 12, cell), (112, 2, 0x112B0), (116, 3, 0x1D2D0)]:
        o = p.h16(st + off)
        d['literal r%d = %x' % (reg, val)] = o >> 12 == 0xD and (o >> 8) & 15 == reg and p.h32(p.lit(st + off)) == val
    d['api literal r1'] = '%08x' % p.h32(p.lit(st + 120))
    d['cell file value = arena %08x' % arena] = p.h32(cell) == arena
    d['arena in BSS, 32-aligned'] = arena >= L + p.n and arena % 32 == 0
    d.update(row(p, load, scall))
    d['pool %08x+%x ends at 8d000000' % (pb, pn)] = pb + pn == 0x8D000000
    show('J ' + slug[:3], p, d)

# L: Redline Racer (J), late-route start row inside a small function.
p = Prog(G + '/987-T15002M-REDLINE-RACER/1ST_READ.BIN')
d = {'8c097f20 sts.l pr': p.h16(0x8C097F20) == 0x4F22,
     'tail lds.l; rts; mov #1,r0': [p.h16(a) for a in (0x8C097F28, 0x8C097F2A, 0x8C097F2C)] == [0x4F26, 0x000B, 0xE001]}
d.update(row(p, 0x8C097F22, 0x8C097F24))
show('L 987', p, d)

# K: Hydro Thunder (US), start row, R5 root and the sound span.
p = Prog(G + '/573-T-9702N-HYDRO-THUNDER/1ST_READ.BIN')
d = row(p, 0x8C0A8970, 0x8C0A897C)
d['8c0a8a78 jsr @r3; mov #0,r5'] = (p.h16(0x8C0A8A78), p.h16(0x8C0A8A7A)) == (0x430B, 0xE500)
d['layout call r2/r5/r6'] = ['%08x' % p.h32(p.lit(a)) for a in (0x8C0A8A7C, 0x8C0A8A7E, 0x8C0A8A80)]
d['8c0a8a82 jsr @r2; mov #0,r4'] = (p.h16(0x8C0A8A82), p.h16(0x8C0A8A84)) == (0x420B, 0xE400)
d['sound size = %08x - (base + %08x)' % (p.h32(p.lit(0x8C0AE910)), p.h32(p.lit(0x8C0AE90A)))] = True
show('K 573', p, d)
for slug in ('573-T-9702N-HYDRO-THUNDER', '571-T-9702D-50-HYDRO-THUNDER'):
    f = open(G + '/' + slug + '/AUDIO64.DRV', 'rb').read()
    out = []
    for off in range(0x100, 0x200, 4):
        w = struct.unpack_from('<I', f, off)[0]
        if (w & 0xFFFF0000) == 0xE59F0000 and (w >> 12) & 15 in (0, 1):
            a = off + 8 + (w & 0xFFF)
            out.append('%03x ldr r%d,=%x' % (off, (w >> 12) & 15, struct.unpack_from('<I', f, a)[0]))
    print('== AUDIO64.DRV', slug[:3], 'sha256', hashlib.sha256(f).hexdigest())
    print('   ', out[:4])
