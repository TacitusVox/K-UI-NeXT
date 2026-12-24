#!/usr/bin/env python3
"""Account for every word of the stage that differs between builds (a) and (b) of
docs/cdda-sci3-port-spec.md 7.2 (stop rule 2), as sci3-line-merge-2026-12-21/c/sci4-physical-account.txt
did for SCI4 physical. The stage's symbols are paired by name and order. A differing word is:
  blob     inside a resident blob of .resident_blob, which must equal that build's resident-sci.bin
           (scif, sci, ide, scia) or resident-legacy.bin (legacy);
  address  both words name the same symbol and offset, each in its own build's stage or New resident;
  size     the two words differ by the distance a stage symbol moved (a length or an offset that
           ends at a moved symbol: the blobs, the text before them, the bss);
  padding  the alignment fill after a region that the change made shorter or longer (zero bytes);
  header   inside a function of vmu_native_heap_probe_stage.o, the one stage object (besides the blobs'
           stage_asm.o) whose bytes differ: it is compiled from game_stack_symbols.h with the same
           command and source, and the header's value is the New resident's address;
and anything else is listed as unaccounted. usage: stage_account.py ADIR BDIR NM ; prints the account."""
import bisect, subprocess, sys
from collections import defaultdict
ad, bd, nm = sys.argv[1:4]
BASE = 0x8ce00000
def syms(elf):
    out = subprocess.run([nm, "-n", "-S", elf], capture_output=True, text=True, check=True).stdout
    seen = defaultdict(int); tab = []
    for line in out.split("\n"):
        f = line.split()
        if len(f) == 4: addr, size, typ, name = int(f[0], 16), int(f[1], 16), f[2], f[3]
        elif len(f) == 3: addr, size, typ, name = int(f[0], 16), None, f[1], f[2]
        else: continue
        tab.append((addr, size, typ, name, seen[name])); seen[name] += 1
    return tab
class Table:
    def __init__(self, tab, lo, hi):
        self.t = sorted((a, n, k) for a, s, ty, n, k in tab if lo <= a < hi and not n.startswith("L"))
        self.keys = [x[0] for x in self.t]; self.lo, self.hi = lo, hi
    def name(self, v):
        if not self.lo <= v < self.hi: return None
        i = bisect.bisect_right(self.keys, v) - 1
        if i < 0: return None
        a, n, k = self.t[i]; return (n, k, v - a)
SA, SB = syms(f"{ad}/stage.elf"), syms(f"{bd}/stage.elf")
RA, RB = syms(f"{ad}/resident-sci.elf"), syms(f"{bd}/resident-sci.elf")
def end(tab, name): return next(a for a, s, t, n, k in tab if n == name)
tables = []
for S, R in ((SA, RA), (SB, RB)):
    hi = end(S, "__retail_stage_bss_begin") + 0x80000
    rlo = min(a for a, s, t, n, k in R if a >= 0x8c000000); rhi = max(a for a, s, t, n, k in R) + 0x1000
    tables.append((Table(S, BASE, hi), Table(R, rlo, rhi), {(n, k): a for a, s, t, n, k in S}))
A = open(f"{ad}/stage.bin", "rb").read(); B = open(f"{bd}/stage.bin", "rb").read()
# Regions of the stage, paired: every sized stage symbol, and the gap after it up to the next.
sa = sorted([x for x in SA if BASE <= x[0] < BASE + len(A)], key=lambda x: (x[0], x[3]))
pos_b = {(n, k): a for a, s, t, n, k in SB}
blobs = {}
for which in ("scif", "sci", "ide", "scia", "legacy"):
    for S, d, key in ((SA, ad, "a"), (SB, bd, "b")):
        s0 = end(S, f"__retail_resident_{which}_blob_start"); s1 = end(S, f"__retail_resident_{which}_blob_end")
        img = open(f"{d}/{'resident-legacy.bin' if which == 'legacy' else 'resident-sci.bin'}", "rb").read()
        data = (A if key == "a" else B)[s0 - BASE:s1 - BASE]
        blobs[(which, key)] = (s0, s1, data == img, len(data))
