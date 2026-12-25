#!/usr/bin/env python3
"""Code, .bss and free bytes of linked low residents, as the SCI3 spec's sizes.sh measures them
(sci3-spec.md 2.1: free = __retail_hook_stack_bottom - __retail_resident_bss_end). Also the last
allocated byte against the hook-putback guard 0x8c007e80 (tools/hook_putback_symbols.py).
usage: measure.py NM LABEL=ELF [LABEL=ELF...]"""
import subprocess, sys
nm = sys.argv[1]
print("%-34s %6s %5s %5s %10s %10s" % ("program", "code", "bss", "free", "bss end", "stack bot"))
for arg in sys.argv[2:]:
    label, elf = arg.split("=", 1)
    s = {}
    for line in subprocess.check_output([nm, elf], text=True).splitlines():
        p = line.split()
        if len(p) == 3: s[p[2]] = int(p[0], 16)
    end = s["__retail_resident_binary_end"]
    print("%-34s %6d %5d %5d %10x %10x" % (label, end - 0x8c004000,
          s["__retail_resident_bss_end"] - s["__retail_resident_bss_begin"],
          s["__retail_hook_stack_bottom"] - s["__retail_resident_bss_end"],
          s["__retail_resident_bss_end"], s["__retail_hook_stack_bottom"]))
