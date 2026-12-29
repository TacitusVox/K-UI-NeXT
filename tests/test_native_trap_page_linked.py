#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""TOY_TRAP_PAGE as linked: the page in place of a silent restart.

usage: test_native_trap_page_linked.py BUILD [PROGRAM...]

BUILD holds resident-sci.elf. The low part's own disc call puts the jump and
the two user breaks in place. Then, on tests/sh4_mini.py, with marked
registers: a jump to the system return at AC000010; and for each PROGRAM (a
game's 1ST_READ.BIN, not in the repository) an exception, an interrupt nobody
handles, and a call through an empty pointer, each through the program's own
entry, dispatcher and default handler. The page's lines are read as they are
drawn and must hold the game's own state.
"""
import struct
import sys
from pathlib import Path

sys.path[:0] = [str(Path(__file__).resolve().parent)]
import sh4_mini  # noqa: E402

M32 = 0xFFFFFFFF
VBR = 0x8C00F400
COMMON = struct.pack('<3I', 0x4F3361F6, 0x4F224F43, 0x4F234F13)


class Machine(sh4_mini.Machine):
    """And the control registers and the FPU's moves of an exception entry."""

    def __init__(self):
        super().__init__()
        self.c = dict(sr=0x40000000, gbr=0x8C012340, vbr=VBR, ssr=0, spc=0, dbr=0, sgr=0)
        self.s = dict(fpul=0, fpscr=0x40001)
        self.f = list(range(0x3F800000, 0x3F800020))

        self.io = {0xFFC00010: 0xFF}           # the CPU's own registers

    def read(self, address, width):
        return self.io.get(address, 0) if address >> 24 == 0xFF else super().read(address, width)

    def write(self, address, value, width):
        if address >> 24 == 0xFF:
            self.io[address] = value & (1 << 8 * width) - 1
        else:
            super().write(address, value, width)

    def _execute(self, op, in_slot):
        n, m, low, r = op >> 8 & 15, op >> 4 & 15, op & 0xFF, self.r
        ctl = {0: 'sr', 1: 'gbr', 2: 'vbr', 3: 'ssr', 4: 'spc'}
        if op >> 12 == 0 and op & 15 == 2 and m in ctl:  # stc
            r[n] = self.c[ctl[m]]
        elif op >> 12 == 0 and low == 0xFA:
            r[n] = self.c['dbr']
        elif op >> 12 == 4 and op & 15 == 14 and m in ctl:  # ldc
            self.c[ctl[m]] = r[n]
        elif op >> 12 == 4 and low == 0xFA:
            self.c['dbr'] = r[n]
        elif op >> 12 == 4 and op & 15 == 3 and m in ctl:  # stc.l @-Rn
            r[n] = r[n] - 4 & M32
            self.write(r[n], self.c[ctl[m]], 4)
        elif op >> 12 == 4 and op & 15 == 7 and m in ctl:  # ldc.l @Rm+
            self.c[ctl[m]] = self.read(r[n], 4)
            r[n] = r[n] + 4 & M32
        elif op >> 12 == 4 and low in (0x52, 0x62):
            r[n] = r[n] - 4 & M32
            self.write(r[n], self.s['fpul' if low == 0x52 else 'fpscr'], 4)
        elif op >> 12 == 4 and low in (0x56, 0x66):
            self.s['fpul' if low == 0x56 else 'fpscr'] = self.read(r[n], 4)
            r[n] = r[n] + 4 & M32
        elif op >> 12 == 4 and low in (0x5A, 0x6A):
            self.s['fpul' if low == 0x5A else 'fpscr'] = r[n]
        elif op >> 12 == 4 and low in (0x02, 0x12):  # sts.l mach/macl
            r[n] = r[n] - 4 & M32
            self.write(r[n], self.macl if low == 0x12 else self.mach, 4)
        elif op >> 12 == 4 and low in (0x06, 0x16):
            setattr(self, 'macl' if low == 0x16 else 'mach', self.read(r[n], 4))
            r[n] = r[n] + 4 & M32
        elif op == 0xFBFD:  # frchg
            self.f = self.f[16:] + self.f[:16]
        elif op >> 12 == 15 and op & 15 == 11:  # fmov.s FRm,@-Rn
            r[n] = r[n] - 4 & M32
            self.write(r[n], self.f[m], 4)
        elif op >> 12 == 15 and op & 15 == 9:  # fmov.s @Rm+,FRn
            self.f[n] = self.read(r[m], 4)
            r[m] = r[m] + 4 & M32
        else:
            super()._execute(op, in_slot)


def need(ok, what):
    if not ok:
        sys.exit('FAIL the trap page, linked: ' + what)


def installed(build, program):
    m = Machine()
    path = str(Path(build) / 'resident-sci.elf')
    m.load_elf(path)
    low = sh4_mini.Machine.symbols(path)
    m.map(0x8C007E80, bytes(0x180))            # the low part's stack
    m.map(0xAC000000, bytes(0x100))            # the system's low words
    m.map(VBR, bytes(0x800))
    m.map(0x8CD00000, b''.join(struct.pack('<I', 0x5A000000 + i) for i in range(0x4000)))  # the region
    m.map(0x8CC00000, bytes(0x1000))           # the game's stack
    m.map(0xA05F8000, bytes(0x200)); m.map(0xA5000000, bytes(640 * 480 * 2))
    if program:
        m.map(0x8C010000, program)
    m.write(low['_kui_retail_async_region_storage'], 0x8CD00000, 4)
    m.write(low['_kui_retail_hook_source'], 1, 4)
    # Six requests, by the dispatcher's own first steps.
    m.map(0x8CB00000, struct.pack('<18I', *range(1000, 1018)))
    for i in range(6):
        for k in range(16):
            m.r[k] = 0
        m.r[4], m.r[5], m.r[6], m.r[7], m.r[15] = 0x11, 0x8CB00000 + 12 * i, 0, 0, 0x8C007F80
        m.pr, m.pc = m.RETURN, low['_kui_retail_resident_dispatch']
        for _ in range(2000):
            if m.read(low['_trap_count'], 4) == i + 2 and m.read(low['_trap_calls'] + 16 * ((i + 1) % 4) + 12, 4) == 1002 + 3 * i:
                break
            m.step()
        else:
            need(False, 'request %d was not kept' % i)
    need([m.read(a, 4) for a in (0xAC000010, 0xAC000014, 0xAC000018)] ==
         [0xD00140FA, 0x0009402B, low['_kui_native_trap_entry']], 'the jump at AC000010')
    b = 0xFF200000
    need((m.read(b, 4), m.read(b + 4, 1), m.read(b + 8, 2), m.read(b + 12, 4), m.read(b + 16, 1), m.read(b + 20, 2),
          m.read(b + 32, 2), m.read(0xFFC00010, 1)) == (0, 13, 0x14, 0xA0000000, 5, 0x14, 0, 0xFE), 'the user breaks')
    shown = struct.unpack('<14I', m.bytes_at(low['_trap_display'], 56))
    need(shown[0] >> 24 == 0x5A and all(shown[i] == shown[0] + i for i in range(14)), "the video mode is the region's own copy")
    # The region goes, as a game that takes the memory back would have it.
    for i in range(0, 0x10000, 4):
        m.write(0x8CD00000 + i, 0, 4)
    return m, low


def page(m, low):
    """Run on until the page stands; its lines."""
    lines, line, left = [], low['_retail_display_line'], 6_000_000
    while left:
        if m.pc == line:
            text, a = b'', m.r[4]
            while m.read(a, 1):
                text += bytes([m.read(a, 1)])
                a += 1
            lines.append(text.decode())
            if 'GAME CRASH' in lines and len(lines) - lines.index('GAME CRASH') == 15:
                left = 100_000                 # the last line's drawing, then nothing more
        m.step()
        left -= 1
    need(low['_kui_native_trap_page'] <= m.pc < low['_kui_native_trap_page'] + 0x200, 'the page does not stand')
    return lines


def main():
    build, programs = sys.argv[1], sys.argv[2:]
    cases = [(None, None, 'jump')]
    for p in programs:
        cases += [(Path(p).read_bytes(), p, kind) for kind in ('exception', 'interrupt', 'empty pointer')]
    for data, name, kind in cases:
        m, low = installed(build, data)
        marks = [0x11110000 + n for n in range(15)] + [0x8CC00F00]
        for i in range(20):
            m.write(0x8CC00F00 + 4 * i, 0x77000000 + i, 4)
        m.r[:16] = marks
        m.pr = 0x8C0ABCDE
        event = 0
        if data:
            at = data.find(COMMON)
            need(at >= 0 and data.count(COMMON) == 1, "the program's dispatcher")
            common = 0x8C010000 + at
            # As the program's set-up does: two entries, each slot the default.
            for offset, back in ((0x100, 0x68), (0x400, 0x68), (0x600, 0x34)):
                for i in range(0, 0x34, 4):
                    m.write(VBR + offset + i, m.read(common - back + i, 4), 4)
            default = common + 0x2E0
            for event in range(0x40, 0x820, 0x20):
                m.write(VBR + 0x200 + (event - 0x200 >> 3), default, 4)
            event = {'exception': 0xE0, 'interrupt': 0x4E0, 'empty pointer': 0x1E0}[kind]
            m.write(0xFF000024 if kind != 'interrupt' else 0xFF000028, event, 4)
            m.write(0xFF00000C, 0x13572468, 4)
            m.c.update(ssr=0x60000000, spc=0 if event == 0x1E0 else 0x8C0AAAA2, sgr=m.r[15], sr=0x70000000)
            m.pc = VBR + (0x600 if kind == 'interrupt' else 0x100)
        else:
            m.c.update(ssr=0x60000000, spc=0x8C0AAAA2, sr=0x70000000)
            m.pc = 0xAC000010
        spc = m.c['spc']
        lines = page(m, low)
        i = lines.index('GAME CRASH') if 'GAME CRASH' in lines else -1
        need(i >= 0, '%s: no page: %r' % (kind, lines))
        rows = [[int(x, 16) for x in l.split()] for l in lines[i + 1:]]
        need(len(rows) == 14 and len(lines) <= 18, '%s: %d rows' % (kind, len(rows)))
        if data:
            need(rows[0][0] == event and rows[0][3] == 0x13572468, '%s: the event %08X' % (kind, rows[0][0]))
        need(rows[0][4] == 7, 'the count of requests')
        need(rows[1] == [spc, 0x8C0ABCDE, 0x8CC00F00, 0x60000000, 0x8C012340], '%s: %s' % (kind, ['%08X' % x for x in rows[1]]))
        need(rows[2] + rows[3] + rows[4] == marks[:15], '%s: the registers' % kind)
        need(rows[6:10] == [[0x11] + [1000 + 3 * k + j for j in range(3)] for k in range(2, 6)], '%s: the requests %r' % (kind, rows[6:10]))
        need(sum(rows[10:], []) == [0x77000000 + k for k in range(20)], '%s: the stack' % kind)
        need(m.c['sr'] & 0x100000F0 == 0x100000F0, '%s: interrupts open' % kind)
        print('  %s%s: the page, with the game\'s own registers, caller, stack and last four requests'
              % (kind, ' in %s' % Path(name).parent.name if name else ' to AC000010'))
    print('PASS the trap page, linked: %d ways' % len(cases))


if __name__ == '__main__':
    main()
