#!/usr/bin/env python3
"""Room round 2 (build check): the two linked workers, switch off (A) and on (B), at one label.
usage: workercmp.py A_DIR B_DIR   (runs sh-elf-nm and sh-elf-readelf; reads native-worker.elf/.bin/.reloc)

1. Section sizes and addresses.
2. Functions: the same names, sizes and addresses.
3. Each function's bytes, and the exports, .rodata and .data: a differing aligned
   word that names the same symbol+offset in both counts as equal; one that names
   another symbol is listed; any other byte difference is listed.
4. The fix-up table: the same header apart from its hash words, the same positions;
   each differing value is named as in 3.
Expected moves: _captured+k and _protected_ranges+k become _issued_chain_storage+k."""
import bisect, struct, subprocess, sys
A, B = sys.argv[1:3]
EXPECTED = {"_captured": "_issued_chain_storage", "_protected_ranges": "_issued_chain_storage"}

def nm(d):
    syms = []
    for l in subprocess.check_output(["sh-elf-nm", "-S", "-n", f"{d}/native-worker.elf"], text=True).splitlines():
        p = l.split()
        if len(p) == 4: syms.append((int(p[0], 16), int(p[1], 16), p[2], p[3]))
        elif len(p) == 3: syms.append((int(p[0], 16), 0, p[1], p[2]))
    return syms

def sections(d):
    out = {}
    for l in subprocess.check_output(["sh-elf-readelf", "-W", "-S", f"{d}/native-worker.elf"], text=True).splitlines():
        if not l.strip().startswith("[") or "Nr" in l: continue
        p = l.split("]", 1)[1].split()
        if p[0].startswith((".vmu", ".text", ".rodata", ".data", ".bss", ".stack", ".immutable", ".image")) and not p[0].startswith(".rela"):
            out[p[0]] = (int(p[2], 16), int(p[4], 16))
    return out

class Namer:
    def __init__(self, syms):
        self.objs = sorted((a & 0x1FFFFFFF, n, s) for a, n, t, s in syms if n and t in "tTbBdDrR")
        self.starts = [o[0] for o in self.objs]
        self.exact = {}
        for a, n, t, s in syms: self.exact.setdefault(a & 0x1FFFFFFF, set()).add(s)
    def name(self, v):
        if v & 0xE0000000 not in (0x80000000, 0xA0000000): return None
        p = v & 0x1FFFFFFF
        i = bisect.bisect_right(self.starts, p) - 1
        if i >= 0 and p < self.objs[i][0] + self.objs[i][1]:
            return (self.objs[i][2], p - self.objs[i][0])
        # Not inside an object: the linker's own symbols at exactly this address
        # (the exports' section bounds), compared by a name the two share.
        return ("=" + "|".join(sorted(self.exact.get(p, ()))), 0) if p in self.exact else None

def equal_name(ka, kb):
    if not ka or not kb: return False
    if ka[0].startswith("=") and kb[0].startswith("="):
        return bool(set(ka[0][1:].split("|")) & set(kb[0][1:].split("|")))
    return ka == kb

sa, sb = nm(A), nm(B)
na, nb = Namer(sa), Namer(sb)
SA, SB = sections(A), sections(B)
print("== 1. sections (address, bytes)")
for k in SA:
    a, b = SA[k], SB.get(k)
    print(f"  {k:28s} A {a[0]:08x} {a[1]:#7x}   B {b[0]:08x} {b[1]:#7x}   {'same' if a == b else 'DIFFERENT'}")
fa = {s: (a, n) for a, n, t, s in sa if t in "tT"}
fb = {s: (a, n) for a, n, t, s in sb if t in "tT"}
print("== 2. functions")
print(f"  A {len(fa)} functions, {sum(n for a, n in fa.values())} bytes; B {len(fb)}, {sum(n for a, n in fb.values())} bytes")
diffnames = sorted(set(fa) ^ set(fb))
moved = sorted(s for s in set(fa) & set(fb) if fa[s] != fb[s])
print(f"  names in one only: {diffnames or 'none'}; address or size different: {moved or 'none'}")
ia, ib = open(f"{A}/native-worker.bin", "rb").read(), open(f"{B}/native-worker.bin", "rb").read()
base = 0x0C100000
def at(img, addr, n): o = (addr & 0x1FFFFFFF) - base; return img[o:o + n]
def compare(label, addr_a, addr_b, n):
    x, y = at(ia, addr_a, n), at(ib, addr_b, n)
    renamed, other = [], []
    if x == y: return renamed, other
    i = 0
    while i < n:
        if x[i] == y[i]: i += 1; continue
        w = i & ~3
        if w + 4 <= n and ((addr_a + w) & 3) == 0:
            va, vb = struct.unpack_from("<I", x, w)[0], struct.unpack_from("<I", y, w)[0]
            ka, kb = na.name(va), nb.name(vb)
            if equal_name(ka, kb): i = w + 4; continue
            renamed.append((addr_a + w, va, vb, ka, kb)); i = w + 4; continue
        other.append(addr_a + i); i += 1
    return renamed, other
