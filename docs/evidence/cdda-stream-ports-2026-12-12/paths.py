# SPDX-License-Identifier: GPL-3.0-only
"""Every value a register can hold at a call, over all the paths that
reach it, in an SH-4 program loaded at 0x8C010000.

Paths(d).values(site, reg) walks backward from the call at site. Each path
ends in one of:

  1c               a constant (an immediate or a PC-relative load), with the
                   additions, shifts and extensions met on the way applied
  byte(x@ADDR)     not a constant: written at ADDR, then passed through
                   EXTU.B (so 0..255); word, sbyte, sword likewise; +k and
                   <<k are shown as met
  x@ADDR           not a constant, written at ADDR
  call@ADDR        r0..r7 after the call at ADDR
  entry@ADDR       no way into ADDR was found: a routine's start (the value
                   is the caller's), or code reached through a jump table
  loop@ADDR, far@ADDR, limit   the walk gave up there

The walk never drops a path silently: a path it cannot follow ends as one
of the last four. Ways in are over-counted, not under-counted: every word
of the program that decodes as a branch to an address counts as a way in,
data included. Two limits:

  - A run of words that PC-relative loads read (0000 padding included),
    starting right after an unconditional transfer and its delay slot, is
    taken as a literal pool: nothing falls through it into the code that
    follows, and a word of it that decodes as a branch is no way in.
  - A switch is followed where it has the compiler's shape (MOVA of a
    table, MOV.W @(r0,rm),r0, BRAF r0, NOP; the table holds 16-bit
    distances): each table target gets the BRAF as a way in. Any other
    indirect jump into the middle of a path is not seen where the code
    before the target also falls through into it.

Paths(d).calls(target) finds the calls of a routine: every BSR or BRA to
it, and every JSR or JMP through a register that can hold its address at
that point, looked for in the 8 KB after each load of the address.
"""
import os
import struct
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from sh4dis import dis  # noqa: E402

BASE = 0x8C010000


def _s8(x):
    return x - 256 if x & 0x80 else x


def _s12(x):
    return x - 4096 if x & 0x800 else x


def _uncond(op):
    return op in (0x000B, 0x002B) or op & 0xF0FF in (0x402B, 0x0023) or op >> 12 == 0xA


def _call(op):
    return op & 0xF0FF in (0x400B, 0x0003) or op >> 12 == 0xB


def _finish(value, ops):
    for kind, k in reversed(ops):
        if kind == "add":
            value = (value + k) & 0xFFFFFFFF
        elif kind == "shl":
            value = (value << k) & 0xFFFFFFFF
        elif k == 12:
            value &= 0xFF
        elif k == 13:
            value &= 0xFFFF
        elif k == 14:
            value = ((value & 0xFF) ^ 0x80) - 0x80 & 0xFFFFFFFF
        else:
            value = ((value & 0xFFFF) ^ 0x8000) - 0x8000 & 0xFFFFFFFF
    return "%x" % value


def _unknown(tag, at, ops):
    text = "%s@%08x" % (tag, at)
    for kind, k in reversed(ops):
        if kind == "add":
            text += "%+d" % k
        elif kind == "shl":
            text += "<<%d" % k
        else:
            text = "%s(%s)" % ({12: "byte", 13: "word", 14: "sbyte", 15: "sword"}[k], text)
    return text


