#!/usr/bin/env python3
"""Account for every word of stage.bin that differs between the run switch off and on.
usage: stage_account.py OFF_BUILD RUN_BUILD
The stage carries the worker and the helper as blobs. Every differing word outside them must be an
address whose difference is the move of what it points at (from the two symbol tables); the blobs
must equal the builds' own native-worker.bin and native-ra-aux.bin."""
import bisect, subprocess, sys
from pathlib import Path
off, run = Path(sys.argv[1]), Path(sys.argv[2])
def syms(b):
    out = subprocess.run(["sh-elf-nm", "-n", str(b / "stage.elf")], capture_output=True, text=True, check=True).stdout
    return [(p[2], int(p[0], 16)) for p in (l.split() for l in out.splitlines()) if len(p) == 3]
A, B = syms(off), syms(run)
names_a = {n: x for n, x in A}; names_b = {n: x for n, x in B}
common = sorted((names_a[n], names_b[n] - names_a[n], n) for n in names_a if n in names_b)
keys = [c[0] for c in common]
def moves(v):
    i = bisect.bisect_right(keys, v) - 1
    if i < 0: return {0}
    at = common[i][0]
    return {c[1] for c in common if c[0] == at} | ({common[i - 1][1]} if v == at and i else set())
def move(v): return max(moves(v))
base = 0x8ce00000
a = (off / "stage.bin").read_bytes(); b = (run / "stage.bin").read_bytes()
def span(nm, s, e): return names_a[s] - base, names_a[e] - base, names_b[s] - base, names_b[e] - base
blobs = []
for s, e, f in (("__native_worker_blob_begin", "__native_worker_blob_end", "native-worker.bin"),
                ("__native_worker_reloc_begin", "__native_worker_reloc_end", "native-worker.reloc"),
                ("_native_ra_aux_blob_start", "_native_ra_aux_blob_end", "native-ra-aux.bin"),
                ("_native_ra_aux_reloc_start", "_native_ra_aux_reloc_end", "native-ra-aux.reloc")):
    a0, a1, b0, b1 = span(f, s, e)
    for side, data, x0, x1 in (("off", a, a0, a1), ("on", b, b0, b1)):
        own = ((off if side == "off" else run) / f).read_bytes()
        if data[x0:x1].rstrip(b"\0") != own.rstrip(b"\0"):
            print("  blob differs from its file:", f, side, x1 - x0, len(own)); continue
    blobs.append((a0, a1, b0, b1, f))
print("blobs and relocation tables checked:", ", ".join(x[4] for x in blobs))
# Walk the stage in pieces between the blobs: each off piece against its moved run piece.
cuts = sorted(blobs)
pieces, at_a, at_b = [], 0, 0
for a0, a1, b0, b1, f in cuts:
    pieces.append((at_a, a0, at_b, b0)); at_a, at_b = a1, b1
pieces.append((at_a, len(a), at_b, len(b)))
moved = other = pad = 0
for a0, a1, b0, b1 in pieces:
    shift = a0 + move(a0 + base)
    if a1 - a0 >= 64 and shift > b0:
        assert not b[b0:shift].strip(b"\0"), ("gap", hex(b0 + base))
        pad += 1; b0 = shift
    if a1 - a0 >= 64: assert a1 - a0 == b1 - b0, ("length", hex(a0 + base), a1 - a0, b1 - b0)
    if a1 - a0 != b1 - b0 or a1 - a0 < 64:
        assert not a[a0:a1].strip(b"\0") and not b[b0:b1].strip(b"\0"), ("piece", hex(a0 + base), hex(b0 + base))
        pad += 1; continue
    for i in range(a0, a1 - 3, 4):
        j = b0 + (i - a0)
        v = int.from_bytes(a[i:i + 4], "little"); w = int.from_bytes(b[j:j + 4], "little")
        if v == w: continue
        m = v & 0x1fffffff
        if 0x0ce00000 <= m < 0x0d000000 and w - v in moves(m | 0x80000000):
            moved += 1; continue
        if v >> 24 in (0x00, 0x20) and 0xe00000 <= (v & 0xffffff) and w - v in moves(0x8c000000 | (v & 0xffffff)):
            moved += 1; continue
        if v < 0x200000 and w - v == move(v + base):
            moved += 1; continue
        other += 1
        if other <= 20: print(f"  unaccounted at off {i + base:08x}: {v:08x} -> {w:08x} (move {move(m | 0x80000000):#x})")
print(f"padding between blobs: {pad} pieces, zeros on both sides")
print(f"words that differ outside the blobs: {moved} addresses moved with what they point at, {other} other")
sys.exit(1 if other else 0)
