#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""A row's edits against the sites the CD music reader patches or reads in
the same program.

usage: python3 -I sites_run.py SITES_TOOL PROGRAM [PROGRAM...]

SITES_TOOL is sites.c of this folder, compiled (run.sh does it). PROGRAM
is a game's boot file (1ST_READ.BIN), the owner's: read, never copied.
Printed: addresses and sizes. No game bytes.

The stage applies a catalog's edits after the reader has installed its
hooks in the game, and its apply refuses the whole row when one expected
halfword has changed (include/kui/game_vga.h). So no edit may lie in a
window the reader patches. For each program the tool runs the stage's own
discovery code and lists the patched windows and the words the reader
records; the row's edits (programs.py, edits()) must lie outside all of
them.
"""
import os
import subprocess
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from programs import BASE, load, edits  # noqa: E402


def main():
    tool = sys.argv[1]
    good = 0
    for path in sys.argv[2:]:
        d, sha, row = load(path)
        if row is None or "site" not in row:
            print("== %s: not one of the seven programs with a row" % path)
            continue
        offsets = ["0x%06x" % (at - BASE) for at, _, _, _ in edits(row)]
        print("== %s" % row["name"])
        print("program %s, %d bytes" % (sha, len(d)))
        print("  the row's edits, as file offsets: %s" % " ".join(offsets))
        run = subprocess.run([tool, path] + offsets, capture_output=True, text=True)
        for line in run.stdout.splitlines():
            print("  " + line)
        ok = run.returncode == 0 and "PASS" in run.stdout
        print("  no edit lies in a site of the reader's: %s" % ("yes" if ok else "NO"))
        good += ok
    total = len(sys.argv) - 2
    print("%d of %d programs as expected" % (good, total))
    return 0 if good == total else 1


if __name__ == "__main__":
    sys.exit(main())
