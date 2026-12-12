#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""What the sound library does with an error answer.

usage: python3 -I error_report.py PROGRAM [PROGRAM...]

PROGRAM is a game's boot file (1ST_READ.BIN), the owner's: read, never
copied. Printed: addresses, instruction words of the few instructions
named, and constants. No game bytes.

With a row's edits two of the 64 port opens are refused (05000001), and
every later call that walks all 64 handles gives the library two empty
ones (07000103). Each library routine that answers an error first calls
one report routine with its own start and the code. This script reads
that routine, to see whether anything of the game's can run there.

  - the report routine is the one the one-shot open calls at its end, with
    its own start in r4 (programs.py names the open);
  - it stores the two words in two cells. Every word of the program that
    names one of the cells is listed: expected, the routine's own two
    literals and no other, so nothing reads what is stored;
  - in the sd 2.00.03 library (Bangai-O) it is those two stores and a
    return;
  - in the sd 2.02 libraries it stores the two words, then reads a word of
    the library's state (at the offset K) and jumps to it when it is not
    0: a routine the game may give the library for its errors;
  - every load of the constant K into r0 (a 16-bit constant, or a 32-bit
    literal) that one of the six instructions after it uses as an index is
    listed, and every load of it that is added to a pointer. Expected:
    two, the report routine's own read and one store. The store lies in the routine that sets the word (the
    setter names its own start, for its own report);
  - every reference to the setter is listed. Expected: its own name, and
    one call, with r4 = 0, a few instructions before the library's own
    (48, 8, 8) split call, in the routine only the library's initializer
    calls (site_words.py).

Then the word is 0 from the library's start on, no routine of the game's
is called for an error, and a refused open or an empty handle does no
more than the two stores and the answer.
"""
import os
import struct
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from programs import BASE, half, load  # noqa: E402
from sh4dis import dis  # noqa: E402
from sweep import refs  # noqa: E402


def literal(d, at):
    """The 32-bit literal a mov.l @(disp,PC),Rn at `at` reads, and n."""
    op = half(d, at)
    if op >> 12 != 0xD:
        return None, None
    a = (at & ~3) + 4 + (op & 0xFF) * 4
    return struct.unpack_from("<I", d, a - BASE)[0], op >> 8 & 15


def constant(d, at):
    """The 16-bit constant a mov.w @(disp,PC),Rn at `at` reads, and n."""
    op = half(d, at)
    if op >> 12 != 0x9:
        return None, None
    a = at + 4 + (op & 0xFF) * 2
    return struct.unpack_from("<H", d, a - BASE)[0], op >> 8 & 15


def report_of(d, start):
    """The report routine the open at `start` calls: (routine, call site)."""
    for pc, kind in refs(d, start):
        if not (start < pc < start + 0x80 and kind.endswith(",r4")):
            continue
        for near in (pc - 2, pc + 2):
            value, n = literal(d, near)
            if value is None:
                continue
            for call in (pc + 2, pc + 4, near + 2):
                if half(d, call) == 0x400B | n << 8:
                    return value, call
    return None, None


def body(d, start, limit=24):
    """The routine's instructions up to its first rts and delay slot."""
    out = []
    pc = start
    while len(out) < limit:
        text, info = dis(d, pc)
        out.append((pc, half(d, pc), text, info))
        if "rts" in info or "jmp" in info:
            text, info = dis(d, pc + 2)
            out.append((pc + 2, half(d, pc + 2), text, info))
            if "rts" in out[-2][3]:
                break
            pc += 2
        pc += 2
    return out


def zero_before(d, call, reg, floor):
    """Is `reg` set to 0 by the last instruction that writes it before `call`?"""
    pc = call - 2
    while pc >= floor:
        text, info = dis(d, pc)
        wrote = None
        for key in ("set", "copy", "ext", "add", "shl", "addr"):
            if key in info and info[key][0] == reg:
                wrote = key
        if info.get("kill") == reg or info.get("kill2") == reg:
            wrote = "kill"
        if wrote:
            return wrote == "set" and info["set"][1] == 0, pc, text
        pc -= 2
    return False, None, None


