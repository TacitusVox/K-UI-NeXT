#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""docs/cdda-sg2-plasma-study.md 7.3: N1's rows and K-UI's launch check with
them (tests/test_games_native_large_rows.c, on the launch check's fixture,
built with K-UI's fixture switches, KUI_NATIVE_LARGE_ROWS and reader M's
memory-fit rows).

usage: test_games_native_large_rows.py [--makelog K-UI-MAKE.log --module M.kui] [PROGRAM...]
Without programs only the row and fixture checks run. With programs (the
owner's files, read in place and never committed), each program with a row
is checked against it and its record replayed on it; with --makelog and
--module as well, tools/native_large_rows.sh --check regenerates the rows
from the two discoveries (steps 1 to 5) and compares them with
src/apps/games_native_large_rows.inc. An epoch change fails the row check
until the tool regenerates the rows."""
import argparse
import os
import subprocess
import sys
import tempfile

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
CC = os.environ.get("CC", "cc")
# Makefile's GMCACHE_LIST_FIXTURE_FLAGS, with the K2 listing on.
FIXTURE = ("-DKUI_NATIVE_EXIT_RULE_FORMS=1 -DKUI_NATIVE_EXIT_RULES=1 -DKUI_NATIVE_LAYOUT_RULES=1 "
           "-DKUI_NATIVE_HEAP_V201=1 -DKUI_NATIVE_EARLY_SDK=1 -DKUI_NATIVE_EARLY_SDK_DISCOVERY=1 -DKUI_NATIVE_PD107=1 "
           "-DKUI_NATIVE_PD107_DISCOVERY=1 -DKUI_NATIVE_ZERO_TAIL=1 -DKUI_NATIVE_ZERO_TAIL_ALLOWED=1 "
           "-DKUI_NATIVE_HEAP_RESTART_CALL=1 -DKUI_NATIVE_HEAP_RESTART_CALL_ALLOWED=1 -DKUI_NATIVE_EARLY_P2_FORM2=1 "
           "-DKUI_NATIVE_EARLY_P2_FORM2_ALLOWED=1 -DKUI_NATIVE_LATE_ROUTE=1 -DKUI_NATIVE_LATE_ROUTE_ALLOWED=1 "
           "-DKUI_NATIVE_ZERO_TAIL_MARKS=1 -DKUI_NATIVE_HEAP_RESTART_DIRECT=1 -DKUI_NATIVE_HEAP_RESTART_DIRECT_ALLOWED=1 "
           "-DKUI_NATIVE_GMCACHE_LIST=1").split()
SOURCES = ["src/core/vmu_native_program.c", "src/core/vmu_native_cache_seed.c", "src/core/vmu_native_resolution_cache.c",
           "src/core/vmu_native_discovery.c", "src/core/vmu_native_layout.c", "src/core/vmu_native_heap.c",
           "src/core/vmu_native_exit.c", "src/core/vmu_native_patch.c", "src/core/native_sdk_sci_family.c",
           "src/core/vmu_native_discovery_pd109.c", "src/core/vmu_native_discovery_pd107.c",
           "src/core/hash.c", "src/core/data.c"]


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument("--makelog")
    p.add_argument("--module")
    p.add_argument("programs", nargs="*")
    a = p.parse_args()
    if bool(a.makelog) != bool(a.module):
        sys.exit("--makelog and --module go together")
    with tempfile.TemporaryDirectory() as tmp:
        binary = os.path.join(tmp, "test-games-native-large-rows")
        subprocess.run([CC, "-std=c11", "-O1", "-g", "-Wall", "-Wextra", "-Werror", "-Wpedantic",
                        "-fsanitize=address,undefined", "-fno-omit-frame-pointer", "-fno-pie", "-no-pie",
                        "-Wl,--wrap=kui_sha256_update", "-Iinclude", "-Itests"] + FIXTURE +
                       ["-DKUI_NATIVE_LARGE_ROWS=1", "-DKUI_NATIVE_SG2=1", "tests/test_games_native_large_rows.c"] +
                       SOURCES + ["-o", binary], cwd=ROOT, check=True)
        env = dict(os.environ, ASAN_OPTIONS="detect_leaks=0")
        r = subprocess.run([binary] + a.programs, env=env, cwd=ROOT)
        if r.returncode:
            sys.exit("FAIL: test_games_native_large_rows")
    if a.makelog:
        r = subprocess.run(["bash", "tools/native_large_rows.sh", "--check", a.makelog, a.module] + a.programs,
                           cwd=ROOT)
        if r.returncode:
            sys.exit("FAIL: tools/native_large_rows.sh --check")
    print("test_games_native_large_rows: ok" +
          ("" if a.programs else " (rows and fixtures only)") + (" with the tool's check" if a.makelog else ""))


if __name__ == "__main__":
    main()
