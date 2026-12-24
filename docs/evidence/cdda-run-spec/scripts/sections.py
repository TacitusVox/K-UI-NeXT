#!/usr/bin/env python3
"""Print the allocated sections of ELF files: name, address, size, end."""
import subprocess, sys
for path in sys.argv[1:]:
    out = subprocess.run(["sh-elf-readelf", "-S", "-W", path], capture_output=True, text=True, check=True).stdout
    print("==", path)
    for line in out.splitlines():
        line = line.strip()
        if not line.startswith("["):
            continue
        body = line[line.index("]") + 1:].split()
        if len(body) < 6 or body[1] not in ("PROGBITS", "NOBITS"):
            continue
        name, kind, addr, off, size = body[0], body[1], int(body[2], 16), body[3], int(body[4], 16)
        flags = body[6] if len(body) > 6 else ""
        if "A" not in flags:
            continue
        print(f"  {name:<12} {kind:<8} {addr:08x} size {size:6d} end {addr+size:08x} {flags}")
