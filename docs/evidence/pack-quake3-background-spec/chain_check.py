#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""The step B design on the PC (docs/pack-quake3-background-spec.md, 2.6).

    python3 -I chain_check.py <folder> [chain|moved|plain|rows|refuse ...]

<folder> holds the owner's 1ST_READ.BIN, GINXFER.BIN, QUAKE3/INTRO.BIN and
QUAKE3/Q3_USA.BIN. They are private and are never committed: this file holds
addresses in them and no byte of them. The reader is the delivered stand-alone New
reader of resources/distribution. The stub is stub-prototype.S, assembled here.

It runs the reader's own code, the real transfer code and each program's own
vector installer in tests/sh4_mini.py. No cache, no interrupt, no disc and no
card are modelled, and no program runs beyond the routines named here. Evidence
for the spec, not a repository test: the build writes that one (7.4).
"""
import hashlib
import struct
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[3]
sys.path[:0] = [str(ROOT / 'tests'), str(ROOT / 'tools')]
import make_pack_hook_stub as tool
from sh4_mini import M32, Fault, Machine

MODULE = ROOT / 'resources/distribution/apps/games/retail-native-standalone.kui'
MODULE_SHA = '0ea34d21fde40699c65683293d38d3f5da9267dcb8ae565603aa5972b7db93f0'
RESIDENT = (62220, 14012)               # the low resident in the module
FILES = {
    'launcher': ('1ST_READ.BIN', '5c7506857fdea9062ae322dd20bb4691ca5bcee1e066e90029666eb5c994f088'),
    'intro': ('QUAKE3/INTRO.BIN', 'c8d4ea08a23a21023ddd368dcae7750fe4322afa73815c4eca8351e9f49d535b'),
    'game': ('QUAKE3/Q3_USA.BIN', '42b40b4f2e94b56f16d81fbb132987a48f231a5d02962d0498e8e5a917cdd5ae'),
    'transfer': ('GINXFER.BIN', 'fa12196993a7c757a78565963e257cd33443f80b3f226729fdc1cf7da51ed5b3')}
# vector, normal, fpu, original: what the production finder gives for each program.
ROLES = {'launcher': (0x8C02480C, 0x8C024898, 0x8C024A00, 0x8C0246DC),
         'intro': (0x8C04DEF8, 0x8C04DF84, 0x8C04E0EC, 0x8C041C54),
         'game': (0x8C128054, 0x8C1280E0, 0x8C128248, 0x8C11F704)}
INSTALL = {'launcher': 0x8C022378, 'intro': 0x8C041D6C, 'game': 0x8C11F81C}
STAGED = {'intro': (0x8CF70000, 174), 'game': (0x8CE80000, 643)}
LEAVE = {'intro': (0x8C033884, 0x238D4), 'game': (0x8C11DFA8, 0x10DFF8)}
FLAG, BLOCK = 0x8C0080FC, 0x8CFD0000
ENTRY, CALLBACK, MENU, PAGE = 0x8C006C7C, 0x8C006D88, 0x8C006D4C, 0x8C00596C
SAVED_FIRMWARE, FIRMWARE = 0x8C007750, 0x8C00E0E0   # the second is a stand-in
BOUND, SOURCE = 0x53434931, 0x53524431


class SH4(Machine):
    """tests/sh4_mini.py with the system registers a hand-over uses."""

    def __init__(self):
        super().__init__()
        self.vbr, self.gbr, self.ssr, self.spc = 0x8C00F400, 0x8C000000, 0, 0
        self.fpscr, self.fpul, self.ccr = 0x40001, 0, 0x905
        self.ram = bytearray(16 << 20)
        self.regions.append((0x0C000000, self.ram))
        self.stop, self.rte, self.log = set(), False, None

    def read(self, a, w):
        a &= M32
        if a >= 0xE0000000:
            return self.ccr if a == 0xFF00001C else 0
        if 0x005F0000 <= (a & 0x1FFFFFFF) < 0x00600000:
            return 0
        return super().read(a, w)

    def write(self, a, v, w):
        a &= M32
        if a >= 0xE0000000:
            if a == 0xFF00001C:
                self.ccr = v
            return
        if 0x005F0000 <= (a & 0x1FFFFFFF) < 0x00600000:
            return
        if self.log is not None:
            self.log.append((a, v & M32))
        super().write(a, v, w)

    def _execute(self, op, in_slot):
        r, n, k = self.r, op >> 8 & 15, op & 0xF0FF
        get = {0x0012: 'gbr', 0x0022: 'vbr', 0x0032: 'ssr', 0x0042: 'spc', 0x006A: 'fpscr', 0x005A: 'fpul'}
        put = {0x401E: 'gbr', 0x402E: 'vbr', 0x403E: 'ssr', 0x404E: 'spc', 0x406A: 'fpscr', 0x405A: 'fpul',
               0x400A: 'mach', 0x401A: 'macl'}
        push = {0x4012: 'macl', 0x4002: 'mach'}
        pop = {0x4016: 'macl', 0x4006: 'mach'}
        if k in get:
            r[n] = getattr(self, get[k])
        elif k in put:
            setattr(self, put[k], r[n])
        elif k in push or k == 0x4003:
            r[n] = (r[n] - 4) & M32
            self.write(r[n], self.sr | self.t if k == 0x4003 else getattr(self, push[k]), 4)
        elif k in pop or k == 0x4007:
            v = self.read(r[n], 4)
            r[n] = (r[n] + 4) & M32
            if k == 0x4007:
                self.sr, self.t = v & 0x700083F2, v & 1
            else:
                setattr(self, pop[k], v)
        elif k == 0x400E:
            self.sr, self.t = r[n] & 0x700083F2, r[n] & 1
        elif op == 0x002B:
            self._execute(self.read_code(self.pc + 2), True)
            self.sr, self.t = self.ssr & 0x700083F2, self.ssr & 1
            self.pc, self.rte = self.spc, True
        elif op & 0xF08F == 0x0082:         # stc Rm_BANK: no bank is modelled
            r[n] = 0
        elif op & 0xF08F == 0x408E or k in (0x0083, 0x00E3):
            pass
        else:
            super()._execute(op, in_slot)

    def go(self, stop, limit=80_000_000):
        for _ in range(limit):
            if self.pc in stop:
                return
            self.step()
        raise Fault('limit')


def word(m, a):
    return struct.unpack_from('<I', m.ram, (a & 0x1FFFFFFF) - 0x0C000000)[0]


def poke(m, a, v):
    struct.pack_into('<I', m.ram, (a & 0x1FFFFFFF) - 0x0C000000, v & M32)


def place(m, a, data):
    at = (a & 0x1FFFFFFF) - 0x0C000000
    m.ram[at:at + len(data)] = data


class Chain:
    def __init__(self, folder):
        self.file = {}
        for who, (name, sha) in FILES.items():
            self.file[who] = (Path(folder) / name).read_bytes()
            assert hashlib.sha256(self.file[who]).hexdigest() == sha, name
        module = MODULE.read_bytes()
        assert hashlib.sha256(module).hexdigest() == MODULE_SHA
        self.resident = module[RESIDENT[0]:sum(RESIDENT)]
        self.stub = tool.assemble(tool.assembler(), Path(__file__).with_name('stub-prototype.S'))

    def start(self):
        """The launcher as the stage leaves it, after its first GD call."""
        m = SH4()
        place(m, 0x8C004000, self.resident)
        place(m, 0x8C010000, self.file['launcher'])
        for i in range(16):
            poke(m, 0x8C007EA0 + 4 * i, 0x4B554947)
        exports = word(m, 0x8C004024)
        region = word(m, word(m, exports + 16))
        poke(m, region + 0x378, 1)          # the GD service is initialised
        for i, v in enumerate(ROLES['launcher']):
            poke(m, region + 4 * i, v)
        poke(m, region + 0x534, ROLES['launcher'][3])
        poke(m, region + 16, SOURCE)
        poke(m, 0x8C0000BC, ENTRY)
        poke(m, 0x8C0000E0, MENU)
        poke(m, SAVED_FIRMWARE, FIRMWARE)
        self.exports, self.region = exports, region
        self.begin(m, 'launcher')
        assert self.bound(m)
        return m

    def begin(self, m, who):
        """The program's own vector installer, then one GD call (INIT)."""
        m.sr = 0x40000000
        m.call(INSTALL[who], 0, 0, stack=0x8C00F300)
        m.sr = 0x40000000
        m.call(ENTRY, 0, 0, 0, 3, stack=0x8C00F300)

    def bound(self, m):
        return (word(m, self.region + 0x530) == BOUND and word(m, self.region + 0x538) == 0x8C00F400 and
                word(m, 0x8C00F65C) == word(m, 0x8C00F660) == CALLBACK)

    def sector(self, rows=None, magic=b'KPH2', count=None):
        if rows is None:
            rows = [STAGED[w] + ROLES[w] + (LEAVE[w][1], 0) for w in ('intro', 'game')]
        out = bytearray(2048)
        out[:244] = self.file['transfer'][0x2000:]
        assert out[:2] == b'\x00\xb0'
        out[:2] = b'\x7e\xa0'
        out[0x100:0x100 + len(self.stub)] = self.stub
        block = magic + struct.pack('<3I', len(rows) if count is None else count, 0, 0)
        block += b''.join(struct.pack('<8I', *row) for row in rows)
        out[0x104:0x104 + 144] = block.ljust(144, b'\0')
        return bytes(out)

    def stage(self, m, who, sector=None, block=BLOCK):
        """Stage the program and the transfer file; enter it as a launcher does."""
        at, sectors = STAGED[who]
        place(m, at, self.file[who].ljust(sectors * 2048, b'\0'))
        header = bytearray(self.file['transfer'][:0x2000])
        struct.pack_into('<II', header, 16, at, sectors)
        place(m, block, bytes(header) + (sector or self.file['transfer'][0x2000:].ljust(2048, b'\0')))
        m.sr, m.pr, m.pc = 0x400000F0, 0, block + 0x2000

    def through_stub(self, m, block=BLOCK):
        m.log = []
        m.go({block + 0x2004}, 5000)
        log, m.log = m.log, None
        assert m.pr == block + 0x2004 and m.sr & 0xF0 == 0xF0
        return log

    def transfer(self, m, who):
        m.rte = False
        m.go({0xAC010000})
        assert m.rte and m.vbr == m.r[15] == 0x8C00F400
        now = m.ram[0x10000:0x10000 + len(self.file[who])]
        return [i for i, (a, b) in enumerate(zip(now, self.file[who])) if a != b]

    def leaving(self, m, who):
        """The program's exit routine, with the flag its launcher set."""
        keep = bytes(m.ram[:0x10000]), m.r[:], m.sr, m.pr, m.pc
        m.ram[FLAG - 0x8C000000], m.ram[FLAG + 2 - 0x8C000000] = 1, 0
        m.sr, m.pc, m.pr, m.r[15] = 0x400000F0, LEAVE[who][0], 0x8C010000, 0x8C00F300
        m.go({PAGE, FIRMWARE}, 1000)
        end = ('return page' if m.pc == PAGE else 'firmware', m.r[4])
        m.ram[:0x10000], m.r, m.sr, m.pr, m.pc = keep
        return end


