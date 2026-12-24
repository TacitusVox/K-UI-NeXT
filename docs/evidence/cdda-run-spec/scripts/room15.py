#!/usr/bin/env python3
"""Room of the 15 CD music recipes on SCI3, run switch off and on (scratch; sizes only).
usage: room15.py WT  -> a table: New low resident code/free, helper front free, helper main free,
helper data free, worker free, each off -> on, and whether the low residents are byte-identical."""
import subprocess, sys, hashlib
from pathlib import Path
wt = Path(sys.argv[1])
names = "std exp cart D F G H I C J L V M V2 S".split()

def sections(elf):
    out = subprocess.run(["sh-elf-readelf", "-S", "-W", str(elf)], capture_output=True, text=True, check=True).stdout
    sec = {}
    for line in out.splitlines():
        line = line.strip()
        if not line.startswith("["): continue
        body = line[line.index("]") + 1:].split()
        if len(body) < 6 or body[1] not in ("PROGBITS", "NOBITS"): continue
        sec[body[0]] = (int(body[2], 16), int(body[4], 16))
    return sec

def syms(elf):
    out = subprocess.run(["sh-elf-nm", str(elf)], capture_output=True, text=True, check=True).stdout
    d = {}
    for line in out.splitlines():
        p = line.split()
        if len(p) == 3: d[p[2]] = int(p[0], 16)
    return d

def sha(p): return hashlib.sha256(Path(p).read_bytes()).hexdigest()[:12]

def room(build):
    aux = sections(build / "native-ra-aux.elf"); w = sections(build / "native-worker.elf")
    front = 0x8c421000 - (aux[".front"][0] + aux[".front"][1])
    s = syms(build / "native-ra-aux.elf")
    main_end = max(a + n for name, (a, n) in aux.items() if name in (".text", ".rodata", ".image_align"))
    main_free = (aux[".stack"][0] & 0x1fffffff | 0x80000000) - main_end
    data_free = 0xac422000 - (aux[".bss"][0] + aux[".bss"][1])
    worker_free = w[".stack"][0] - (w[".bss"][0] + w[".bss"][1])
    res = sections(build / "resident-sci.elf")
    return dict(front=front, main=main_free, data=data_free, worker=worker_free,
                new=sha(build / "resident-sci.bin"), legacy=sha(build / "resident-legacy.bin"),
                newsize=(build / "resident-sci.bin").stat().st_size, kui=(build / "retail-toy-test-105.kui").stat().st_size)

print("%-5s | %-9s %-6s | %-13s | %-11s | %-9s | %-13s | %s" % ("read", "low New", "same", "helper front", "helper main", "data", "worker", "module bytes"))
for k in names:
    a = room(wt / "build" / ("v0-" + k)); b = room(wt / "build" / ("v1-" + k))
    same = "yes" if a["new"] == b["new"] and a["legacy"] == b["legacy"] else "NO"
    print("%-5s | %-9d %-6s | %5d -> %4d | %4d -> %3d | %3d -> %2d | %5d -> %4d | %d -> %d" % (
        k, a["newsize"], same, a["front"], b["front"], a["main"], b["main"], a["data"], b["data"],
        a["worker"], b["worker"], a["kui"], b["kui"]))
