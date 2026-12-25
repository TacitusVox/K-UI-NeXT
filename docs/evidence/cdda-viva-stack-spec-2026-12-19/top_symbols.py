# SPDX-License-Identifier: GPL-3.0-only
"""Viva stack spec: does a reader keep anything in the top 64 KiB of RAM?

Usage: python3 -I top_symbols.py BUILD_DIR OUT.txt
BUILD_DIR holds a reader's linked ELF files (the toy-suite build folder,
for example build/r-V). For every *.elf there it reports, from the ELF
alone (a small ELF32 reader; no toolchain needed):
  - sections and symbols whose address range meets 0CFF0000-0CFFFFFF in
    any alias (0C, 8C, AC);
  - aligned words in allocated sections whose value lies in that range,
    by value and section, and how many words name the RAM end (0D000000
    in any alias).
Our own binaries only; no game file is read."""
import glob
import os
import struct
import sys

LO, HI = 0x0CFF0000, 0x0D000000


def phys(a):
    return a & 0x1FFFFFFF


def ram_alias(a):
    return (a >> 29) in (0, 4, 5) and 0x0C000000 <= phys(a) < 0x10000000


def meets(a, n):
    if not ram_alias(a):
        return False
    p = phys(a)
    return p < HI and p + max(n, 1) > LO


def elf(path):
    b = open(path, "rb").read()
    if b[:4] != b"\x7fELF" or b[4] != 1 or b[5] != 1:
        raise SystemExit("%s: not a little-endian ELF32" % path)
    shoff, = struct.unpack_from("<I", b, 0x20)
    shentsize, shnum, shstrndx = struct.unpack_from("<HHH", b, 0x2E)
    secs = []
    for i in range(shnum):
        f = struct.unpack_from("<IIIIIIIIII", b, shoff + i * shentsize)
        secs.append(f)
    names = secs[shstrndx]

    def sname(off, tab):
        e = b.index(b"\0", tab[4] + off)
        return b[tab[4] + off:e].decode("ascii", "replace")
    out = []
    for f in secs:
        out.append({"name": sname(f[0], names), "type": f[1], "flags": f[2], "addr": f[3],
                    "off": f[4], "size": f[5], "link": f[6], "entsize": f[9]})
    return b, out


def main():
    build, out_path = sys.argv[1], sys.argv[2]
    out = open(out_path, "w")
    w = out.write
    w("build %s\n" % os.path.basename(os.path.normpath(build)))
    w("window: %08x-%08x physical, in the 0C, 8C and AC aliases\n" % (LO, HI - 1))
    total = 0
    for path in sorted(glob.glob(os.path.join(build, "*.elf"))):
        b, secs = elf(path)
        name = os.path.basename(path)
        alloc = [s for s in secs if s["flags"] & 2 and s["size"]]
        lo = min((phys(s["addr"]) for s in alloc), default=0)
        hi = max((phys(s["addr"]) + s["size"] for s in alloc), default=0)
        w("\n== %s: allocated sections %d, span %08x-%08x\n" % (name, len(alloc), lo, hi))
        hit = [s for s in alloc if meets(s["addr"], s["size"])]
        for s in hit:
            w("  SECTION %s %08x size %x\n" % (s["name"], s["addr"], s["size"]))
        syms = 0
        for s in secs:
            if s["type"] != 2:  # SHT_SYMTAB
                continue
            strtab = secs[s["link"]]
            for k in range(s["size"] // 16):
                nm, val, size, info, other, shndx = struct.unpack_from("<IIIBBH", b, s["off"] + 16 * k)
                if shndx == 0 or shndx >= 0xFF00 and shndx != 0xFFF1:
                    continue
                if meets(val, size):
                    e = b.index(b"\0", strtab["off"] + nm)
                    sym = b[strtab["off"] + nm:e].decode("ascii", "replace")
                    w("  SYMBOL %s %08x size %x%s\n" % (sym, val, size, " (absolute)" if shndx == 0xFFF1 else ""))
                    syms += 1
        words, ends = {}, 0
        for s in alloc:
            if s["type"] == 8:  # NOBITS
                continue
            data = b[s["off"]:s["off"] + s["size"]]
            base = s["addr"]
            start = (-base) & 3
            for o in range(start, len(data) - 3, 4):
                v, = struct.unpack_from("<I", data, o)
                if meets(v, 1):
                    words.setdefault((v, s["name"]), 0)
                    words[(v, s["name"])] += 1
                elif ram_alias(v) and phys(v) == HI:
                    ends += 1
        for (v, sec), n in sorted(words.items()):
            w("  WORD %08x in %s: %d\n" % (v, sec, n))
        w("  sections meeting the window: %d; symbols: %d; words naming it: %d; words naming the RAM end: %d\n"
          % (len(hit), syms, sum(words.values()), ends))
        total += len(hit) + syms
    w("\nsections and symbols in the window over all ELF files: %d\n" % total)
    out.close()


if __name__ == "__main__":
    main()
