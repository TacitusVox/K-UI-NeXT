# SPDX-License-Identifier: GPL-3.0-only
"""Sweep: words in each program that point into the readers' low area
8C004000-8C007FFF (8C/AC/0C forms), the code that loads them, and what the
code does with the register. Reads game files; writes only to argv[3]."""
import json, sys, hashlib, zlib
from pathlib import Path
import numpy as np

BASE = 0x8C010000
LO, HI = 0x0C004000, 0x0C008000
TOPS = {0x0: "0C", 0x4: "8C", 0x5: "AC"}  # w >> 28 after masking: 0x0C->0, 0x8C->8, 0xAC->A

games = json.load(open(sys.argv[1]))
root = Path(sys.argv[2])
out = []

def regs_of(op):
    return (op >> 8) & 15, (op >> 4) & 15

def classify(prog, pc_off, rn, n_hw):
    """Follow register rn for up to 40 instructions after the load at pc_off."""
    uses = []
    tracked = {rn}
    i = pc_off + 2
    end = min(n_hw * 2, pc_off + 2 + 80)
    branch_left = -1
    while i < end:
        op = int(prog[i]) | int(prog[i + 1]) << 8
        hi4 = op >> 12
        n, m = regs_of(op)
        lo4 = op & 15
        addr = BASE + i
        tag = None
        # stores with base Rn
        if hi4 == 0x2 and lo4 in (0, 1, 2, 4, 5, 6) and n in tracked:
            tag = "store"
        elif hi4 == 0x1 and n in tracked:
            tag = "store"
        elif (op >> 8) in (0x80, 0x81) and m in tracked:  # mov.b/w R0,@(disp,Rn): n field is bits4-7
            tag = "store"
        elif hi4 == 0x0 and lo4 in (4, 5, 6) and n in tracked:
            tag = "store"
        elif hi4 == 0xF and lo4 in (0xA, 0xB, 0x7) and n in tracked:
            tag = "store"
        elif hi4 == 0x0 and (op & 0xFF) == 0xC3 and n in tracked:
            tag = "store"
        # loads with base Rm
        elif hi4 == 0x6 and lo4 in (0, 1, 2, 4, 5, 6) and m in tracked:
            tag = "load"
        elif hi4 == 0x5 and m in tracked:
            tag = "load"
        elif hi4 == 0x0 and lo4 in (0xC, 0xD, 0xE) and m in tracked:
            tag = "load"
        elif (op >> 8) in (0x84, 0x85) and m in tracked:
            tag = "load"
        elif hi4 == 0xF and lo4 in (0x8, 0x9, 0x6) and m in tracked:
            tag = "load"
        if tag:
            uses.append((tag, addr, op))
        # register copy mov Rm,Rn
        if hi4 == 0x6 and lo4 == 3:
            if m in tracked:
                tracked.add(n)
            elif n in tracked:
                tracked.discard(n)
        # calls
        if (op & 0xF0FF) == 0x400B and n in tracked:  # jsr into the area
            uses.append(("jump-into", addr, op))
            branch_left = 2
        elif (op & 0xF0FF) == 0x400B or hi4 == 0xB:  # jsr @Rn / bsr
            args = sorted(r for r in tracked if r in (4, 5, 6, 7))
            tgt = None
            if hi4 == 0xB:
                d = op & 0xFFF
                d = d - 0x1000 if d & 0x800 else d
                tgt = "%08X" % (addr + 4 + d * 2)
            uses.append(("call", addr, op, args, tgt))
            branch_left = 2
        if (op & 0xF0FF) == 0x402B or op == 0x000B or hi4 == 0xA:  # jmp/rts/bra
            if (op & 0xF0FF) == 0x402B and n in tracked:
                uses.append(("jump-into", addr, op))
            elif (op & 0xF0FF) == 0x402B:
                args = sorted(r for r in tracked if r in (4, 5, 6, 7))
                uses.append(("tailcall", addr, op, args))
            branch_left = 2
        if branch_left > 0:
            branch_left -= 1
            if branch_left == 0:
                break
        i += 2
    return uses

for g in games:
    p = root / g["id"] / g["boot"]
    data = p.read_bytes()
    assert hashlib.sha256(data).hexdigest() == g["program_sha256"], g["id"]
    n4 = len(data) // 4
    words = np.frombuffer(data[: n4 * 4], dtype="<u4")
    low29 = words & 0x1FFFFFFF
    top = words >> 28
    hit = np.nonzero((low29 >= LO) & (low29 < HI) & ((top == 0x0) | (top == 0x8) | (top == 0xA)))[0]
    n_hw = len(data) // 2
    hws = np.frombuffer(data[: n_hw * 2], dtype="<u2")
    # PC-relative mov.l loads: 0xDnxx; target = ((pc+4)&~3) + disp*4
    idx = np.nonzero((hws >> 12) == 0xD)[0]
    pcs = idx * 2
    tgt = ((pcs + 4) & ~3) + (hws[idx] & 0xFF).astype(np.int64) * 4
    refs = {}
    hitset = set((hit * 4).tolist())
    for k in np.nonzero(np.isin(tgt, list(hitset)))[0] if hitset else []:
        refs.setdefault(int(tgt[k]), []).append(int(pcs[k]))
    prog = np.frombuffer(data, dtype=np.uint8)
    entries = []
    for w_i in hit.tolist():
        off = w_i * 4
        val = int(words[w_i])
        loads = []
        for pc in refs.get(off, []):
            op = int(hws[pc // 2])
            rn = (op >> 8) & 15
            loads.append({"at": "%08X" % (BASE + pc), "reg": rn,
                          "uses": [[u[0], "%08X" % u[1], "%04X" % u[2]] + list(u[3:])
                                   for u in classify(prog, pc, rn, n_hw)]})
        entries.append({"word_at": "%08X" % (BASE + off), "value": "%08X" % val, "loads": loads})
    out.append({"id": g["id"], "title": g["title"], "product": g["product"], "region": g["region"],
                "version": g["version"], "boot": g["boot"], "bytes": len(data),
                "crc32": "%08X" % zlib.crc32(data), "sha256": g["program_sha256"], "words": entries})

json.dump(out, open(sys.argv[3], "w"), indent=1)
print("programs", len(out), "with words", sum(1 for o in out if o["words"]),
      "words", sum(len(o["words"]) for o in out),
      "loaded", sum(1 for o in out for w in o["words"] if w["loads"]))
