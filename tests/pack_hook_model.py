# SPDX-License-Identifier: GPL-3.0-only
"""A pack disc's hand-over on the PC: the delivered standalone New reader, the
prepared sector with K-UI's stub, and the programs, in tests/sh4_mini.py
(docs/pack-quake3-background-spec.md, 2.6 and 7).

The reader's own code makes the interrupt route here. No cache, interrupt,
disc or card is modelled. tests/test_pack_hook_stub.py gives it authored
programs, tests/test_pack_hook_original.py the owner's.
"""
import hashlib
import struct
from pathlib import Path

import make_pack_hook_stub as tool
from sh4_mini import M32, Fault, Machine

ROOT = Path(__file__).resolve().parents[1]
MODULE = ROOT / 'resources/distribution/apps/games/retail-native-standalone.kui'
MODULE_SHA = '0ea34d21fde40699c65683293d38d3f5da9267dcb8ae565603aa5972b7db93f0'
RESIDENT = (62220, 14012)               # the low resident in the module
FLAG, BLOCK = 0x8C0080FC, 0x8CFD0000    # the restart byte; the staged transfer file
ENTRY, CALLBACK, MENU, PAGE = 0x8C006C7C, 0x8C006D88, 0x8C006D4C, 0x8C00596C
SAVED_FIRMWARE, FIRMWARE = 0x8C007750, 0x8C00E0E0   # the second is a stand-in
BOUND, SOURCE = 0x53434931, 0x53524431
VBR, STACK, LOAD = 0x8C00F400, 0x8C00F300, 0x8C010000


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
            self.pushed.append(len(self.cache_ops))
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


def resident():
    module = MODULE.read_bytes()
    assert hashlib.sha256(module).hexdigest() == MODULE_SHA, 'another standalone New module'
    return module[RESIDENT[0]:sum(RESIDENT)]


def parameters(rows, magic=b'KPH2', count=None):
    """The block of the spec's 3.3: eight words a row."""
    block = magic + struct.pack('<3I', len(rows) if count is None else count, 0, 0)
    block += b''.join(struct.pack('<8I', *row) for row in rows)
    return block.ljust(144, b'\0')


class Hand:
    """A machine in which a launcher runs on the reader, and its hand-overs."""

    def __init__(self, roles, image=None, entry=ENTRY, callback=CALLBACK, firmware=SAVED_FIRMWARE):
        """roles: the launcher's vector, normal, fpu and original, as the stage publishes them.
        image: another reader's low resident, with its GD entry, its interrupt callback
        and the word that holds the firmware's menu entry."""
        self.resident, self.entry, self.callback = image or resident(), entry, callback
        m = self.m = SH4()
        place(m, 0x8C004000, self.resident)
        for i in range(16):
            poke(m, 0x8C007EA0 + 4 * i, 0x4B554947)
        self.exports = word(m, 0x8C004024)
        self.region = word(m, word(m, self.exports + 16))
        poke(m, self.region + 0x378, 1)     # the GD service is initialised
        for i, v in enumerate(roles):
            poke(m, self.region + 4 * i, v)
        poke(m, self.region + 0x534, roles[3])
        poke(m, self.region + 16, SOURCE)
        poke(m, 0x8C0000BC, entry)
        poke(m, 0x8C0000E0, MENU)
        poke(m, firmware, FIRMWARE)

    def first_call(self):
        """The program's first disc call (INIT), after which the reader may have a route."""
        self.m.sr = 0x40000000
        self.m.call(self.entry, 0, 0, 0, 3, stack=STACK)

    def bound(self):
        m = self.m
        return (word(m, self.region + 0x530) == BOUND and word(m, self.region + 0x538) == VBR and
                word(m, VBR + 0x25C) == word(m, VBR + 0x260) == self.callback)

    def stage(self, staged, program, transfer, sector=None, block=BLOCK, sectors=None):
        """Stage a program and the transfer file; stand where a launcher enters it."""
        m, count = self.m, (len(program) + 2047) // 2048
        place(m, staged, program.ljust(count * 2048, b'\0'))
        header = bytearray(transfer[:0x2000])
        struct.pack_into('<II', header, 16, staged, count if sectors is None else sectors)
        place(m, block, bytes(header) + (sector or transfer[0x2000:]).ljust(2048, b'\0'))
        m.sr, m.pr, m.pc = 0x400000F0, 0, block + 0x2000

    def through_stub(self, block=BLOCK):
        """To the transfer code's second instruction; the writes on the way."""
        m = self.m
        m.log, m.pushed, m.cache_ops = [], [], []
        m.go({block + 0x2004}, 5000)
        log, m.log = m.log, None
        assert m.pr == block + 0x2004 and m.sr & 0xF0 == 0xF0
        return log

    def writes(self, staged, roles, exit_word):
        """The ten writes of the spec's 3.4, in order."""
        r = self.region
        return [(r + 16, 0), *((r + 4 * i, v) for i, v in enumerate(roles)), (r + 0x530, 0), (r + 0x534, roles[3]),
                (r + 0x538, 0), (r + 16, SOURCE), (staged + exit_word, self.exports)]