def chain(c, block=BLOCK):
    m = c.start()
    print('launcher: route made at its first GD call')
    for who in ('intro', 'game'):
        c.stage(m, who, c.sector(), block)
        log = c.through_stub(m, block)
        changed = c.transfer(m, who)
        at = LEAVE[who][1]
        assert word(m, 0x8C010000 + at) == c.exports
        rest = [i for i in changed if not at <= i < at + 4]
        assert word(m, c.region + 0x530) == 0 and not c.bound(m)
        c.begin(m, who)
        assert c.bound(m) and m.ram[0x4000:0x6F00] == c.resident[:0x2F00]
        end = c.leaving(m, who)
        assert end == ('return page', 1)
        print('%s: %d words written by the stub; route made again; %d other bytes differ from the file '
              '(its context block); leaving ends on the %s, R4=%d' % ((who, len(log), len(rest)) + end))


def moved(c):
    chain(c, 0x8CFD8800)


def plain(c):
    """No hook: nothing is changed, no program gets a route, the firmware is called."""
    m = c.start()
    for who in ('intro', 'game'):
        c.stage(m, who)
        m.go({BLOCK + 0x2004}, 10)
        c.transfer(m, who)
        before = bytes(m.ram[0xF400:0x10000])
        c.begin(m, who)
        assert not c.bound(m) and word(m, 0x8C00F65C) == ROLES[who][3]
        end = c.leaving(m, who)
        assert end == ('firmware', 3)
        print('%s without the hook: no route, table as the program made it; leaving ends in the %s, R4=%d'
              % ((who,) + end))


