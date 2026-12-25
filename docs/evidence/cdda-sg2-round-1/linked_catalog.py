# SPDX-License-Identifier: GPL-3.0-only
"""Star Gladiator 2 round 1 (docs/cdda-sg2-plasma-study.md 7.5): the VGA and memory-fit catalogs as
linked in reader M's stage (stage.elf's symbols over stage.bin, loaded at its first LOAD address).
Each profile is struct kui_game_vga_profile (include/kui/game_vga.h), 44 bytes on SH-4: product,
version, area, bytes, crc, edits, count, sha256, adler, spans, span_count; an edit 8 bytes (offset,
expected, replacement), a span 16 (offset, length, replacement, source offset). Lists the profiles of the
given program sizes in each catalog, with their edits' or spans' offsets, and whether any memory-fit
halfword meets a VGA edit or span of the same program.
usage: linked_catalog.py BUILD_DIR SIZE..."""
import struct, subprocess, sys
from pathlib import Path
build = Path(sys.argv[1]); sizes = [int(s) for s in sys.argv[2:]]
blob = (build / "stage.bin").read_bytes()
load = None
for line in subprocess.check_output(["sh-elf-readelf", "-lW", str(build / "stage.elf")], text=True).splitlines():
    if line.split()[:1] == ["LOAD"]:
        load = int(line.split()[2], 16); break
syms = {}
for line in subprocess.check_output(["sh-elf-nm", "-S", str(build / "stage.elf")], text=True).splitlines():
    f = line.split()
    if len(f) == 4: syms[f[3]] = (int(f[0], 16), int(f[1], 16))
def at(addr, n): return blob[addr - load:addr - load + n]
def cstr(addr): b = blob[addr - load:]; return b[:b.index(0)].decode("latin-1")
def profiles(name):
    addr, size = syms[name]
    out = []
    for i in range(size // 44):
        product, version, area, nbytes, crc, edits, count, sha, adler, spans, span_count = struct.unpack("<IIBxxxIIIIIIII", at(addr + 44 * i, 44))
        e = [struct.unpack("<IHH", at(edits + 8 * k, 8)) for k in range(count)] if edits else []
        s = [struct.unpack("<IHxxII", at(spans + 16 * k, 16))[:2] for k in range(span_count)] if spans else []
        out.append(dict(product=cstr(product), version=cstr(version), area=chr(area), bytes=nbytes, crc=crc,
                        edits=e, spans=s, sha=cstr(sha) if sha else None))
    return out
vga = profiles("_kui_game_vga_profiles"); fit = profiles("_kui_game_memory_fit_profiles")
print("stage.bin %d bytes at %08X; VGA profiles %d, memory-fit profiles %d" % (len(blob), load, len(vga), len(fit)))
bad = 0
for n in sizes:
    v = [p for p in vga if p["bytes"] == n]; m = [p for p in fit if p["bytes"] == n]
    print("program %d bytes:" % n)
    for p in v:
        print("  VGA %s %s %c: %d edit(s) %s; %d span(s) %s" % (p["product"], p["version"], p["area"], len(p["edits"]),
              " ".join("%06x" % e[0] for e in p["edits"]), len(p["spans"]), " ".join("%06x+%d" % s for s in p["spans"])))
    for p in m:
        print("  memory fit %s %s %c CRC %08X: %d halfword(s) %s" % (p["product"], p["version"], p["area"], p["crc"],
              len(p["edits"]), " ".join("%06x" % e[0] for e in p["edits"])))
    if not v: print("  no VGA profile"); bad += 1
    meet = [e[0] for p in m for e in p["edits"] for q in v for x in q["edits"] if e[0] < x[0] + 2 and x[0] < e[0] + 2]
    meet += [e[0] for p in m for e in p["edits"] for q in v for s in q["spans"] if s[0] < e[0] + 2 and e[0] < s[0] + s[1]]
    print("  memory-fit halfwords meeting a VGA edit or span: %s" % (" ".join("%06x" % o for o in meet) if meet else "none"))
    bad += bool(meet)
print("PASS" if not bad else "FAIL")
sys.exit(1 if bad else 0)
