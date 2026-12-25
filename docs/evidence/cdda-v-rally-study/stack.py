#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""How much stack do the two programs need at most, as far as direct calls show it?

    python3 -I stack.py CORPUS

Every function is walked along all its branches with the stack pointer's value. Then the deepest chain of direct calls
is added up. Calls through a table are not followed, and interrupts come on top. Two programs stand beside them: Spec
Ops, a heard disc, and Monaco, whose stack ran into the reader's low memory."""
import struct
import sys
from pathlib import Path

BASE = 0x8C010000
STACK, READER = 0x8C00F400, 0x8C00C000      # the console's start of the stack; the reader's low memory ends below
PROGRAMS = ("1314-T15110N-TEST-DRIVE-V-RALLY", "1393-T15105D-50-V-RALLY-2-EXPERT-EDITION",
            "1216-T45004D-50-SPEC-OPS2-OMEGA-SQUAD", "752-17701N-MONACO-GRAND-PRIX")
PUSH = {0x22, 0x02, 0x12, 0x03, 0x13, 0x23, 0x33, 0x43, 0x52, 0x62, 0x32, 0xF2}     # sts.l and stc.l to @-r15
POP = {0x26, 0x06, 0x16, 0x07, 0x17, 0x27, 0x37, 0x47, 0x56, 0x66, 0x36, 0xF6}      # lds.l and ldc.l from @r15+


def signed(value, bits):
    return value - (1 << bits) if value >> (bits - 1) & 1 else value


