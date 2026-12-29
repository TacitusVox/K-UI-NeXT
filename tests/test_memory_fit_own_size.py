#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""The boot stage applies a memory-fit row with the row's own size
(TOY_MEMORY_FIT_OWN_SIZE=1), also when K-UI's record names fewer bytes than
the whole file; without the switch it does so only for the whole size.
docs/cdda-sound-memory-games-study.md 8.2, docs/cdda-large-programs-study.md
6.2. The linked build is checked by tests/test_stage_memory_fit.py.

usage: test_memory_fit_own_size.py [MACRO ...]
A MACRO (for example KUI_NATIVE_YAMAZAKI_FIT) also puts its rows in the table."""
import os
import subprocess
import sys
import tempfile

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
CC = os.environ.get("CC", "cc")


def main():
    with tempfile.TemporaryDirectory() as tmp:
        for own in (0, 1):
            binary = os.path.join(tmp, "own-size-%d" % own)
            # The included stage code holds functions this test does not call
            # and 32-bit addresses.
            subprocess.run([CC, "-std=c11", "-D_GNU_SOURCE", "-O1", "-Wall", "-Wextra", "-Werror", "-Wno-unused-function",
                            "-DKUI_GAME_MEMORY_FIT=1", "-DKUI_GAME_TV60=1", "-DKUI_GAME_LOW_KEEP=1",
                            "-DKUI_GAME_PORT_SPLIT=1", "-DKUI_GAME_MEMORY_FIT_OWN_SIZE=%d" % own]
                           + ["-D%s=1" % m for m in sys.argv[1:]] +
                           ["-I", os.path.join(ROOT, "include"), "-I", os.path.join(ROOT, "src/loader"),
                            os.path.join(ROOT, "tests/test_memory_fit_own_size.c"),
                            os.path.join(ROOT, "src/core/hash.c"), os.path.join(ROOT, "src/core/data.c"),
                            "-o", binary], check=True)
            subprocess.run([binary], check=True)
    print("test_memory_fit_own_size: ok")


if __name__ == "__main__":
    main()
