#!/usr/bin/env python3
"""Word-by-word comparison of build (c) against build (b) (docs/cdda-sci3-port-spec.md 7.2). Every
differing 32-bit word must be accounted for as the label or as a field that follows from it:
  label   inside an occurrence of b's label in b where c holds c's label at the same offset;
  reloc   inside native-worker.reloc's digest fields (CRC-32 at 36, SHA-256 of native-worker.bin at
          40-71, tools/vmu_native_relocations.py L226-232), each recomputed here, or inside a copy of
          that reloc file embedded at the same offset in b and c;
  package the package header's payload CRC-32 (20) and header CRC-32 (60), tools/runtime_package.py
          L66-68, each recomputed here.
usage: wordcmp.py BDIR CDIR LABEL_B LABEL_C files..."""
import hashlib, struct, sys, zlib
bd, cd, lb, lc = sys.argv[1:5]; lb = lb.encode(); lc = lc.encode()
rb = open(f"{bd}/native-worker.reloc", "rb").read(); rc = open(f"{cd}/native-worker.reloc", "rb").read()
def reloc_ok(r, d):
    w = open(f"{d}/native-worker.bin", "rb").read(); z = bytearray(r); z[36:40] = b"\0" * 4
    return r[40:72] == hashlib.sha256(w).digest() and struct.unpack_from("<I", r, 36)[0] == zlib.crc32(z)
assert reloc_ok(rb, bd) and reloc_ok(rc, cd), "a reloc digest does not verify"
bad = 0
for name in sys.argv[5:]:
    b = open(f"{bd}/{name}", "rb").read(); c = open(f"{cd}/{name}", "rb").read()
    if len(b) != len(c):
        print(f"{name}: sizes differ {len(b)} {len(c)}"); bad += 1; continue
    spans = {"label": [], "reloc": [], "package": []}
    for kb, kc, kind in ((lb, lc, "label"), (rb, rc, "reloc")):
        i = b.find(kb)
        while i >= 0:
            if c[i:i+len(kc)] == kc: spans[kind].append((i, i + len(kb)))
            i = b.find(kb, i + 1)
    if name == "native-worker.reloc": spans["reloc"].append((36, 72))
    if name.endswith(".kui"):
        for x in (b, c):
            assert struct.unpack_from("<I", x, 32)[0] == zlib.crc32(x[64:]) and \
                   struct.unpack_from("<I", x, 60)[0] == zlib.crc32(x[:60]), "package CRC does not verify"
        spans["package"] += [(32, 36), (60, 64)]
    words = [w for w in range(0, len(b), 4) if b[w:w+4] != c[w:w+4]]
    count = {k: 0 for k in spans}; other = []
    for w in words:
        kind = next((k for k, v in spans.items() if any(s < w + 4 and w < e for s, e in v)), None)
        if kind: count[kind] += 1
        else: other.append(w)
    nb = sum(1 for k in range(len(b)) if b[k] != c[k])
    print(f"{name:24s} {len(b):7d} bytes: {nb:3d} bytes in {len(words):2d} words differ: "
          + ", ".join(f"{k} {v}" for k, v in count.items()) + f"; unaccounted {len(other)}"
          + ("" if not other else " at " + " ".join(hex(w) for w in other[:8])))
    bad += len(other)
print("PASS: every differing word is the label or follows from it" if not bad else f"FAIL: {bad} words")
sys.exit(1 if bad else 0)