def rows(c):
    """A wrong role is never installed; the program is only staged, not copied by the transfer."""
    for who in ('intro', 'game'):
        good, other = ROLES[who], ROLES['game' if who == 'intro' else 'intro']
        cases = [(n, tuple(v + 4 * (i == j) for j, v in enumerate(good)))
                 for i, n in enumerate(('vector', 'normal', 'fpu', 'original'))]
        cases += [('the other program\'s row', other), ('the launcher\'s row', ROLES['launcher'])]
        for name, wrong in cases:
            m = c.start()
            c.stage(m, who, c.sector([STAGED[who] + wrong + (0, 0)]))
            c.through_stub(m)
            place(m, 0x8C010000, c.file[who])       # as the transfer's copy leaves it
            m.sr = 0x40000000
            m.call(INSTALL[who], 0, 0, stack=0x8C00F300)
            table = bytes(m.ram[0xF400:0x10000])
            m.sr = 0x40000000
            m.call(ENTRY, 0, 0, 0, 3, stack=0x8C00F300)
            made = c.bound(m)
            assert made == (name == 'fpu'), (who, name, made)
            assert made or table == bytes(m.ram[0xF400:0x10000])
            print('%s, %s wrong by 4 or swapped: %s' % (who, name, 'route made (the live word is the other role)'
                                                       if made else 'no route, table unchanged'))


