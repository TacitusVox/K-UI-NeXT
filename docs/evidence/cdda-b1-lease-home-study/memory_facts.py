#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""B1 lease-home study: what each program's own code says about its memory.

usage: B2_CORPUS=<corpus> python3 -I memory_facts.py ID... [NAME=PATH...]
(an argument NAME=PATH reads that one program file in place, for a game
program that is not a disc's boot file)

Reads each boot program in place (never copied) and prints only ids, sizes,
hashes, addresses, values and counts:
- the Katana crt0 start routine and the largest section bound it names (BSS end);
- the SDK hardware start-up (syHwInit), found by its code shape, and every
  MOV.L @(disp,PC),Rn / JSR @Rn / NOP call that reaches it through a literal,
  with the borrowed-call rules of src/core/vmu_native_heap.c (one MOV.L consumer
  of the literal, no aligned word holding the literal's address);
- the first literal loads after that call (the start-up's pool or heap set-up);
- every RAM-end computation (a load of 0x0D000000 within 16 instructions of a
  load of 0xE0000000) and the block-heap initializer shape shared by some titles;
- every MOV.L load of a 4 KiB-aligned RAM address above the BSS end (fixed buffers).
No game bytes are printed."""
import hashlib, os, re, struct, sys, zlib, importlib.util

BASE = 0x8C010000
HERE = os.path.dirname(os.path.abspath(__file__))

def corpus_paths(ids):
    spec = importlib.util.spec_from_file_location('corpus', os.path.join(HERE, '..', 'cdda-b2-study-2026-12-05', 'corpus.py'))
    c = importlib.util.module_from_spec(spec); spec.loader.exec_module(c)
    rows = c.load(); out = []
    for i in sorted(rows, key=lambda k: (len(k.split('-')[0]), k)):
        if i.split('-')[0] in ids: out.append(rows[i])
    return out

class Img:
    def __init__(self, path):
        self.b = open(path, 'rb').read(); self.n = len(self.b)
    def off(self, a):
        o = (a & 0x1FFFFFFF) - (BASE & 0x1FFFFFFF)
        return o if 0 <= o < self.n else None
    def w32(self, a):
        o = self.off(a)
        return struct.unpack_from('<I', self.b, o)[0] if o is not None and o + 4 <= self.n else None
    def w16(self, a):
        o = self.off(a)
        return struct.unpack_from('<H', self.b, o)[0] if o is not None and o + 2 <= self.n else None
    def movl(self):
        b = self.b
        for o in range(0, self.n - 1, 2):
            op = b[o] | b[o + 1] << 8
            if op & 0xF000 == 0xD000:
                pc = BASE + o; la = ((pc + 4) & ~3) + 4 * (op & 0xFF); v = self.w32(la)
                if v is not None: yield pc, (op >> 8) & 15, la, v

def phys(a): return a & 0x1FFFFFFF
def ram(v): return 0x0C000000 <= phys(v) < 0x0D000000 and (v >> 29) in (0, 4, 5)

HWINIT = re.compile(rb'\x22\x4f.[\xb0-\xbf]\x09\x00.\xd2.\xd1.\xd3\x22\x65\x0b\x41\x32\x64.\xd2\x0b\x42\x09\x00', re.S)
BLOCK_HEAP = re.compile(rb'\x20\xe3\x36\x35.\x8b\x43\x66\x5c\x36.\xd5\x1f\x74\xe0\xe7\x79\x24\x42\x25', re.S)

def facts(row):
    im = Img(row['path']); b = im.b; end = BASE + im.n
    print(f"== {row['id']} | {row['title']} | {row['region']} | {row['product']}")
    print(f"size {im.n} crc32 {zlib.crc32(b) & 0xFFFFFFFF:08X} sha256 {hashlib.sha256(b).hexdigest()}")
    print(f"image {BASE:08X}-{end:08X}")
    loads = list(im.movl())
    # crt0: the entry jumps to the start routine through the literal at 8C01002C
    start = im.w32(0x8C01002C); guard = False; bss = None
    # first the start routine up to its return; then, if no bound was found,
    # the 0x180 bytes after its entry (start-up helpers reached by BSR)
    for span, stop in ((200, True), (0x180, False)):
        bounds = []
        if start is None or im.off(start) is None: break
        for k in range(0, span, 2):
            pc = start + k; op = im.w16(pc)
            if op is None: break
            if op & 0xF000 == 0xD000:
                v = im.w32(((pc + 4) & ~3) + 4 * (op & 0xFF))
                if v == 0x41474553: guard = True
                if v is not None and im.off(v) is not None:
                    w = im.w32(v)
                    if w is not None and ram(w): bounds.append(w)
            if stop and op == 0x000B: break
        bss = max([w for w in bounds if phys(w) >= phys(end)], default=None)
        if bss: break
    print(f"crt0 start {start:08X} stack guard fill {'8C00C000-8C00F400' if guard else 'not seen'} "
          f"largest section bound {bss:08X}" if bss else f"crt0 start {start:08X} no section bound above the image")
    hw = [BASE + m.start() for m in HWINIT.finditer(b) if m.start() % 2 == 0]
    print(f"syHwInit by shape: {' '.join(f'{h:08X}' for h in hw) or 'none'}")
    for h in hw:
        aliases = {phys(h)}
        rel = 0
        for o in range(0, im.n - 1, 2):
            op = b[o] | b[o + 1] << 8
            if op & 0xF000 in (0xA000, 0xB000):
                d = op & 0xFFF
                d = d - 0x1000 if d & 0x800 else d
                if BASE + o + 4 + 2 * d == h: rel += 1
        print(f"  BRA/BSR reaching {h:08X}: {rel}")
        words = [BASE + o for o in range(0, im.n - 3, 4) if phys(struct.unpack_from('<I', b, o)[0]) in aliases
                 and ram(struct.unpack_from('<I', b, o)[0])]
        for w in words:
            cons = [(pc, r) for pc, r, la, v in loads if phys(la) == phys(w)]
            held = sum(1 for o in range(0, im.n - 3, 4)
                       if ram(struct.unpack_from('<I', b, o)[0]) and phys(struct.unpack_from('<I', b, o)[0]) == phys(w))
            for pc, r in cons:
                o = im.off(pc)
                ok = (b[o + 2] | b[o + 3] << 8) == (0x400B | r << 8) and (b[o + 4] | b[o + 5] << 8) == 0x0009
                print(f"  borrowed call: load {pc:08X} call {pc + 2:08X} literal {w:08X} value {im.w32(w):08X} "
                      f"MOV.L/JSR/NOP {'yes' if ok else 'no'} consumers {len(cons)} words holding the literal's address {held}")
                after = [(p, rr, v) for p, rr, la, v in loads if pc + 6 <= p < pc + 6 + 0x90][:14]
                print("    literal loads after it: " + ' '.join(f"{p:08X}:r{rr}={v:08X}" for p, rr, v in after))
            if not cons: print(f"  literal {w:08X} has no MOV.L consumer")
    tops = [pc for pc, r, la, v in loads if v == 0x0D000000]
    ends = [pc for pc, r, la, v in loads if v == 0xE0000000]
    sites = [t for t in tops if any(abs(t - e) <= 32 for e in ends)]
    print(f"RAM-end computations (0D000000 near E0000000): {' '.join(f'{s:08X}' for s in sites) or 'none'}")
    bh = [BASE + m.start() for m in BLOCK_HEAP.finditer(b) if m.start() % 2 == 0]
    print(f"block-heap initializer shape: {' '.join(f'{h:08X}' for h in bh) or 'none'}")
    floor = phys(bss if bss else end)
    per = {}
    for pc, r, la, v in loads:
        # P1/P2 addresses on a 4 KiB boundary: fixed buffers, not constants
        if (v >> 29) in (4, 5) and not v & 0xFFF and floor + 0x10000 <= phys(v) < 0x0D000000:
            per[v] = per.get(v, 0) + 1
    print("MOV.L loads of 4 KiB-aligned RAM addresses above the BSS end (+64 KiB): " +
          (' '.join(f"{v:08X}:{per[v]}" for v in sorted(per)) or 'none'))
    print()

if __name__ == '__main__':
    ids = {a for a in sys.argv[1:] if '=' not in a}
    if ids:
        for row in corpus_paths(ids): facts(row)
    for a in sys.argv[1:]:
        if '=' in a:
            name, path = a.split('=', 1)
            facts({'id': name, 'title': name, 'region': '-', 'product': '-', 'path': path})
