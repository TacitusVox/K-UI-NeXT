#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Compare a sound DLL (dsound.dll or sndcore.dll) between two Windows CE kernels, function by function.

Two builds of one source place functions, constants and method tables
differently. This follows each named function of the reference in both kernels
together with everything it calls, and calls it the same only if every
instruction is equal and every constant and branch means the same: an equal
number, the same import (DLL and name or ordinal), the same function again, or
an address in the module's data or constant tables (those that moved are
listed). Ranges that differ anywhere in the module are listed too.

The C library's block functions jump through a table of 16 bytes among the code:
its bytes must be equal and the code each entry reaches is followed.

A method table is found by its content: --methods gives the reference RVAs of
its functions in slot order.

Kernels are private inputs; only addresses, sizes and hashes are printed.
Usage:
  wince_sound_build_compare.py REFERENCE.BIN KERNEL.BIN [--dll dsound.dll]
      [--functions 0x16e8,0x30c0,...] [--methods 0x19dc,0x1a90,...]
"""
import argparse
import collections
import difflib
from pathlib import Path
import struct
import sys

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / 'tools'))
from wince_cdda_worms_kernels import inventory  # noqa: E402

# World Party's functions that the CD music player calls, waits for or relies on
# (docs/evidence/world-party-sound-contracts-2026-10-15.md).
WORLD_PARTY = ('0x16e8,0x1a90,0x1a98,0x1ad4,0x1cc4,0x1d64,0x1e8c,0x1ff0,0x20a4,0x2b7c,0x2c68,0x2cb0,'
               '0x2e98,0x2f28,0x30c0,0x338c,0x39e8,0x3afc,0x47a0,0x48a4,0x49c4')


def signed(value, bits):
    return value - (1 << bits) if value >> (bits - 1) & 1 else value


class Code:
    """One module's .text as the kernel stores it."""

    def __init__(self, path, dll):
        rom = inventory(path, path.read_bytes())
        self.module = rom.modules[dll]
        text = self.module['sections'][0]
        self.base, self.span = self.module['nominal_virtual_base'], self.module['virtual_bytes']
        self.start, self.data_rva = text['rva'], self.module['sections'][1]['rva']
        self.raw = rom.address_read(text['data_address'], text['stored_bytes'])
        self.half = struct.unpack('<%dH' % (len(self.raw) // 2), self.raw)
        self.literals = set()
        for i, word in enumerate(self.half):
            if word >> 12 == 0xd:
                at = self.pc_long(self.start + 2 * i, word) - self.start
                if at + 4 <= len(self.raw):
                    self.literals |= {at // 2, at // 2 + 1}
            elif word >> 12 == 9:
                self.literals.add((self.pc_word(self.start + 2 * i, word) - self.start) // 2)
        self.tables = {}
        for i, word in enumerate(self.half):
            if word >> 12 == 0xd and i not in self.literals:
                table = self.table(i)
                if table is not None:
                    self.tables[table] = self.raw[table - self.start:table - self.start + 16]
        self.imports = self.read_imports()

    def table(self, i):
        """The RVA in .text that the mov.l at half-word i loads for a mov.b @(r0,Rm) just after it."""
        word = self.half[i]
        at = self.pc_long(self.start + 2 * i, word)
        if at - self.start + 4 > len(self.raw):
            return None
        rva, read = self.long(at) - self.base, 0x000c | (word >> 8 & 15) << 4
        if self.start <= rva < self.start + len(self.raw) and any(
                self.half[j] & 0xf0ff == read for j in range(i + 1, min(i + 7, len(self.half)))):
            return rva
        return None

    def jumps(self, rva):
        """The places a braf at rva reaches through such a table, in entry order; None without one."""
        register = self.at(rva) >> 8 & 15
        for at in range(rva - 2, max(rva - 0x60, self.start), -2):
            i = (at - self.start) // 2
            if self.half[i] >> 12 == 0xd and i not in self.literals and self.table(i) is not None:
                extended = 0x600c | register << 8 | register << 4  # extu.b Rn,Rn
                unsigned = any(self.at(k) == extended for k in range(at, rva, 2))
                return [rva + 4 + (entry if unsigned else signed(entry, 8)) for entry in self.tables[self.table(i)]]
        return None

    @staticmethod
    def pc_long(rva, word):
        return (rva & ~3) + 4 + (word & 255) * 4

    @staticmethod
    def pc_word(rva, word):
        return rva + 4 + (word & 255) * 2

    def at(self, rva):
        return self.half[(rva - self.start) // 2]

    def long(self, rva):
        return struct.unpack_from('<I', self.raw, rva - self.start)[0]

    def text(self, rva):
        return self.raw[rva - self.start:].split(b'\0')[0].decode('ascii')

    def read_imports(self):
        table, size = self.module['directories'][1]
        found = {}
        for entry in range(table, table + size, 20):
            names, _, _, dll, slots = struct.unpack_from('<5I', self.raw, entry - self.start)
            if not dll:
                break
            for i in range(4096):
                value = self.long(names + 4 * i)
                if not value:
                    break
                found[slots + 4 * i] = (self.text(dll).lower(),
                                        value & 0xffff if value >> 31 else self.text(value + 2))
        return found

    def inside(self, value):
        return self.base <= value < self.base + self.span

    def stream(self):
        """Instructions with their constants resolved; addresses of the module as one symbol."""
        out = []
        for i, word in enumerate(self.half):
            rva = self.start + 2 * i
            if i in self.literals:
                out.append('constant')
            elif word >> 12 == 0xd:
                at = self.pc_long(rva, word)
                value = self.long(at) if at - self.start + 4 <= len(self.raw) else None
                out.append('L%x:%s' % (word >> 8, 'module' if value is not None and self.inside(value) else value))
            elif word >> 12 == 9:
                at = (self.pc_word(rva, word) - self.start) // 2
                out.append('W%x:%s' % (word >> 8, self.half[at] if at < len(self.half) else None))
            elif word >> 12 in (0xa, 0xb):
                out.append('%x' % (word >> 12))
            elif word >> 8 in (0x89, 0x8b, 0x8d, 0x8f, 0xc7):
                out.append('%x' % (word >> 8))
            else:
                out.append('%04x' % word)
        for i in range(0, len(self.raw) - 3, 4):
            if self.inside(self.long(self.start + i)) and out[i // 2] != 'constant':
                out[i // 2] = out[i // 2 + 1] = 'pointer'
        return out


class Comparison:
    def __init__(self, reference, kernel):
        self.a, self.b = reference, kernel
        self.equal, self.different = [], []
        match = difflib.SequenceMatcher(None, reference.stream(), kernel.stream(), autojunk=False)
        for tag, i, j, k, l in match.get_opcodes():
            row = tuple(kernel.start + 2 * v for v in (i, j, k, l))
            (self.equal if tag == 'equal' else self.different).append(row)
        self.moved = collections.defaultdict(set)
        self.known = {}

    def place(self, rva):
        for begin, end, to, _ in self.equal:
            if begin <= rva < end:
                return to + rva - begin
        return None

    def constant(self, u, v):
        a, b = self.a, self.b
        if a.inside(u) != b.inside(v):
            return False
        if not a.inside(u):
            return u == v
        u, v = u - a.base, v - b.base
        if u in a.imports or v in b.imports:
            return a.imports.get(u) == b.imports.get(v)
        if u in a.tables or v in b.tables:
            self.moved[u].add(v)
            return a.tables.get(u) == b.tables.get(v)
        if u >= a.data_rva or v >= b.data_rva or min(u, v) < 0x1900 - 0x1000 + a.start:
            self.moved[u].add(v)
            return (u >= a.data_rva) == (v >= b.data_rva)
        return self.same(u, v)

    def same(self, u, v):
        """The function at u in the reference is the one at v in the kernel, with all it calls."""
        if (u, v) in self.known:
            return self.known[u, v]
        self.known[u, v] = True  # for a call back into it
        self.known[u, v] = result = self.follow(u, v)
        return result

    def follow(self, u, v):
        a, b, todo, seen = self.a, self.b, [(u, v)], set()
        while todo:
            p, q = todo.pop()
            while (p, q) not in seen:
                seen.add((p, q))
                x, y = a.at(p), b.at(q)
                if x >> 12 == 0xd:
                    if x >> 8 != y >> 8 or not self.constant(a.long(a.pc_long(p, x)), b.long(b.pc_long(q, y))):
                        return False
                elif x >> 12 == 9:
                    if x >> 8 != y >> 8 or a.at(a.pc_word(p, x)) != b.at(b.pc_word(q, y)):
                        return False
                elif x >> 12 in (0xa, 0xb):
                    if x >> 12 != y >> 12:
                        return False
                    todo.append((p + 4 + 2 * signed(x & 0xfff, 12), q + 4 + 2 * signed(y & 0xfff, 12)))
                    if x >> 12 == 0xa:  # bra: only its delay slot follows
                        if not self.slot(p + 2, q + 2):
                            return False
                        break
                elif x >> 8 in (0x89, 0x8b, 0x8d, 0x8f):
                    if x >> 8 != y >> 8:
                        return False
                    todo.append((p + 4 + 2 * signed(x & 255, 8), q + 4 + 2 * signed(y & 255, 8)))
                elif x != y:
                    return False
                elif x & 0xf0ff == 0x0023 and a.jumps(p) is not None:  # braf through a byte table
                    if b.jumps(q) is None or not self.slot(p + 2, q + 2):
                        return False
                    todo.extend(zip(a.jumps(p), b.jumps(q)))
                    break
                elif x == 0x000b or x & 0xf0ff == 0x402b:  # rts, jmp
                    if not self.slot(p + 2, q + 2):
                        return False
                    break
                p, q = p + 2, q + 2
        return True

    def slot(self, p, q):
        a, b = self.a, self.b
        x, y = a.at(p), b.at(q)
        if x >> 12 == 0xd:
            return x >> 8 == y >> 8 and self.constant(a.long(a.pc_long(p, x)), b.long(b.pc_long(q, y)))
        if x >> 12 == 9:
            return x >> 8 == y >> 8 and a.at(a.pc_word(p, x)) == b.at(b.pc_word(q, y))
        return x == y


def rvas(text):
    return [int(value, 16) for value in text.split(',')] if text else []


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument('reference', type=Path)
    parser.add_argument('kernel', type=Path)
    parser.add_argument('--dll', default='dsound.dll')
    parser.add_argument('--functions', default=None, help="reference RVAs; World Party's dsound.dll functions by default")
    parser.add_argument('--methods', default='')
    args = parser.parse_args()
    reference, kernel = Code(args.reference, args.dll), Code(args.kernel, args.dll)
    check = Comparison(reference, kernel)
    wanted = args.functions if args.functions is not None else WORLD_PARTY if args.dll == 'dsound.dll' else ''
    failed = 0
    for rva in rvas(wanted):
        to = check.place(rva)
        good = to is not None and check.same(rva, to)
        failed += not good
        print('%#06x -> %s %s' % (rva, 'none' if to is None else '%#06x' % to, 'same' if good else 'DIFFERS'))
    gone = set(reference.imports.values()) - set(kernel.imports.values())
    new = set(kernel.imports.values()) - set(reference.imports.values())
    print('imports %d and %d; gone %s; new %s' % (len(reference.imports), len(kernel.imports),
                                                  sorted(gone, key=str), sorted(new, key=str)))
    print('data and tables at another RVA:', ' '.join(
        '%#x->%s' % (u, '/'.join('%#x' % v for v in sorted(to))) for u, to in sorted(check.moved.items()) if to != {u}))
    methods = rvas(args.methods)
    if methods:
        places = [check.place(rva) for rva in methods]
        if None in places:
            raise SystemExit('A method has no counterpart')
        table = struct.pack('<%dI' % len(places), *(kernel.base + rva for rva in places))
        at = kernel.raw.find(table)
        print('method table', '%#x' % (kernel.start + at) if at >= 0 else 'not found', ' '.join('%x' % p for p in places))
    print('ranges that differ:', ' '.join('%#x-%#x' % row[:2] for row in check.different))
    raise SystemExit(1 if failed else 0)


if __name__ == '__main__':
    main()