class Paths:
    def __init__(self, d):
        self.d = d
        self.end = BASE + (len(d) & ~1)
        self.sources = {}
        self.loads = {}
        self.memo = {}
        self.literal = set()
        self.called = set()
        for at in range(BASE, self.end, 2):
            op = struct.unpack_from("<H", d, at - BASE)[0]
            top = op >> 12
            n = op >> 8 & 15
            if at not in self.literal:
                # the words a PC-relative load reads, in one pass: a word
                # already known as a literal is not taken as a load
                if top == 0xD or op >> 8 == 0xC7:
                    lit = (at & ~3) + 4 + (op & 255) * 4
                    self.literal.update((lit, lit + 2))
                elif top == 0x9:
                    self.literal.add(at + 4 + (op & 255) * 2)
            if top == 8 and n in (9, 11, 13, 15):
                self.sources.setdefault(at + 4 + _s8(op & 255) * 2, []).append((at, n in (13, 15)))
            elif top == 0xA:
                self.sources.setdefault(at + 4 + _s12(op & 0xFFF) * 2, []).append((at, True))
            elif top == 0xB:
                self.called.add(at + 4 + _s12(op & 0xFFF) * 2)
            elif top == 0xD:
                lit = (at & ~3) + 4 + (op & 255) * 4 - BASE
                if 0 <= lit <= len(d) - 4:
                    self.loads.setdefault(struct.unpack_from("<I", d, lit)[0], []).append(at)

        # switches: mova TABLE,r0 / mov.w @(r0,rm),r0 / braf r0 / nop, the
        # table holding 16-bit distances from the braf + 4. Each target gets
        # the braf as a way in; the table's words are data.
        self.tables = {}
        for at in range(BASE + 4, self.end - 2, 2):
            if (self.op(at) != 0x0023 or self.op(at + 2) != 0x0009
                    or self.op(at - 2) & 0xFF0F != 0x000D or self.op(at - 4) >> 8 != 0xC7):
                continue
            table = ((at - 4) & ~3) + 4 + (self.op(at - 4) & 255) * 4
            first = self.end
            entry = table
            targets = []
            while entry < first and entry + 2 <= self.end and len(targets) < 1024:
                target = at + 4 + struct.unpack_from("<h", d, entry - BASE)[0]
                if target & 1 or not BASE <= target < self.end:
                    break
                targets.append(target)
                if target > table:
                    first = min(first, target)
                entry += 2
            self.tables[at] = (table, targets)
            self.literal.update(range(table, entry, 2))
            for target in set(targets):
                self.sources.setdefault(target, []).append((at, True))

    def op(self, at):
        return struct.unpack_from("<H", self.d, at - BASE)[0] if BASE <= at < self.end else 0

    def values(self, site, reg, after_slot=True, span=0x3000, limit=40000, depth=6):
        key = (site, reg, after_slot)
        if key in self.memo:
            return self.memo[key]
        out = set()
        seen = set()
        work = []
        low = max(BASE, site - span)

        def through(at, reg, ops):
            info = dis(self.d, at)[1]
            if "set" in info and info["set"][0] == reg:
                value = info["set"][1]
                out.add(_finish(value, ops) if value is not None else _unknown("x", at, ops))
                return None
            if "copy" in info and info["copy"][0] == reg:
                return info["copy"][1], ops
            if "ext" in info and info["ext"][0] == reg:
                return info["ext"][1], ops + (("ext", info["ext"][2]),)
            if "add" in info and info["add"][0] == reg:
                return reg, ops + (("add", info["add"][1]),)
            if "shl" in info and info["shl"][0] == reg:
                return reg, ops + (("shl", info["shl"][1]),)
            if ("addr" in info and info["addr"][0] == reg) or info.get("kill") == reg or info.get("kill2") == reg:
                out.add(_unknown("x", at, ops))
                return None
            return reg, ops

        if after_slot:
            first = through(site + 2, reg, ())
            if first:
                work.append((site,) + first)
        else:
            work.append((site, reg, ()))
        steps = 0
        while work:
            state = work.pop()
            if state in seen:
                continue
            seen.add(state)
            at, reg, ops = state
            steps += 1
            if steps > limit:
                out.add("limit")
                break
            if len(ops) > depth:
                out.add(_unknown("loop", at, ()))
                continue
            if at < low:
                out.add(_unknown("far", at, ops))
                continue
            ways = 0
            if self.falls(at):
                ways += 1
                if _call(self.op(at - 4)) and reg < 8:
                    out.add(_unknown("call", at - 4, ops))
                else:
                    go = through(at - 2, reg, ops)
                    if go:
                        work.append((at - 2,) + go)
            for source, delayed in self.sources.get(at, ()):
                if self.pool(source):
                    continue
                ways += 1
                if delayed:
                    go = through(source + 2, reg, ops)
                    if go:
                        work.append((source,) + go)
                else:
                    work.append((source, reg, ops))
            if not ways:
                out.add(_unknown("entry", at, ops))
        self.memo[key] = out
        return out

    def pool(self, at):
        """True when at ends a run of words that PC-relative loads read (or
        that are 0000, which is no instruction: padding) and the run starts
        right after an unconditional transfer and its delay slot: a literal
        pool. Nothing falls through one."""
        if at not in self.literal and self.op(at) != 0:
            return False
        while at - 2 in self.literal or self.op(at - 2) == 0:
            at -= 2
        return _uncond(self.op(at - 4))

    def falls(self, at):
        """Whether the word before at can run on into it: not when that word
        is the delay slot of an unconditional transfer, lies in a literal
        pool, or is 0000 (no instruction)."""
        return (at - 2 >= BASE and not _uncond(self.op(at - 4)) and not self.pool(at - 2)
                and self.op(at - 2) != 0)

    def routine(self, site):
        """The start of the routine that holds site: the nearest address
        before it that a BSR names or a load's literal holds, and that
        every backward path from site reaches. None when there is none
        within 4 KB."""
        at = site
        while at > max(BASE, site - 0x1000):
            at -= 2
            if (at in self.called or at in self.loads) and not self.entries(site, {at}):
                return at
        return None

    def entries(self, site, stops, span=0x3000, limit=40000, follow=False):
        """Walk backward from site over every path, never going past an
        address in stops. Returns where the walk ran out: (entry, ADDR) for
        an address with no way in (a routine's start), (far, ADDR), or
        (limit, ADDR). Empty: every path to site passes a stop. With
        follow, a routine's start that has calls is not an end: the walk
        goes on from each call."""
        out = set()
        seen = set()
        work = [(site, site)]
        while work:
            at, origin = work.pop()
            if at in seen:
                continue
            seen.add(at)
            if at in stops:
                continue
            if len(seen) > limit:
                out.add(("limit", at))
                break
            if at < origin - span:
                out.add(("far", at))
                continue
            ways = 0
            if self.falls(at):
                ways += 1
                work.append((at - 2, origin))
            for source, delayed in self.sources.get(at, ()):
                if not self.pool(source):
                    ways += 1
                    work.append((source, origin))
            if not ways:
                callers = sorted(self.calls(at)) if follow else ()
                for caller in callers:
                    work.append((caller, caller))
                if not callers:
                    out.add(("entry", at))
        return out

    def passed(self, site, targets, span=0x3000, limit=40000):
        """The addresses of targets that some backward path from site
        meets: the ones that can run before site in its own routine."""
        met = set()
        seen = set()
        work = [site]
        while work and len(seen) <= limit:
            at = work.pop()
            if at in seen or at < site - span:
                continue
            seen.add(at)
            if at in targets and at != site:
                met.add(at)
            if self.falls(at):
                work.append(at - 2)
            for source, delayed in self.sources.get(at, ()):
                if not self.pool(source):
                    work.append(source)
        return met

    def calls(self, target, reach=0x2000):
        """{address of the call: kind}, kind one of bsr, bra, jsr, jmp, with
        a + where the register can also hold another value there."""
        found = {}
        for at, delayed in self.sources.get(target, ()):
            if self.op(at) >> 12 == 0xA:
                found[at] = "bra"
        for at in range(BASE, self.end, 2):
            op = self.op(at)
            if op >> 12 == 0xB and at + 4 + _s12(op & 0xFFF) * 2 == target:
                found[at] = "bsr"
        name = "%x" % target
        for load in self.loads.get(target, ()):
            for at in range(load + 2, min(self.end - 2, load + reach), 2):
                op = self.op(at)
                if op & 0xF0DF != 0x400B or at in found:
                    continue
                held = self.values(at, op >> 8 & 15, after_slot=False)
                if name in held:
                    found[at] = ("jsr" if op & 0x20 == 0 else "jmp") + ("" if held == {name} else "+")
        return found
