#!/usr/bin/env python3
"""docs/cdda-stream-ports-spec.md, check 6.1: the host test.

Usage: test_game_port_split.py [1ST_READ IP ...]
With no paths, or with a 1ST_READ.BIN and an IP.BIN for each row of the
spec's table, in the table's order (Boku no Tennis Jinsei (J), Coaster
Works (E), Coaster Works (US), Jet Coaster Dream 2 (J), Bakuretsu Muteki
Bangaioh (J), Bangai-O (E), Bangai-O (US)), followed by Marionette Handler
2 (J), MagForce Racing (US), Stunt GP (E) and Fire Pro Wrestling D (J). Also accepts just the first
seven, eight, nine or ten pairs, just Fire Pro, just Marionette, or just Marionette followed by MagForce US.
The originals are
the owner's files and are never committed. Without them only the synthetic
cases run."""
import os, subprocess, sys, tempfile

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
CC = os.environ.get("CC", "cc")
ROWS = 11


def main():
    args = sys.argv[1:]
    if len(args) not in (0, 2, 4, 2 * (ROWS-4), 2 * (ROWS-3), 2 * (ROWS-2), 2 * (ROWS-1), 2 * ROWS):
        sys.exit(__doc__)
    with tempfile.TemporaryDirectory() as tmp:
        binary = os.path.join(tmp, "game-port-split")
        # The merged standard reader's list (docs/cdda-r3-merge-spec.md), nine rows, Stunt GP's and Fire Pro's.
        subprocess.run([CC, "-std=c11", "-O1", "-Wall", "-Wextra", "-Werror", "-DKUI_NATIVE_R3_ROWS=1",
                        "-DKUI_NATIVE_STUNT_GP=1", "-DKUI_NATIVE_FIRE_PRO=1",
                        "-I", os.path.join(ROOT, "include"),
                        os.path.join(ROOT, "src/core/hash.c"), os.path.join(ROOT, "src/core/data.c"),
                        os.path.join(ROOT, "tests/test_game_port_split.c"), "-o", binary], check=True)
        r = subprocess.run([binary] + args, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True)
        sys.stdout.write(r.stdout)
        if r.returncode:
            sys.exit("FAIL: test_game_port_split")
    print("test_game_port_split: ok" + ("" if args else " (synthetic only)"))


if __name__ == "__main__":
    main()
