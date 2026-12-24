#!/usr/bin/env python3
"""Room in each linked program of a CD music reader build directory (counts of a link; nothing runs).
usage: room.py NM BUILD_DIR [BUILD_DIR...]
Low residents: code = __retail_resident_binary_end - 0x8c004000; free = __retail_hook_stack_bottom -
__retail_resident_bss_end (the SCI3 spec's measure, sci3-spec.md 2.1); gap = bss begin - binary end.
Auxiliary: free code = 0x8c424000 + __native_ra_extra_code - __native_ra_image_end (toy_cdda_page_aux.ld).
Worker: free = __vmu_native_worker_stack_bottom - __vmu_native_worker_bss_end."""
import subprocess, sys
def syms(nm, elf):
    out = {}
    for line in subprocess.check_output([nm, elf], text=True).splitlines():
        p = line.split()
        if len(p) == 3: out[p[2]] = int(p[0], 16)
    return out
nm = sys.argv[1]
print("%-5s | %-26s | %-26s | %-14s | %s" % ("", "New low resident", "Legacy low resident", "aux code", "worker"))
print("%-5s | %6s %5s %4s %6s | %6s %5s %4s %6s | %6s %6s | %s" % ("read", "code", "free", "gap", "stack", "code", "free", "gap", "stack", "end", "free", "free"))
for d in sys.argv[2:]:
    row = []
    for name in ("resident-sci", "resident-legacy"):
        s = syms(nm, d + "/" + name + ".elf")
        end = s["__retail_resident_binary_end"]
        row += [end - 0x8c004000, s["__retail_hook_stack_bottom"] - s["__retail_resident_bss_end"],
                s["__retail_resident_bss_begin"] - end,
                "%x" % s["__retail_hook_stack_bottom"]]
    a = syms(nm, d + "/native-ra-aux.elf")
    w = syms(nm, d + "/native-worker.elf")
    label = d.rstrip("/").rsplit("/", 1)[-1].replace("r-", "")
    print("%-5s | %6d %5d %4d %6s | %6d %5d %4d %6s | %6x %6d | %d" % (label, *row,
          a["__native_ra_image_end"], 0x8c424000 + a["__native_ra_extra_code"] - a["__native_ra_image_end"],
          w["__vmu_native_worker_stack_bottom"] - w["__vmu_native_worker_bss_end"]))
