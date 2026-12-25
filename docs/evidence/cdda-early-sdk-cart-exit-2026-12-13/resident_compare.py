#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Compare the low resident held in two delivered reader modules.

Usage: python3 -I resident_compare.py <resident-sci.bin> <module.kui> [...]
resident-sci.bin is the low resident of a local build whose module bytes
equal the first delivered module (build output, not committed). Each module
is searched for the resident's code, and the resident-sized span found there
is compared byte by byte. Prints hashes, offsets, counts and the differing
address runs with their text when it is printable.
"""
import hashlib
import sys

LOW = 0x8C004000
CODE = 0x3528  # header and .text, from the link map


def main():
    resident = open(sys.argv[1], "rb").read()
    print("resident-sci.bin: %d bytes, sha256 %s" % (
        len(resident), hashlib.sha256(resident).hexdigest()))
    for path in sys.argv[2:]:
        module = open(path, "rb").read()
        at = module.find(resident[:CODE])
        name = path.split("/")[-1]
        print("%s: %d bytes, sha256 %s" % (name, len(module), hashlib.sha256(module).hexdigest()))
        if at < 0:
            print("  resident code not found")
            continue
        held = module[at:at + len(resident)]
        differing = [i for i in range(len(resident)) if held[i] != resident[i]]
        print("  resident at file offset 0x%X; %d of %d bytes differ" % (
            at, len(differing), len(resident)))
        if differing:
            first, last = differing[0], differing[-1]
            a, b = resident[first:last + 1], held[first:last + 1]
            text = " (%r against %r)" % (a.decode(), b.decode()) if a.isalnum() and b.isalnum() else ""
            print("  %08X-%08X%s" % (LOW + first, LOW + last, text))


if __name__ == "__main__":
    main()
