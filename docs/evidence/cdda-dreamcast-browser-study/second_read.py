#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""The second reader's own search of the browser, by other means.

usage: python3 -I second_read.py GAMES/1440-*/1ST_READ.BIN

play_callers.py goes from the drive back to the program and follows names.
This goes the other way and trusts no name:

1. Which words of the file hold the firmware's drive vector, at any byte
   and in any memory view? Does any hold a drive register?
2. Does anything hold or branch to the five entry points that play, pause
   or carry on a CD track? Words are looked for at any byte, in any view,
   up to four bytes off, and as an offset from the program's start.
   Branches of every kind are looked for at every halfword, code or not.
   A relative call goes by a distance in a register: every number that is
   loaded into that register shortly before is tried.
   Two file calls of the same library, which the browser's launcher uses,
   are the control.
3. A walk that starts at every aligned word of the file that could be an
   address in it. It follows every branch, and every entry of every jump
   table (300 of them, however long the table is). It reaches far more
   than the program can. Does it reach one of the five?
4. Are the five what they are said to be? The library's own entry points
   are run in the repository's small SH-4 interpreter (tests/sh4_mini.py),
   with a stub in place of the firmware's drive call that writes down the
   command it gets.

It prints addresses, counts and command numbers only.
"""
import os
import struct
import sys

sys.dont_write_bytecode = True
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, '..', '..', '..', 'tests'))
from sh4_mini import Fault, Machine  # noqa: E402

BASE = 0x8C010000
VIEWS = (0x00000000, 0x20000000, 0x60000000, 0x80000000, 0xA0000000,
         0xC0000000)
PLAY = {0x8C19F808: 'play by track', 0x8C19F820: 'play by sector',
        0x8C19F838: 'pause', 0x8C19F850: 'pause', 0x8C19F872: 'carry on'}
CONTROL = {0x8C19EE78: 'control: size', 0x8C19EF6A: 'control: read'}
STUB = 0x8C00E000


def signed(value, bits):
    return value - (1 << bits) if value >> (bits - 1) & 1 else value


def instruction(op):
    """Is this halfword an SH-4 instruction? Rejects only clear nonsense."""
    top, low, byte = op >> 12, op & 15, op & 255
    if top == 0:
        return (low in (4, 5, 6, 7, 12, 13, 14, 15) or
                byte in (0x02, 0x12, 0x22, 0x32, 0x42, 0x03, 0x23, 0x83,
                         0x93, 0xA3, 0xB3, 0xC3, 0x0A, 0x1A, 0x2A, 0x3A,
                         0x5A, 0x6A, 0xFA, 0x29) or
                byte & 0x8F == 0x82 or
                op in (0x0008, 0x0009, 0x000B, 0x0018, 0x0019, 0x001B,
                       0x0028, 0x002B, 0x0038, 0x0048, 0x0058))
    if top == 2:
        return low != 3
    if top == 3:
        return low not in (1, 9)
    if top == 4:
        return low in (12, 13, 15) or not (
            low in (4, 5) and byte > 0x25 or low == 9 and byte > 0x29 or
            low == 8 and byte > 0x28 or low == 10 and byte in (0x4A,) or
            low in (0, 1) and byte > 0x21 or low == 11 and byte > 0x2B)
    if top == 8:
        return op >> 8 & 15 in (0, 1, 4, 5, 8, 9, 11, 13, 15)
    return not (top == 15 and low == 15)


class Program:
    def __init__(self, path):
        with open(path, 'rb') as f:
            self.data = f.read()
        self.end = BASE + len(self.data)
        self.code = struct.unpack('<%dH' % (len(self.data) // 2),
                                  self.data[:len(self.data) & ~1])

    def half(self, a):
        return self.code[(a - BASE) // 2]

    def holders(self, value):
        out, key, at = [], struct.pack('<I', value & 0xFFFFFFFF), -1
        while True:
            at = self.data.find(key, at + 1)
            if at < 0:
                return out
            out.append(BASE + at)

    def branch(self, pc):
        """Where a branch with a fixed distance goes, or None."""
        op = self.half(pc)
        if op & 0xE000 == 0xA000:
            return pc + 4 + 2 * signed(op & 0xFFF, 12)
        if op & 0xFF00 in (0x8900, 0x8B00, 0x8D00, 0x8F00):
            return pc + 4 + 2 * signed(op & 0xFF, 8)
        return None

    def relative_calls(self):
        """Places in the whole file that could be a BSRF or BRAF, how many
        have a number loaded into their register in the 64 instructions
        before, and every place those numbers lead to."""
        places, loaded, lands = 0, 0, []
        for i, op in enumerate(self.code):
            if op & 0xF0DF != 0x0003:
                continue
            pc, reg, found = BASE + 2 * i, op >> 8 & 15, []
            places += 1
            for k in range(max(BASE, pc - 128), pc, 2):
                near = self.half(k)
                at = k + 4 + 2 * (near & 0xFF)
                if near & 0xFF00 == 0x9000 | reg << 8 and at < self.end - 1:
                    found.append(signed(self.half(at), 16))
                at = (k & ~3) + 4 + 4 * (near & 0xFF)
                if near & 0xFF00 == 0xD000 | reg << 8 and at < self.end - 3:
                    found.append(self.half(at) | self.half(at + 2) << 16)
            loaded += bool(found)
            lands += [pc + 4 + v & 0xFFFFFFFF for v in found]
        return places, loaded, lands

    def walk(self):
        words = struct.unpack('<%dI' % (len(self.data) // 4),
                              self.data[:len(self.data) & ~3])
        work = [BASE] + [w for w in set(words)
                         if BASE <= w < self.end and not w & 1]
        roots, seen, relative, tables = len(work), set(), 0, []
        while work:
            pc = work.pop()
            while BASE <= pc < self.end - 1 and pc not in seen:
                op = self.half(pc)
                if not instruction(op):
                    break
                seen.add(pc)
                to = self.branch(pc)
                if to is not None:
                    work.append(to)
                if op & 0xF0DF == 0x0003:       # BSRF, BRAF
                    relative += 1
                    to = self.table(pc)
                    if to:
                        tables.append(to)
                        work += [a for a in to if not a & 1]
                stop = (op & 0xF000 == 0xA000 or op in (0x000B, 0x002B) or
                        op & 0xF0FF in (0x402B, 0x0023))
                if stop and pc + 2 < self.end - 1:
                    seen.add(pc + 2)
                if stop:
                    break
                pc += 2
        return roots, seen, relative, tables

    def table(self, pc):
        """Every place a BRAF through a halfword table could land, with 300
        entries taken from the table's start; None if it is no such jump."""
        want, loaded = self.half(pc) >> 8 & 15, False
        for k in range(pc - 2, pc - 48, -2):
            op = self.half(k)
            if not loaded and op & 0xFF0F == 0x000D | want << 8:
                loaded = True
            elif loaded and op & 0xFF00 == 0xC700:       # MOVA
                start = (k & ~3) + 4 + 4 * (op & 0xFF)
                return [pc + 4 + signed(self.half(a), 16)
                        for a in range(start, min(start + 600,
                                                  self.end - 1), 2)]
        return None


