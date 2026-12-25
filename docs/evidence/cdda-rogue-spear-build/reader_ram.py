# SPDX-License-Identifier: GPL-3.0-only
"""For installer.py and relaunch.py: tests/sh4_mini.py's interpreter with what the reader's install code needs besides,
and the reader's words in the program."""
import struct
from pathlib import Path
import sh4_mini
from sh4_mini import Fault, M32

LOAD, SIZE = 0x8C010000, 3215524
SLOT, TARGET, CALL, RET = 0x8C212BAC, 0x8C2F90A4, 0x8C212A98, 0x8C212A9E
LEASE, LEASE_END = 0x8C3D9500, 0x8C420500
SHA = 'd9211e593ed376aa9f655b22069fffdeb884e29223afba2e0180bd07e881121d'


class Machine(sh4_mini.Machine):
    """The interpreter with the control registers this path uses, and plain storage for the console's registers."""
    def __init__(self):
        super().__init__()
        self.sr, self.gbr, self.vbr, self.regs = 0x600000F0, 0x8C00F000, 0x8C00F400, {}
        self.stubs, self.seen, self.program_writes = {}, [], {}

    def io(self, address):
        return address >= 0xE0000000 or 0xA0000000 <= address < 0xA8000000 or 0x00000000 <= address < 0x08000000

    def read(self, address, width):
        address &= M32
        if self.io(address):
            return self.regs.get(address, 0) & ((1 << 8 * width) - 1)
        return super().read(address, width)

    def write(self, address, value, width):
        address &= M32
        if self.io(address):
            self.regs[address] = value
            return
        p = 0x80000000 | address & 0x1FFFFFFF
        if LOAD <= p < LOAD + SIZE:
            self.program_writes.setdefault(p & ~3, self.pc)
        super().write(address, value, width)

    def _execute(self, op, in_slot):
        n, low, r = op >> 8 & 15, op & 0xFF, self.r
        if op >> 12 == 0 and low in (0x02, 0x12, 0x22):
            r[n] = (self.sr | self.t, self.gbr, self.vbr)[low >> 4]
        elif op >> 12 == 4 and low in (0x0E, 0x1E, 0x2E):
            if low == 0x0E:
                self.sr, self.t = r[n], r[n] & 1
            elif low == 0x1E:
                self.gbr = r[n]
            else:
                self.vbr = r[n]
        elif op >> 12 == 4 and low in (0x13, 0x03, 0x02, 0x12):
            r[n] = (r[n] - 4) & M32
            self.write(r[n], {0x13: self.gbr, 0x03: self.sr | self.t, 0x02: self.mach, 0x12: self.macl}[low], 4)
        elif op >> 12 == 4 and low in (0x17, 0x07, 0x06, 0x16):
            v = self.read(r[n], 4)
            r[n] = (r[n] + 4) & M32
            if low == 0x17:
                self.gbr = v
            elif low == 0x07:
                self.sr, self.t = v, v & 1
            elif low == 0x06:
                self.mach = v
            else:
                self.macl = v
        elif op >> 12 == 4 and low in (0x0A, 0x1A):
            if low == 0x0A:
                self.mach = r[n]
            else:
                self.macl = r[n]
        elif op >> 12 == 3 and op & 15 in (5, 13):
            a, b = r[n], r[op >> 4 & 15]
            if op & 15 == 13:
                a, b = a - (a >> 31 << 32), b - (b >> 31 << 32)
            v = a * b & (1 << 64) - 1
            self.mach, self.macl = v >> 32, v & M32
        else:
            super()._execute(op, in_slot)

    def step(self):
        if self.pc in self.stubs:
            self.seen.append(self.pc)
            value = self.stubs[self.pc](self)
            if value is not None:
                self.r[0] = value
            self.pc = self.pr
            return
        super().step()


def ram(m, address, data=None, count=0):
    if data is None:
        return bytes(m.bytes_at(address, count))
    store, at = m._find(address, len(data))
    store[at:at + len(data)] = data


def load(m, elf):
    image = Path(elf).read_bytes()
    phoff, = struct.unpack_from('<I', image, 28)
    size, count = struct.unpack_from('<HH', image, 42)
    for i in range(count):
        kind, offset, vaddr, _, filesz, memsz = struct.unpack_from('<IIIIII', image, phoff + i * size)
        if kind == 1 and memsz:
            ram(m, vaddr, image[offset:offset + filesz] + bytes(memsz - filesz))


def words(*v):
    return struct.pack('<%dI' % len(v), *v)


def word(m, address):
    return struct.unpack('<I', ram(m, address, count=4))[0]


def carry_list(image):
    """The carry routine's list, read from the program in memory as the routine reads it: {(address, words)}."""
    code = image[0x6A0:0x740]
    at = next(i for i in range(0, 160, 4) if struct.unpack_from('<I', code, i)[0] == LOAD) + 4
    entries = []
    while struct.unpack_from('<I', code, at)[0]:
        entries.append((0x8C0106A0 + at, *struct.unpack_from('<II', code, at)))
        at += 8
    return entries


def worker_check(m, build, nm):
    """The worker's own check of the words it wrote (installed_hooks_valid), run where the stage put the worker."""
    sym = sh4_mini.Machine.symbols(str(build / 'native-worker.elf'), nm)
    place = lambda name: LEASE + (sym[name] & 0x1FFFFFFF) - (sym['_kui_vmu_native_worker_exports'] & 0x1FFFFFFF)
    count, at = word(m, place('_hook_witness_count')), place('_hook_witness')
    rows = [struct.unpack('<III', ram(m, at + 12 * i, count=12)) for i in range(count)]
    wrong = [a for a, value, mask in rows if word(m, a & 0x1FFFFFFF | 0x80000000) & mask != value]
    return m.call(place('_installed_hooks_valid'), stack=0x8CFE0000) & 0xFF, [r[0] for r in rows], wrong
