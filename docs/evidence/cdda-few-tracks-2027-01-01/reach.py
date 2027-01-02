#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Does anything in a program lead to the places that start a CD track?

usage: python3 -I reach.py PLAY_CALLERS PROGRAM [PROGRAM ..]
PLAY_CALLERS is ../cdda-dreamcast-browser-study/play_callers.py. It names the places that call the disc library's play
routines. This walks back from each of them: the routine around it, every place that names that routine, the routine around
that place, and so on. A place names a routine with a BSR, with a BSRF or BRAF whose offset is loaded just before, with a
literal that an instruction loads, or with a word in a table.

  used         the walk reaches the program's first routine, or a table of addresses
  not settled  routines lead to the call, but the walk reaches neither of the two
  NOT USED     nothing in the file names the routine around the call. In a game of one file the call is never made. In a
               game that loads further program parts, one of those may still make it.
Static reading: addresses and counts only, and no word on whether a player ever gets to that place."""
import collections
import os
import re
import struct
import subprocess
import sys

BASE = 0x8C010000
CONDITIONAL = (0x89, 0x8B, 0x8D, 0x8F)


def signed(v, bits):
    return v - (1 << bits) if v >> bits - 1 else v


class Program:
    def __init__(self, path):
        data = open(path, 'rb').read()
        self.n = len(data) & ~3
        self.half = struct.unpack('<%dH' % (self.n // 2), data[:self.n])
        self.word = struct.unpack('<%dI' % (self.n // 4), data[:self.n])
        self.refs, self.known, loaded = collections.defaultdict(list), {}, set()
        for i, op in enumerate(self.half):
            a = BASE + 2 * i
            if op >> 12 == 0xB:
                self.refs[a + 4 + 2 * signed(op & 0xFFF, 12)].append(('bsr', a))
            elif op >> 12 == 0xD:
                k = ((a & ~3) + 4 + 4 * (op & 255) - BASE) // 4
                if k < len(self.word):
                    loaded.add(k)
                    self.refs[self.inside(self.word[k])].append(('literal', a))
            elif op & 0xF0FF in (0x0003, 0x0023):               # BSRF, BRAF
                offset = self.register(i, op >> 8 & 15)
                if offset is not None:
                    self.refs[a + 4 + offset & 0xFFFFFFFF].append(('bsrf', a))
        for k, v in enumerate(self.word):
            if k not in loaded:
                self.refs[self.inside(v)].append(('table', BASE + 4 * k))
        del self.refs[0]

    def register(self, i, r):
        """the constant that the last load before halfword i put into register r"""
        for j in range(i - 1, max(-1, i - 40), -1):
            op, at = self.half[j], BASE + 2 * j
            if op >> 8 == 0xD0 | r:
                k = ((at & ~3) + 4 + 4 * (op & 255) - BASE) // 4
                return self.word[k] if k < len(self.word) else None
            if op >> 8 == 0x90 | r:
                k = (at + 4 + 2 * (op & 255) - BASE) // 2
                return signed(self.half[k], 16) if k < len(self.half) else None
        return None

    def inside(self, v):
        """v as a cached address, or 0 if it is not an address in the program"""
        if v >> 29 not in (0, 4, 5) or v & 1:
            return 0
        v = v & 0x1FFFFFFF | 0x80000000
        return v if BASE <= v < BASE + self.n else 0

    def op(self, a):
        i = (a - BASE) // 2
        return self.half[i] if 0 <= i < len(self.half) else 0x000B

    def ends(self, a):
        """nothing falls through the instruction at a and its delay slot: RTS, RTE, JMP, BRAF, BRA"""
        op = self.op(a)
        return op in (0x000B, 0x002B) or op & 0xF0FF in (0x402B, 0x0023) or op >> 12 == 0xA

    def target(self, a):
        """where a branch inside a routine goes; a BRA to a routine that is called elsewhere is a jump to it, not a branch"""
        op = self.op(a)
        if op >> 8 in CONDITIONAL:
            return a + 4 + 2 * signed(op & 255, 8)
        if op >> 12 == 0xA:
            t = a + 4 + 2 * signed(op & 0xFFF, 12)
            if not any(kind != 'table' for kind, _ in self.refs.get(t, ())):
                return t
        return None

    def routine(self, a):
        """every address tied to a by falling through and by branches, within 12 KB"""
        if a in self.known:
            return self.known[a]
        low, high, into = a - 0x3000, a + 0x3000, collections.defaultdict(list)
        for x in range(low, high, 2):
            if (t := self.target(x)) is not None:
                into[t].append(x)
        seen, todo = {a}, [a]
        while todo:
            x = todo.pop()
            near = [self.target(x), *into.get(x, ())]
            if self.ends(x) or not self.ends(x - 2):
                near.append(x + 2)
            if not self.ends(x - 4):
                near.append(x - 2)
            for y in near:
                if y is not None and low <= y < high and y not in seen:
                    seen.add(y)
                    todo.append(y)
        for x in seen:
            self.known[x] = seen
        return seen


def walk(program, place):
    todo, seen, tables = [(place, 0)], set(), 0
    while todo:
        a, depth = todo.pop(0)
        body = program.routine(a)
        if min(body) in seen:
            continue
        seen.add(min(body))
        if BASE in body:
            return 'used', f'reached from the first routine, {depth} calls down'
        named = [(kind, x) for t in body for kind, x in program.refs.get(t, ()) if x not in body]
        if not named and not depth:
            return 'NOT USED', f'nothing names the routine {min(body):08X} to {max(body):08X}'
        tables += sum(kind == 'table' for kind, _ in named)
        todo += [(x, depth + 1) for kind, x in named if kind != 'table' and depth < 14]
    if not tables:
        return 'not settled', f'{len(seen)} routines lead to it, and nothing names the last of them'
    return 'used', f'{len(seen)} routines lead to it, {tables} words in tables name them'


def main():
    for path in sys.argv[2:]:
        text = subprocess.run([sys.executable, '-I', sys.argv[1], path], capture_output=True, text=True, check=True).stdout
        places = []
        for line in re.findall(r'\(command 2[01]\), entry point \w+: used at ([^\n]+)', text):
            places += [x for x in re.findall(r'8C[0-9A-F]{6}', line) if x not in places]
        name = os.path.basename(path)
        if not places:
            print(f'{name}: no place that starts a CD track was found')
            continue
        program = Program(path)
        for x in places:
            print(f'{name}: {x}', *walk(program, int(x, 16)), sep=': ')


if __name__ == '__main__':
    main()