class Drive(Machine):
    """The interpreter, with the few control registers the library reads
    and a stub that writes down each call of the firmware's drive vector."""
    sr, fpscr = 0x40000000, 0x00040001

    def _execute(self, op, in_slot):
        n = op >> 8 & 15
        if op & 0xF0FF == 0x0002:
            self.r[n] = self.sr
        elif op & 0xF0FF == 0x400E:
            self.sr = self.r[n]
        else:
            return super()._execute(op, in_slot)

    def step(self):
        if self.pc != STUB:
            return super().step()
        command, at, function = self.r[4], self.r[5], self.r[7]
        if function == 0:
            count = 4 if command in (20, 21) else 0
            self.asked.append((command, [self.read(at + 4 * i, 4)
                                         for i in range(count)]))
        self.r[0] = 1 if function == 0 else 0
        self.pc = self.pr


def run(program, entry, args, flag, first):
    """Call one of the library's entry points in the state its own start
    leaves: the two records, a free command slot, and the menu's bytes."""
    m = Drive()
    m.asked = []
    ram = bytearray(16 << 20)
    ram[0x10000:0x10000 + len(program.data)] = program.data
    struct.pack_into('<I', ram, 0xBC, STUB)
    m.map(0x8C000000, ram)
    record, slots, menu = 0x8CE00000, 0x8CE10000, 0x8C36FE04
    for at, value in ((0x8C21F624, 0x8C2198B0), (0x8C21FBBC, record),
                      (record + 12, 0x8C21AEC8), (record + 20, slots),
                      (record + 44, 0x10800), (slots, 0x8CE20000),
                      (0x8C36FE1C, menu), (menu, first << 16 | flag)):
        m.write(at, value, 4)
    try:
        m.call(entry, *args, stack=0x8CF00000)
    except Fault as fault:
        return 'stopped: %s' % fault
    return ', '.join(' '.join(['command %d' % c] + ['%X' % v for v in p])
                     for c, p in m.asked) or 'no command'


