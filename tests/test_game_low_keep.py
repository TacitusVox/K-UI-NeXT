#!/usr/bin/env python3
"""docs/freestyle-low-keep-spec.md, checks 2 and 3: the host test.

Usage: test_game_low_keep.py [FREESTYLE_PAL_1ST_READ FREESTYLE_PAL_IP [RAZOR_US_1ST_READ RAZOR_US_IP]]
The originals are the owner's files and are never committed. Without them
only the synthetic cases run."""
import os, subprocess, sys, tempfile

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
CC = os.environ.get("CC", "cc")


def main():
    args = sys.argv[1:]
    if len(args) not in (0, 2, 4):
        sys.exit(__doc__)
    # The list as every reader has it, and with its second edit
    # (docs/cdda-freestyle-study.md 6.2).
    for form in ([], ["-DKUI_LOW_KEEP_VBLANK=1"], ["-DKUI_LOW_KEEP_VBLANK=1", "-DKUI_LOW_KEEP_RAZOR_US=1"]):
        with tempfile.TemporaryDirectory() as tmp:
            binary = os.path.join(tmp, "game-low-keep")
            subprocess.run([CC, "-std=c11", "-O1", "-Wall", "-Wextra", "-Werror", *form,
                            "-I", os.path.join(ROOT, "include"),
                            os.path.join(ROOT, "src/core/hash.c"), os.path.join(ROOT, "src/core/data.c"),
                            os.path.join(ROOT, "tests/test_game_low_keep.c"), "-o", binary], check=True)
            r = subprocess.run([binary] + (args[:2] if "-DKUI_LOW_KEEP_RAZOR_US=1" not in form else args if len(args) == 4 else []), stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True)
            sys.stdout.write(r.stdout)
            if r.returncode:
                sys.exit("FAIL: test_game_low_keep")
    print("test_game_low_keep: ok" + ("" if args else " (synthetic only)"))


if __name__ == "__main__":
    main()