deltas = set()
for which in ("scif", "sci", "ide", "scia", "legacy"):
    (a0, a1, _, la), (b0, b1, _, lb) = blobs[(which, "a")], blobs[(which, "b")]
    deltas.add(la - lb)
text_delta = (end(SA, "__native_runtime_mode_start") - end(SB, "__native_runtime_mode_start"))
deltas |= {text_delta} | {a - pos_b[(n, k)] for a, s, t, n, k in SA if (n, k) in pos_b and a >= BASE}
deltas.discard(0)
blob_lo = end(SA, "__retail_resident_scif_blob_start")
heap_funcs = {"_native_game_stack_unset", "_native_game_stack_set"}
counts = defaultdict(int); rows = []; unacc = []
starts = sorted({(a, n, k) for a, s, t, n, k in sa})
for i, (a0, n, k) in enumerate(starts):
    if a0 >= blob_lo: break
    a1 = starts[i + 1][0] if i + 1 < len(starts) else blob_lo
    if a1 == a0: continue
    b0 = pos_b[(n, k)]
    nb_ = starts[i + 1] if i + 1 < len(starts) else None
    b1 = pos_b[(nb_[1], nb_[2])] if nb_ and nb_[0] < blob_lo else end(SB, "__retail_resident_scif_blob_start")
    if n in heap_funcs:
        if A[a0 - BASE:a1 - BASE] != B[b0 - BASE:b1 - BASE]:
            counts["header"] += 1; rows.append(f"{n}: compiled from game_stack_symbols.h (whole function, "
                                                f"{a1 - a0} -> {b1 - b0} bytes with its fill)")
        continue
    common = min(a1 - a0, b1 - b0)
    for lo, hi, X in ((a0 + common, a1, A), (b0 + common, b1, B)):
        if hi > lo:
            fill = X[lo - BASE:hi - BASE]
            if fill.strip(b"\0"): unacc.append(f"{n}: {hi - lo} bytes past the shorter side are not zero fill")
            else: counts["padding"] += 1; rows.append(f"{n}: {hi - lo} bytes of zero fill on one side only")
    for w in range(a0 & ~3, a0 + common, 4):
        off = w - a0
        if w < a0 or b0 + off < b0: continue
        x = A[w - BASE:w - BASE + 4]; y = B[b0 + off - BASE:b0 + off - BASE + 4]
        if x == y: continue
        va, vb = int.from_bytes(x, "little"), int.from_bytes(y, "little")
        kind = None
        for ta, tb in ((tables[0][0], tables[1][0]), (tables[0][1], tables[1][1])):
            na, nb = ta.name(va & ~0x20000000), tb.name(vb & ~0x20000000)
            if na and na == nb and (va & 0x20000000) == (vb & 0x20000000):
                kind = ("address", f"{na[0]}+{na[2]:#x}" if na[2] else na[0]); break
        if not kind and (va - vb) in deltas: kind = ("size", f"-{va - vb:#x}")
        line = f"{n}+{off:#06x}  {va:08x} -> {vb:08x}"
        if kind: counts[kind[0]] += 1; rows.append(f"{line}  {kind[0]:7s} {kind[1]}")
        else: unacc.append(line)
for which in ("scif", "sci", "ide", "scia", "legacy"):
    (a0, a1, ea, la), (b0, b1, eb, lb) = blobs[(which, "a")], blobs[(which, "b")]
    rows.append(f"blob {which}: a {la} bytes = its resident: {ea}; b {lb} bytes = its resident: {eb}")
    if not (ea and eb): unacc.append(f"blob {which} is not its resident")
print("\n".join(rows))
print(f"accounted: " + ", ".join(f"{k} {v}" for k, v in sorted(counts.items())) + f"; size deltas {sorted(hex(d) for d in deltas)}")
for u in unacc: print("UNACCOUNTED", u)
print("PASS: every differing stage word is accounted for" if not unacc else f"FAIL: {len(unacc)} unaccounted")
sys.exit(1 if unacc else 0)
