#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Can a Windows CE program of the disc play a CD track, and which one?

usage: python3 -I ce_play.py <program.EXE> [<program.EXE> ...]

A Windows CE game plays a CD track by sending the disc driver a control
code with DeviceIoControl: 25020 with {first track, last track, repeats}
(docs/wince-cdda-ducati-repeat-test.md), 24008 stop, 2400C pause, 24010
carry on, 24028 volume. DeviceIoControl is number 179 of COREDLL and
CreateFileW, which opens the driver, is number 168. For each program the
script prints whether it imports the two, whether it names the driver
(CDROM0), which of the codes it loads, and, for the play code, every place
that asks for a track together with the track number that a straight read
of the code gives. "Number 0" means the track played last: DC.EXE's play
routine then takes the number it kept (read by eye). A program that does
not import DeviceIoControl cannot send any code itself.

Prints addresses, numbers and names of imports only.
"""
import struct
import sys
import zlib

CODES = {0x25020: 'play tracks', 0x24008: 'stop', 0x2400C: 'pause',
         0x24010: 'carry on', 0x24028: 'volume'}


class Exe:
    def __init__(self, path):
        raw = open(path, 'rb').read()
        self.crc, self.length = zlib.crc32(raw), len(raw)
        pe = struct.unpack_from('<I', raw, 0x3C)[0]
        if raw[pe:pe + 4] != b'PE\0\0':
            raise ValueError('not a Windows CE program')
        opt = pe + 24
        self.base = struct.unpack_from('<I', raw, opt + 28)[0]
        count, = struct.unpack_from('<H', raw, pe + 6)
        first = opt + struct.unpack_from('<H', raw, pe + 20)[0]
        rows = [struct.unpack_from('<8sIIII', raw, first + 40 * i)
                for i in range(count)]
        self.mem = bytearray(max(va + max(vs, rs) for n, vs, va, rs, o in rows))
        for name, vs, va, rs, o in rows:
            part = raw[o:o + rs]
            self.mem[va:va + len(part)] = part
        self.text = [(self.base + va, self.base + va + rs)
                     for name, vs, va, rs, o in rows
                     if name.rstrip(b'\0') == b'.text'][0]
        self.imports = self.read_imports(
            struct.unpack_from('<I', raw, opt + 96 + 8)[0])
        # .pdata: one 8-byte row for each routine, its start first.
        rva, size = struct.unpack_from('<II', raw, opt + 96 + 3 * 8)
        self.starts = sorted({self.w(self.base + rva + k)
                              for k in range(0, size, 8)} - {0, None})

    def read_imports(self, rva):
        out = {}
        while rva:
            names, _, _, dll, slots = struct.unpack_from('<5I', self.mem, rva)
            if not dll:
                break
            dll = self.text_at(dll)
            k = 0
            while True:
                v, = struct.unpack_from('<I', self.mem, (names or slots) + 4 * k)
                if not v:
                    break
                out[(dll, v & 0xFFFF if v >> 31 else self.text_at(v + 2))] = (
                    self.base + slots + 4 * k)
                k += 1
            rva += 20
        return out

    def text_at(self, rva):
        return self.mem[rva:self.mem.index(0, rva)].decode('latin1')

    def h(self, a):
        return struct.unpack_from('<H', self.mem, a - self.base)[0]

    def w(self, a):
        k = a - self.base
        return (struct.unpack_from('<I', self.mem, k)[0]
                if 0 <= k <= len(self.mem) - 4 else None)

    def literal(self, pc):
        return self.w((pc & ~3) + 4 + (self.h(pc) & 0xFF) * 4)

    def loads(self, value):
        return [pc for pc in range(self.text[0], self.text[1], 2)
                if self.h(pc) & 0xF000 == 0xD000 and self.literal(pc) == value]

    def routine(self, pc):
        return max(s for s in self.starts if s <= pc)

    def calls(self, target):
        """Relative calls and loads of a routine's address."""
        out = []
        for pc in range(self.text[0], self.text[1], 2):
            op = self.h(pc)
            if op & 0xF000 == 0xB000:
                d = (op & 0xFFF) - (0x1000 if op & 0x800 else 0)
                if pc + 4 + d * 2 == target:
                    out.append(pc)
        return out + self.loads(target)

    def r5_at(self, call):
        """The number in r5 when the call runs, read straight through from
        the routine's start: constants, copies, and words kept in memory.
        A call clobbers r0 to r7; a register changed any other way is
        unknown."""
        reg, cell = {}, {}

        def step(pc):
            op = self.h(pc)
            n, m, kind = (op >> 8) & 15, (op >> 4) & 15, op & 0xF00F
            if op & 0xF000 == 0xE000:
                reg[n] = op & 0xFF
            elif op & 0xF000 == 0xD000:
                reg[n] = self.literal(pc)
            elif kind == 0x6003:
                reg[n] = reg.get(m)
            elif kind == 0x6002:
                reg[n] = cell.get(reg.get(m))
            elif kind == 0x2002:
                if reg.get(n) is not None:
                    cell[reg[n]] = reg.get(m)
            elif op & 0xF000 in (0x0000, 0x3000, 0x5000, 0x6000, 0x7000,
                                 0x9000) or kind in (0x2009, 0x200A, 0x200B):
                reg[n] = None
        pc = self.routine(call)
        while pc <= call:
            op = self.h(pc)
            if op & 0xF000 == 0xB000 or op & 0xF0FF == 0x400B:
                step(pc + 2)
                if pc == call:
                    break
                for k in range(8):
                    reg[k] = None
                pc += 4
                continue
            step(pc)
            pc += 2
        return reg.get(5), [a for a, v in cell.items() if v == reg.get(5)]


def report(path):
    x = Exe(path)
    print('%s: %d bytes, CRC-32 %08X' % (
        path.replace('\\', '/').rsplit('/', 1)[-1], x.length, x.crc))
    send = x.imports.get(('COREDLL.dll', 179))
    print('  imports DeviceIoControl: %s; CreateFileW: %s; names CDROM0: %s' % (
        'yes' if send else 'no',
        'yes' if ('COREDLL.dll', 168) in x.imports else 'no',
        'yes' if 'CDROM0'.encode('utf-16le') in bytes(x.mem) else 'no'))
    for code, what in CODES.items():
        at = x.loads(code)
        if at and send:
            print('  code %05X (%s) loaded at %s' % (
                code, what, ' '.join('%08X' % a for a in at)))
    if not send:
        print('  RESULT: it cannot send the disc driver any code')
        return
    for at in x.loads(0x25020):
        start = x.routine(at)
        calls = x.calls(start)
        print('  play code at %08X, routine %08X, called at %s' % (
            at, start, ' '.join('%08X' % c for c in calls) or 'no place'))
        for c in calls:
            number, cells = x.r5_at(c)
            if number is None:
                what = 'not a constant'
            elif number == 0:
                what = 'number 0'
            else:
                what = 'track %d' % number
                for a in cells:
                    what += (', kept in the word at %08X, whose address the '
                             'program loads %d time(s)' % (a, len(x.loads(a))))
            print('    call %08X in routine %08X: %s' % (
                c, x.routine(c), what))


if __name__ == '__main__':
    if len(sys.argv) < 2:
        sys.exit(__doc__)
    for name in sys.argv[1:]:
        report(name)
