# SPDX-License-Identifier: GPL-3.0-only
"""Resolve C++ virtual calls (GCC 2.x vtables) by slot.

Usage: python3 -I vcalls.py 1ST_READ.BIN graph.json OUT.json

Viva's game code is C++ built by GCC 2.x: a vtable entry is 8 bytes,
{int16 delta, int16 index, function pointer}. A virtual call loads the
vtable pointer, adds 8*k, reads the delta with mov.w @Rx and the
function with mov.l @(4,Rx), and calls it.

1. Vtables: runs of 8-byte entries whose second word is a clean function
   of graph.json (or 0) and whose first word is a small delta/index pair.
   A run's slot k is its k-th entry. Starts are taken where code loads
   the run's address as a literal (constructors store it into objects).
2. Call sites: each indirect call in graph.json whose register was loaded
   by mov.l @(4,Rx) right after mov.w @Rx; k comes from add #8k,Rx (or 0).
3. Each such site gets every function found in slot k of any vtable.
   This ignores the object's type, so it over-approximates.
Other indirect calls stay open and are listed by kind.
Writes OUT.json; addresses and counts only."""
import json
import os
import struct
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from sh4 import Image, canon  # noqa: E402


def small_pair(w):
    delta = w & 0xFFFF
    index = w >> 16
    d = delta - 65536 if delta & 0x8000 else delta
    i = index - 65536 if index & 0x8000 else index
    return -0x4000 <= d <= 0x4000 and -1 <= i <= 0x400


def main():
    img = Image(sys.argv[1])
    g = json.load(open(sys.argv[2]))
    funcs = {int(e, 16) for e, f in g.items() if f["clean"]}
    d = img.data
    # literal words that point into the image's data (candidate vtable starts)
    lit = set()
    for off in range(0, len(d) - 3, 4):
        v = struct.unpack_from("<I", d, off)[0]
        if v >> 24 in (0x8C, 0xAC) and img.inside(canon(v), 8) and not v & 3:
            lit.add(canon(v))
    vtables = {}
    for start in sorted(lit):
        entries = []
        a = start
        while img.inside(a, 8):
            w0 = img.w32(a)
            w1 = img.w32(a + 4)
            if not small_pair(w0):
                break
            if w1 == 0:
                entries.append(None)
            elif canon(w1) in funcs:
                entries.append(canon(w1))
            else:
                break
            a += 8
        # a vtable needs at least two real function entries
        if sum(1 for e in entries if e) >= 2:
            vtables[start] = entries
    slots = {}
    for start, entries in vtables.items():
        for k, e in enumerate(entries):
            if e:
                slots.setdefault(k, set()).add(e)
    # classify indirect call sites
    sites = {}
    kinds = {}
    for e, f in g.items():
        if not f["clean"]:
            continue
        for p, o, reg, how in f["icalls"]:
            pc = int(p, 16)
            kind, k = "other", None
            if how == "register":
                # find mov.l @(4,Rx),Rreg among the 10 instructions before
                for back in range(1, 11):
                    op = img.h16(pc - 2 * back)
                    if op is None:
                        break
                    if (op & 0xF00F) == 0x5001 and (op >> 8) & 15 == reg:
                        rx = (op >> 4) & 15
                        # mov.w @Rx,Ry before it
                        ok = False
                        for b2 in range(back + 1, back + 6):
                            op2 = img.h16(pc - 2 * b2)
                            if op2 is not None and (op2 & 0xF00F) == 0x6001 and (op2 >> 4) & 15 == rx:
                                ok = True
                                start2 = b2
                                break
                        if not ok:
                            break
                        k = 0
                        for b3 in range(start2 + 1, start2 + 8):
                            op3 = img.h16(pc - 2 * b3)
                            if op3 is None:
                                break
                            if op3 >> 12 == 7 and (op3 >> 8) & 15 == rx:
                                imm = op3 & 0xFF
                                imm = imm - 256 if imm & 0x80 else imm
                                if imm % 8 == 0 and imm >= 0:
                                    k = imm // 8
                                else:
                                    k = None
                                break
                            if (op3 & 0xF000) in (0x5000, 0x6000) and (op3 >> 8) & 15 == rx:
                                break      # the vtable pointer's load: k = 0
                            if (op3 & 0xF00F) == 0x300C and (op3 >> 8) & 15 == rx:
                                k = None   # add of a register: slot unknown
                                break
                        kind = "virtual" if k is not None else "virtual-unknown-slot"
                        break
            sites[p] = {"func": e, "off": o, "kind": kind, "slot": k,
                        "targets": sorted("%08x" % t for t in slots.get(k, ())) if k is not None else []}
            kinds[kind] = kinds.get(kind, 0) + 1
    out = {
        "vtables": {"%08x" % s: ["%08x" % e if e else None for e in v] for s, v in sorted(vtables.items())},
        "slots": {str(k): sorted("%08x" % t for t in v) for k, v in sorted(slots.items())},
        "sites": sites,
        "kinds": kinds,
    }
    with open(sys.argv[3], "w") as fh:
        json.dump(out, fh, sort_keys=True)
    print("vtables %d; slots %d; indirect sites %d by kind %s" % (
        len(vtables), len(slots), len(sites), kinds))
    for k in sorted(slots)[:24]:
        print("  slot %d: %d functions" % (k, len(slots[k])))


if __name__ == "__main__":
    main()
