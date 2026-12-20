#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""The Standard reader's resident in each build of the SCI4 sketch (a host
measurement of linked modules, not a console result).

    python3 docs/evidence/sci4-spec/sizes.py <name>=<build directory> ...

Code, BSS and the room left under the hook stack are measured as
tests/run_sci3_standard_gates.py measures them. Then every function whose
size differs between the second and third build named.
"""
import subprocess
import sys

SLOT = 12   # bytes of BSS one more map slot costs
SLOTS = 64  # KUI_RETAIL_MANIFEST_SLOTS today


def symbols(elf):
    out = {}
    for line in subprocess.check_output(["sh-elf-nm", "-S", elf], text=True).splitlines():
        p = line.split()
        if len(p) == 4:
            out[p[3]] = (int(p[0], 16), int(p[1], 16), p[2])
        elif len(p) == 3:
            out[p[2]] = (int(p[0], 16), 0, p[1])
    return out


def main():
    builds = [a.rsplit("=", 1) for a in sys.argv[1:]]
    tables = {}
    print(f"{'build':34} {'code':>7} {'BSS':>6} {'free':>6} {'map slots that fit':>19}")
    for name, directory in builds:
        s = symbols(directory + "/resident-sci.elf")
        tables[name] = s
        end = s["__retail_resident_binary_end"][0]
        bss_end = s["__retail_resident_bss_end"][0]
        free = s["__retail_hook_stack_bottom"][0] - bss_end
        print(f"{name:34} {end - 0x8c004000:7,} {bss_end - ((end + 31) & ~31):6,} {free:6,} {SLOTS + free // SLOT:19}")
    if len(builds) >= 3:
        a, b = tables[builds[1][0]], tables[builds[2][0]]
        print(f"\nfunctions that differ, {builds[1][0]} to {builds[2][0]}:")
        total = 0
        for n in sorted(set(a) | set(b)):
            x = a.get(n, (0, 0, "t")); y = b.get(n, (0, 0, "t"))
            if (x[2].lower() == "t" or y[2].lower() == "t") and x[1] != y[1]:
                print(f"  {n:34} {x[1]:5} -> {y[1]:5}  {y[1] - x[1]:+d}")
                total += y[1] - x[1]
        print(f"  {'sum':34} {total:+19d}")


if __name__ == "__main__":
    main()