def one(path):
    d, sha, row = load(path)
    if row is None or "site" not in row:
        print("== %s: not one of the seven programs with a row" % path)
        return False
    print("== %s" % row["name"])
    print("program %s, %d bytes" % (sha, len(d)))
    ok = True
    routine, call = report_of(d, row["open"])
    if routine is None:
        print("  the report routine was not found")
        return False
    print("  the one-shot open %08x reports its errors to %08x (the call at %08x)" % (row["open"], routine, call))
    lines = body(d, routine)
    for pc, op, text, info in lines:
        print("    %08x %04x  %s" % (pc, op, text))
    jumps = [(pc, info) for pc, op, text, info in lines
             if any(k in info for k in ("jmp", "jsr", "bsr", "bra", "bsrf", "braf"))]
    cells = []
    for pc, op, text, info in lines:
        if op & 0xF0FF in (0x2042, 0x2052):          # mov.l r4,@rN / mov.l r5,@rN
            n = op >> 8 & 15
            for back, bop, btext, binfo in lines:
                if back < pc + 2 and binfo.get("set", (None,))[0] == n and bop >> 12 == 0xD:
                    cells.append(binfo["set"][1])
    print("  it stores its two arguments at %s" % " and ".join("%08x" % c for c in cells))
    ok &= len(cells) == 2
    # nothing else in the program names the two cells: what is stored there is never read
    named = []
    for c in cells:
        named += [BASE + o for o in range(0, len(d) - 3, 2) if struct.unpack_from("<I", d, o)[0] == c]
    inside = all(routine <= a < routine + 0x40 for a in named)
    print("  words of the program that name those two cells: %d, in the report routine's own pool: %s"
          % (len(named), "yes" if inside and len(named) == 2 else "NO"))
    ok &= inside and len(named) == 2
    if not jumps:
        print("  two stores and a return: it calls nothing")
        print("  an error answer runs nothing of the game's: %s" % ("yes" if ok else "NO"))
        return ok
    # the sd 2.02 form: mov.w K,r0; mov.l @(r0,rS),r3; tst r3,r3; bt; jmp @r3
    k = None
    for pc, op, text, info in lines:
        value, n = constant(d, pc)
        if value is not None and n == 0:
            k = value
    shape = k is not None and len(jumps) == 1 and "jmp" in jumps[0][1]
    words = [op for pc, op, text, info in lines]
    shape = shape and any(w & 0xF00F == 0x000E for w in words) and any(w & 0xF00F == 0x2008 for w in words)
    print("  then it reads the word at the state's offset %s and jumps to it when it is not 0: %s"
          % ("%x" % k if k is not None else "?", "yes" if shape else "NO"))
    if not shape:
        return False
    # every load of the constant K
    setters = []
    loads = 0
    for at in range(0, len(d) - 1, 2):
        pc = BASE + at
        value, n = constant(d, pc)
        form = "mov.w"
        if value != k:
            # the same constant as a 32-bit literal
            value, n = literal(d, pc) if pc + 0x400 < BASE + len(d) else (None, None)
            form = "mov.l"
            if value != k:
                continue
        nxt = [half(d, pc + 2 * i) for i in range(1, 7) if pc + 2 * i < BASE + len(d) - 1]
        # the word a mov.w reads is two bytes of any kind: only a load whose
        # next instructions use its register as an index or an addend counts
        store = [w for w in nxt if w & 0xF00F == 0x0006]
        read = [w for w in nxt if w & 0xF00F == 0x000E]
        added = [w for w in nxt if w & 0xF00F == 0x300C and (w >> 4 & 15) == n]
        if n == 0 and (store or read):
            kind = "a store through it" if store else "a load through it"
        elif added:
            kind = "added to a pointer"
        else:
            continue
        loads += 1
        print("    %08x %s =%x,r%d; then %s: %s" % (pc, form, k, n, " ".join("%04x" % w for w in nxt), kind))
        if store:
            setters.append(pc)
    print("  loads of the constant %x that are used as an offset: %d (expected 2); stores through it: %d (expected 1)"
          % (k, loads, len(setters)))
    ok &= len(setters) == 1 and loads == 2
    if len(setters) != 1:
        print("  an error answer runs nothing of the game's: NO")
        return False
    site = setters[0]
    setter = None
    for pc in range(site, site + 0x30, 2):
        value, n = literal(d, pc)
        if value is not None and n == 4 and site - 0x40 <= value <= site:
            setter = value
    if setter is None:
        print("  the setter's start was not found")
        return False
    print("  the store lies in the routine %08x (it names itself at its end)" % setter)
    library = [pc for pc, kind in refs(d, row["split"]) if not kind.endswith(",r2") and not row["split"] <= pc < row["split"] + 0x100]
    calls = 0
    for pc, kind in refs(d, setter):
        if setter <= pc < setter + 0x40:
            print("    %08x %s: its own name, for its own report" % (pc, kind))
            continue
        value, n = literal(d, pc)
        jsr = [a for a in (pc + 2, pc + 4) if half(d, a) == 0x400B | n << 8]
        if not jsr:
            print("    %08x %s: not a call that was recognised" % (pc, kind))
            ok = False
            continue
        calls += 1
        slot = half(d, jsr[0] + 2)
        text, info = dis(d, jsr[0] + 2)
        zero = False
        how = text
        if "set" in info and info["set"][0] == 4:
            zero = info["set"][1] == 0
        elif "copy" in info and info["copy"][0] == 4:
            zero, at, how2 = zero_before(d, pc, info["copy"][1], pc - 0x100)
            how = "%s, and %08x %s" % (text, at, how2) if at else text
        near = [s for s in library if 0 < s - pc < 0x40 and all(half(d, a) != 0x000B for a in range(pc, s, 2))]
        print("    %08x %s; jsr at %08x; delay slot %04x %s: r4 = 0: %s"
              % (pc, kind, jsr[0], slot, how, "yes" if zero else "NO"))
        print("      the library's own (48, 8, 8) split call follows at %s, with no return between: %s"
              % (" ".join("%08x" % s for s in near) or "-", "yes" if near else "NO"))
        ok &= zero and bool(near)
    print("  calls of the setter: %d (expected 1, the library's own, with 0)" % calls)
    ok &= calls == 1
    print("  an error answer runs nothing of the game's: %s" % ("yes" if ok else "NO"))
    return ok


def main():
    good = 0
    for path in sys.argv[1:]:
        good += bool(one(path))
    print("%d of %d programs as expected" % (good, len(sys.argv) - 1))
    return 0 if good == len(sys.argv) - 1 else 1


if __name__ == "__main__":
    sys.exit(main())