print("== 3. function by function (a word naming the same symbol+offset in both counts as equal)")
total_diff_fn = 0; bad = 0
for s in sorted(fa, key=lambda s: fa[s][0]):
    if s not in fb: continue
    (a, n), (b, _) = fa[s], fb[s]
    x, y = at(ia, a, n), at(ib, b, n)
    if x == y: continue
    total_diff_fn += 1
    renamed, other = compare(s, a, b, n)
    words = sum(1 for i in range(0, n, 4) if x[i:i+4] != y[i:i+4])
    print(f"  {s}: {words} words differ in bytes; naming another symbol: {len(renamed)}; other bytes: {len(other)}")
    for addr, va, vb, ka, kb in renamed:
        ok = ka and kb and EXPECTED.get(ka[0]) == kb[0] and ka[1] == kb[1]
        if not ok: bad += 1
        print(f"      {addr:08x}: {va:08x} {ka[0]}+{ka[1]:#x} -> {vb:08x} {kb[0]}+{kb[1]:#x}  {'expected' if ok else 'UNEXPECTED'}" if ka and kb
              else f"      {addr:08x}: {va:08x} -> {vb:08x}  UNNAMED")
    if other: bad += 1; print(f"      other bytes at: {', '.join(f'{o:08x}' for o in other[:20])}")
print(f"  functions whose bytes differ: {total_diff_fn}; all of them equal by name: (see the lists)")
for sec in (".vmu_native_worker_exports", ".rodata", ".data"):
    (a, n), (b, m) = SA[sec], SB[sec]
    renamed, other = compare(sec, a, b, n)
    x, y = at(ia, a, n), at(ib, b, m)
    print(f"  {sec}: bytes identical: {x == y}; words naming another symbol: {len(renamed)}; other bytes: {len(other)}")
    for addr, va, vb, ka, kb in renamed:
        bad += 1; print(f"      {addr:08x}: {va:08x} {ka} -> {vb:08x} {kb}  UNEXPECTED")
    if other: bad += 1
print("== 4. fix-up table")
ra, rb = open(f"{A}/native-worker.reloc", "rb").read(), open(f"{B}/native-worker.reloc", "rb").read()
H = 72
hd = [i for i in range(H) if ra[i] != rb[i]]
print(f"  bytes A {len(ra)} B {len(rb)}; header bytes differing: {hd[0]:#x}-{hd[-1]:#x} ({len(hd)} bytes)" if hd else "  header same")
ea = [struct.unpack_from("<II", ra, i) for i in range(H, len(ra), 8)]
eb = [struct.unpack_from("<II", rb, i) for i in range(H, len(rb), 8)]
print(f"  entries A {len(ea)} B {len(eb)}; positions the same: {[o for o, v in ea] == [o for o, v in eb]}")
same = named = renamed = 0
for (oa, va), (ob, vb) in zip(ea, eb):
    if va == vb: same += 1; continue
    ka, kb = na.name(va), nb.name(vb)
    if equal_name(ka, kb):
        named += 1
        if ka[0].startswith('='): print(f'      entry at image +{oa:#x}: {va:08x} -> {vb:08x}, both the linker symbol {sorted(set(ka[0][1:].split("|")) & set(kb[0][1:].split("|")))}')
        continue
    renamed += 1
    ok = ka and kb and EXPECTED.get(ka[0]) == kb[0] and ka[1] == kb[1]
    if not ok: bad += 1
    print(f"      entry at image +{oa:#x}: {va:08x} {ka} -> {vb:08x} {kb}  {'expected' if ok else 'UNEXPECTED'}")
print(f"  values: {same} the same; {named} moved but naming the same symbol+offset; {renamed} naming another symbol")
print(f"RESULT: {'PASS' if not bad else 'FAIL'} ({bad} unexpected)")
sys.exit(1 if bad else 0)