def refuse(c):
    e, r = 0x8C006FB8, 0x8C006FE0
    intro = STAGED['intro'] + ROLES['intro'] + (LEAVE['intro'][1], 0)
    game = STAGED['game'] + ROLES['game'] + (LEAVE['game'][1], 0)
    cases = [('wrong magic in the parameter block', None, dict(magic=b'KPH1')), ('no rows', None, dict(count=0)),
             ('five rows', None, dict(count=5)), ('no row for this program', None, dict(rows=[game])),
             ('the right place, another size', None, dict(rows=[(intro[0], intro[1] + 1) + intro[2:]])),
             ('exports not on a word', (0x8C004024, e + 1), {}), ('exports above', (0x8C004024, 0x8C010000), {}),
             ('exports below', (0x8C004024, 0x8C003FFC), {}), ('exports of another kind', (e, 0), {}),
             ('exports of another version', (e + 4, 2), {}), ('exports of another size', (e + 8, 24), {}),
             ('region cell outside', (e + 16, 0x0C000000), {}), ('region outside', (word(c.start(), e + 16), 0x8C010000), {}),
             ('region not on a line', (word(c.start(), e + 16), r + 4), {}), ('no source words', (r + 16, 0), {})]
    for name, change, block in cases:
        m = c.start()
        if change:
            poke(m, *change)
        c.stage(m, 'intro', c.sector(**block))
        before = bytes(m.ram)
        assert c.through_stub(m) == [] and bytes(m.ram) == before, name
        print('refused, nothing written: ' + name)
    m = c.start()
    c.stage(m, 'intro', c.sector([intro[:6] + (intro[6] - 4, 0)]))
    log = c.through_stub(m)
    assert len(log) == 9 and word(m, STAGED['intro'][0] + LEAVE['intro'][1]) == FLAG
    print('a wrong exit word offset: the route words are written, the program is not')


PARTS = dict(chain=chain, moved=moved, plain=plain, rows=rows, refuse=refuse)


def main():
    c = Chain(sys.argv[1])
    print('stub %d bytes of %d' % (len(c.stub), tool.LIMIT))
    for name in sys.argv[2:] or PARTS:
        print('== ' + name)
        PARTS[name](c)
    print('PASS')


if __name__ == '__main__':
    main()
