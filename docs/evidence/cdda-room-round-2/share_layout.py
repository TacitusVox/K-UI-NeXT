#!/usr/bin/env python3
"""Room round 2 (measurement aid): place the worker's .bss input sections again,
as the linker does (in map order, each at its own alignment, the end at ALIGN(0x20)),
leaving out the named sections. With nothing left out it must give the map's own
addresses and end; that is checked first.
usage: share_layout.py BUILD_DIR [section ...]   e.g. .bss.captured .bss.protected_ranges
Needs sh-elf-readelf on PATH. Reads only the build's map and object files."""
import re, subprocess, sys
from pathlib import Path
build = Path(sys.argv[1]); drop = set(sys.argv[2:])
lines = (build / "native-worker.map").read_text().splitlines()
start = next(i for i, l in enumerate(lines) if re.match(r"^\.bss\s+0x", l))
bss_begin = int(lines[start].split()[1], 16)
stack = next(l for l in lines if re.match(r"^\.stack\s+0x", l)); stack_bottom = int(stack.split()[1], 16)
items = []  # (name, addr, size, obj)
i = start + 1
while i < len(lines) and not re.match(r"^\.\w", lines[i]):
    m = re.match(r"^ (\.bss\.\S+)(?:\s+(0x[0-9a-f]+)\s+(0x[0-9a-f]+)\s+(\S+))?\s*$", lines[i])
    if m:
        name = m.group(1)
        if m.group(2) is None:
            i += 1; p = lines[i].split(); addr, size, obj = int(p[0], 16), int(p[1], 16), p[2]
        else:
            addr, size, obj = int(m.group(2), 16), int(m.group(3), 16), m.group(4)
        items.append((name, addr, size, obj))
    i += 1
align = {}
def alignment(obj, name):
    if obj not in align:
        out = subprocess.check_output(["sh-elf-readelf", "-W", "-S", obj], text=True)
        table = {}
        for l in out.splitlines():
            if l.strip().startswith("[") and "Nr" not in l:
                p = l.split("]", 1)[1].split()
                table[p[0]] = int(p[-1])
        align[obj] = table
    return align[obj][name]
def place(skip):
    at, placed = bss_begin, []
    for name, addr, size, obj in items:
        if name in skip: continue
        a = alignment(obj, name); at = (at + a - 1) // a * a
        placed.append((name, at, size, a)); at += size
    last = at; end = (at + 31) // 32 * 32
    return placed, last, end
placed, last, end = place(set())
same = all(p[1] == it[1] for p, it in zip(placed, items))
print(f"bss begins {bss_begin:08x}; stack bottom {stack_bottom:08x}; {len(items)} input sections")
print(f"as linked: last object ends {last:08x}, aligned end {end:08x}, free to the stack {stack_bottom-last} bytes; "
      f"placement reproduces the map: {'yes' if same else 'NO'}")
if not same: sys.exit(1)
if drop:
    unknown = drop - {n for n, *_ in items}
    if unknown: sys.exit(f"not in the map: {sorted(unknown)}")
    placed2, last2, end2 = place(drop)
    print(f"without {', '.join(sorted(drop))}:")
    print(f"  last object ends {last2:08x}, aligned end {end2:08x}, bss {end2-bss_begin:#x} bytes (was {end-bss_begin:#x})")
    print(f"  free between the last object and the stack: {stack_bottom-last2} bytes (was {stack_bottom-last}); "
          f"gained {(stack_bottom-last2)-(stack_bottom-last)}")
    for name, at, size, a in placed2:
        print(f"    {at:08x} {size:6d} align {a:2d} {name}")