class Program:
    def __init__(self, path):
        self.data = path.read_bytes()
        self.end = BASE + len(self.data)
        self.functions, self.deepest, self.open = {}, {}, set()

    def half(self, a):
        return struct.unpack_from("<H", self.data, a - BASE)[0]

    def word(self, a):
        return struct.unpack_from("<I", self.data, a - BASE)[0]

    def inside(self, a):
        return a is not None and BASE <= (a & 0x1FFFFFFF | 0x80000000) < self.end - 3 and not a & 1

    def step(self, op, a, depth, reg):
        """One instruction: the stack's depth and the registers with a known value after it."""
        kind, n, m, low = op >> 12, op >> 8 & 15, op >> 4 & 15, op & 15
        if n == 15 and kind == 2 and low in (4, 5, 6):
            depth += 1 << low - 4
        elif n == 15 and kind == 4 and op & 255 in PUSH:
            depth += 4
        elif n == 15 and kind == 4 and op & 255 in POP:
            depth -= 4
        elif n == 15 and kind == 15 and low == 11:
            depth += 8 if reg.get("pairs") else 4
        elif m == 15 and kind == 15 and low == 9:
            depth -= 8 if reg.get("pairs") else 4
        elif n == 15 and kind == 7:
            depth -= signed(op & 255, 8)
        elif n == 15 and kind == 3 and low in (8, 12):
            size = signed(reg.get(m, 0), 32)
            depth += size if low == 8 else -size
        elif n == 15 and kind == 6 and low == 3:
            depth = reg.get(("frame", m), depth)
        elif op == 0xF3FD:
            reg["pairs"] = not reg.get("pairs")
        elif kind == 9:
            at = a + 4 + 2 * (op & 255)
            reg[n] = signed(self.half(at), 16) & 0xFFFFFFFF if at < self.end - 1 else 0
        elif kind == 13:
            at = (a & ~3) + 4 + 4 * (op & 255)
            reg[n] = self.word(at) if at < self.end - 3 else 0
        elif kind == 14:
            reg[n] = signed(op & 255, 8) & 0xFFFFFFFF
        elif kind == 6 and low == 3 and m == 15:
            reg.pop(n, None)
            reg[("frame", n)] = depth
        elif kind == 6 and low == 3 and m in reg:
            reg[n] = reg[m]
        elif kind == 7 and n in reg:
            reg[n] = reg[n] + signed(op & 255, 8) & 0xFFFFFFFF
        elif kind == 4 and op & 255 in (0x00, 0x08, 0x18, 0x28) and n in reg:
            reg[n] = reg[n] << {0x00: 1, 0x08: 2, 0x18: 8, 0x28: 16}[op & 255] & 0xFFFFFFFF
        else:
            if kind == 6 and low == 6 and m == 15:
                depth -= 4
            if kind in (0, 3, 4, 5, 6):
                reg.pop(n, None)
            elif kind == 2 and low > 6:
                reg.pop(n, None)
            elif kind in (8, 12):
                reg.pop(0, None)
        return depth, reg

    def walk(self, start):
        """A function's own deepest stack and its direct calls, each with the depth it is made at."""
        seen, todo, calls, own = set(), [(start, 0, {})], [], 0
        while todo:
            a, depth, reg = todo.pop()
            while self.inside(a) and a not in seen and len(seen) < 20000:
                seen.add(a)
                op = self.half(a)
                kind, low = op >> 12, op & 0xF0FF
                target = reg.get(op >> 8 & 15)
                branch = op >> 8 in (0x89, 0x8B, 0x8D, 0x8F)
                slot = kind in (10, 11) or op in (0x000B, 0x002B) or low in (0x400B, 0x402B, 0x0003, 0x0023) or \
                    op >> 8 in (0x8D, 0x8F)
                if slot:
                    depth, reg = self.step(self.half(a + 2), a + 2, depth, dict(reg))
                elif not branch:
                    depth, reg = self.step(op, a, depth, reg)
                own = max(own, depth)
                if branch:
                    todo.append((a + 4 + 2 * signed(op & 255, 8), depth, dict(reg)))
                elif kind == 10:
                    a += 4 + 2 * signed(op & 0xFFF, 12)
                    continue
                elif kind == 11:
                    calls.append((depth, a + 4 + 2 * signed(op & 0xFFF, 12)))
                elif low in (0x400B, 0x402B) and self.inside(target):
                    calls.append((depth, target & 0x1FFFFFFF | 0x80000000))
                if op in (0x000B, 0x002B) or low in (0x402B, 0x0023):
                    break
                if kind == 11 or low in (0x400B, 0x0003):
                    reg = {k: v for k, v in reg.items() if k not in range(8)}
                a += 4 if slot else 2
        return (own, calls) if own < 65536 else (0, [])        # more than that is a table, not a function

    def deep(self, a):
        if a in self.deepest or a in self.open:
            return self.deepest.get(a, (0, ()))
        self.open.add(a)
        own, calls = self.functions.setdefault(a, self.walk(a))
        best = own, (a,)
        for depth, target in calls:
            below, chain = self.deep(target)
            best = max(best, (depth + below, (a,) + chain), key=lambda x: x[0])
        self.open.discard(a)
        self.deepest[a] = best
        return best


def main():
    sys.setrecursionlimit(100000)
    print(f"from the start of the stack, {STACK:08X}, down to {READER:08X}: {STACK - READER} bytes")
    for name in PROGRAMS:
        p = Program(next(Path(sys.argv[1], "games", name).glob("1ST_READ.BIN")))
        for a in range(BASE, p.end - 3, 4):         # every word that names what looks like a function
            v = p.word(a)
            if v >> 29 == 4 and p.inside(v) and (p.half(v) & 0xFF0F == 0x2F06 or p.half(v) == 0x4F22 or
                                                 p.half(v) & 0xFF80 == 0x7F80 or p.half(v) >> 12 in (6, 9, 13, 14)):
                p.deep(v)
        own = max(p.functions, key=lambda a: p.functions[a][0])
        size, chain = max(p.deepest.values(), key=lambda x: x[0])
        print(f"\n{name}: {len(p.functions)} starts")
        print(f"  most stack in one function: {p.functions[own][0]} bytes, at {own:08X}")
        print(f"  deepest chain of direct calls: {size} bytes, {len(chain)} functions from {chain[0]:08X}")


if __name__ == "__main__":
    main()