def main():
    p = Program(sys.argv[1])
    print('program of %d bytes' % len(p.data))
    print('1. the drive')
    at = sorted(a for v in VIEWS for a in p.holders(0x0C0000BC | v))
    print('  words that hold the drive vector: %d, from %08X to %08X'
          % (len(at), at[0], at[-1]))
    at = [a for v in (0, 0x80000000, 0xA0000000) for r in range(0x100)
          for a in p.holders(v | 0x005F7000 | r)]
    print('  words that hold a drive register: %d; at any other byte: %s'
          % (sum(a % 4 == 0 for a in at),
             ' '.join('%08X' % a for a in at if a % 4) or 'none'))
    print('2. the five entry points')
    into, both = {}, {**PLAY, **CONTROL}
    for i in range(len(p.code) - 2):
        to = p.branch(BASE + 2 * i)
        if to in both:
            into[to] = into.get(to, 0) + 1
    for entry, name in both.items():
        near = sum(len(p.holders((entry & 0x1FFFFFFF | v) + d))
                   for v in VIEWS for d in (-4, -2, 0, 1, 2, 4))
        print('  %08X %-14s words %d, as an offset %d, branches %d'
              % (entry, name, near, len(p.holders(entry - BASE)),
                 into.get(entry, 0)))
    places, loaded, lands = p.relative_calls()
    print('  relative calls in the whole file: %d places could be one, %d '
          'have a distance loaded before them, %d of those distances end '
          'within 24 bytes of one of the five'
          % (places, loaded,
             sum(any(abs(a - e) <= 24 for e in PLAY) for a in lands)))
    print('3. the walk')
    roots, seen, relative, tables = p.walk()
    print('  %d starts, %d halfwords reached of %d' % (roots, len(seen),
                                                       len(p.code)))
    print('  of the five entry points it reaches %d; of the two controls %d'
          % (sum(e in seen for e in PLAY), sum(e in seen for e in CONTROL)))
    print('  relative jumps in it: %d, of which %d go through a table; '
          'tables with an entry within 24 bytes of one of the five: %d'
          % (relative, len(tables),
             sum(any(abs(a - e) <= 24 for a in t for e in PLAY)
                 for t in tables)))
    print('4. the library\'s own entry points, run')
    for entry, args, flag, first in (
            (0x8C19F808, (4, 4, 1), 0, 0), (0x8C19F808, (4, 4, 1), 1, 4),
            (0x8C19F808, (4, 4, 1), 1, 6), (0x8C19F808, (5, 5, 1), 1, 6),
            (0x8C19F820, (0x7AB00, 0x7AC00, 1), 0, 0),
            (0x8C19F838, (), 0, 0)):
        print('  %08X(%s), menu flag %d, first track %d: %s'
              % (entry, ', '.join('%X' % a for a in args), flag, first,
                 run(p, entry, args, flag, first)))


if __name__ == '__main__':
    main()
