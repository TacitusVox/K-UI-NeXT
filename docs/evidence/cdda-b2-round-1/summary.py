#!/usr/bin/env python3
"""One build's parts and room: summary.py LABEL BUILD_DIR MODULE"""
import hashlib, os, subprocess, sys
label, d, module = sys.argv[1:4]
def sec(elf):
    out = {}
    for line in subprocess.check_output(["sh-elf-readelf", "-S", "-W", elf], text=True).splitlines():
        f = line.replace("[ ", "[").split()
        if len(f) > 6 and f[0].startswith("[") and f[2] in ("PROGBITS", "NOBITS"):
            out[f[1]] = (int(f[3], 16), int(f[5], 16))
    return out
m = open(module, "rb").read()
print("== " + label)
print("   %s: %d bytes, SHA-256 %s" % (os.path.basename(module), len(m), hashlib.sha256(m).hexdigest()))
parts = []
for p in ("resident-legacy.bin", "resident-sci.bin", "vmu-sd-profile.bin", "worker.bin", "native-ra-aux.bin", "native-worker.bin", "stage.bin"):
    b = open(os.path.join(d, p), "rb").read()
    parts.append("%s %d %s" % (p, len(b), hashlib.sha256(b).hexdigest()[:16]))
print("   parts: " + "; ".join(parts))
a = sec(os.path.join(d, "native-ra-aux.elf"))
end = a[".rodata"][0] + a[".rodata"][1]
print("   auxiliary: front page %d of 4,096 used (%d free); main code .text %d at 0x%08x, .rodata %d at 0x%08x, ends 0x%08x; the stack's line 0x%08x: %d free"
      % (a[".front"][1], 4096 - a[".front"][1], a[".text"][1], a[".text"][0], a[".rodata"][1], a[".rodata"][0], end, a[".stack"][0], a[".stack"][0] - end))
w = sec(os.path.join(d, "native-worker.elf"))
state = w[".bss"][0] + w[".bss"][1]
print("   worker: .text %d, .rodata %d, .data at 0x%08x, state ends 0x%08x, stack from 0x%08x: %d between"
      % (w[".text"][1], w[".rodata"][1], w[".data"][0], state, w[".stack"][0], w[".stack"][0] - state))
