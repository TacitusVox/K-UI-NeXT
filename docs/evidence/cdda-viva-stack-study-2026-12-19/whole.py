# SPDX-License-Identifier: GPL-3.0-only
"""Whole-program stack graph of a Dreamcast program.

Usage: python3 -I whole.py 1ST_READ.BIN OUTDIR

Roots: the program's entry, plus every aligned word in the file that
points into the code area (address-taken code: literal pools, function
tables, C++ virtual tables). Each root and every direct call target is
analysed by stack_graph.Analyzer. A function is 'clean' when its code
decodes, its stack offsets agree where paths meet, every return is at
offset 0, and no write to r15 is left unexplained.

Writes graph.json (per function: entry, own deepest offset, direct calls
with the offset at each call, indirect calls with their offset) and
clean.txt. Addresses, offsets and counts only."""
import json
import os
import struct
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from sh4 import Image, canon  # noqa: E402
from stack_graph import Analyzer  # noqa: E402

CODE_END = 0x8C10E000   # the section table at 8C10E018 follows the code


def address_taken(img):
    out = set()
    d = img.data
    for off in range(0, len(d) - 3, 4):
        v = struct.unpack_from("<I", d, off)[0]
        c = canon(v)
        if v >> 24 in (0x8C, 0xAC, 0x0C) and img.base <= c < CODE_END and not c & 1:
            out.add(c)
    return out


def run(img, roots, known=None):
    an = Analyzer(img)
    an.known = set(known or ())
    funcs = {}
    work = sorted(roots)
    while work:
        e = work.pop()
        if e in funcs:
            continue
        f = an.analyze(e)
        funcs[e] = f
        for _, _, t in f.calls + f.tails:
            if t not in funcs and img.inside(t):
                work.append(t)
    return funcs


def clean(f):
    return (not f.bad and not f.spev and not f.runaway and not f.mismatch
            and all(o == 0 for o in f.rts))


def main():
    img = Image(sys.argv[1])
    outdir = sys.argv[2]
    taken = address_taken(img)
    roots = set(taken) | {0x8C010000}
    funcs = run(img, roots)
    # every direct call target names a function entry; rerun so that a
    # branch or jmp to one of them is a tail call, not code of the caller
    known = {t for f in funcs.values() for _, _, t in f.calls}
    funcs = run(img, roots | known, known | {0x8C010000})
    rec = {}
    for e, f in sorted(funcs.items()):
        calls = {}
        for p, o, t in f.calls:
            calls[(p, t)] = min(o, calls.get((p, t), 0))
        tails = {}
        for p, o, t in f.tails:
            tails[(p, t)] = min(o, tails.get((p, t), 0))
        icalls = {}
        for p, o, r, h in f.icalls:
            icalls[p] = (min(o, icalls.get(p, (0,))[0]), r, h)
        ijumps = {}
        for p, o, r in f.ijumps:
            ijumps[p] = (min(o, ijumps.get(p, (0,))[0]), r)
        rec["%08x" % e] = {
            "clean": clean(f),
            "taken": e in taken,
            "min_off": f.min_off,
            "fpush": f.fpush,
            "calls": [["%08x" % p, o, "%08x" % t] for (p, t), o in sorted(calls.items())],
            "tails": [["%08x" % p, o, "%08x" % t] for (p, t), o in sorted(tails.items())],
            "icalls": [["%08x" % p, o, r, h] for p, (o, r, h) in sorted(icalls.items())],
            "ijumps": [["%08x" % p, o, r] for p, (o, r) in sorted(ijumps.items())],
            "spev": [["%08x" % x[0]] + [str(y) for y in x[1:]] for x in f.spev],
            "bad": len(f.bad),
            "mismatch": len(f.mismatch),
            "runaway": f.runaway,
            "rts": sorted(f.rts),
            "rte": len(f.rte),
            "trapa": len(f.trapa),
            "switches": len(f.switches),
            "body": len(f.body),
            "lo": "%08x" % min(f.body) if f.body else None,
            "hi": "%08x" % max(f.body) if f.body else None,
        }
    os.makedirs(outdir, exist_ok=True)
    with open(os.path.join(outdir, "graph.json"), "w") as fh:
        json.dump(rec, fh, sort_keys=True)
    n = len(rec)
    c = sum(1 for r in rec.values() if r["clean"])
    print("candidates %d clean %d taken %d" % (n, c, len(taken)))


if __name__ == "__main__":
    main()
