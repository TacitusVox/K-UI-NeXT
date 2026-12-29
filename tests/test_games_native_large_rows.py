#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""docs/cdda-sg2-plasma-study.md 7.3: N1's rows and K-UI's launch check with
them (tests/test_games_native_large_rows.c, on the launch check's fixture,
built with K-UI's fixture switches, KUI_NATIVE_LARGE_ROWS and the memory-fit
rows of the readers that raise a pool).

usage: test_games_native_large_rows.py [--makelog K-UI-MAKE.log --module M.kui --tail-module TAIL.kui --arena-module
ARENA.kui [--given]] [PROGRAM...]
Without programs only the row and fixture checks run. With programs (the
owner's files, read in place and never committed), each program with a row
is checked against it and its record replayed on it; with --makelog and the
three modules (TAIL.kui: a CD music reader with the direct tail; ARENA.kui: Mortal Kombat Gold's) as well, tools/native_large_rows.sh --check regenerates the rows
from the production discoveries and compares them with
src/apps/games_native_large_rows.inc; it needs every listed program, or with --given checks those there are. An epoch change fails the row check
until the tool regenerates the rows.

The trial table (src/apps/games_cdda_trials.inc, 7.4): the pressings that
take reader M are exactly the programs of kind M (size, CRC-32, SHA-256) but
Stunt GP's, whose reader is another file with the same word (OTHER_FILE); with
--module, trial_m's build, payload size and CRC are that file's."""
import argparse
import os
import re
import struct
import zlib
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
           "-DKUI_NATIVE_GMCACHE_LIST=1 -DKUI_NATIVE_DIRECT_TAIL=1 "
           "-DKUI_NATIVE_DIRECT_TAIL_ALLOWED=1 -DKUI_NATIVE_LARGE_FIT=1 -DKUI_NATIVE_B1_ARENA=1").split()
SOURCES = ["src/core/vmu_native_program.c", "src/core/vmu_native_cache_seed.c", "src/core/vmu_native_resolution_cache.c",
           "src/core/vmu_native_discovery.c", "src/core/vmu_native_layout.c", "src/core/vmu_native_heap.c",
           "src/core/vmu_native_exit.c", "src/core/vmu_native_patch.c", "src/core/native_sdk_sci_family.c",
           "src/core/vmu_native_discovery_pd109.c", "src/core/vmu_native_discovery_pd107.c",
           "src/core/hash.c", "src/core/data.c"]


# Programs of kind M whose pressing takes another reader than reader M's file:
# docs/cdda-stunt-gp-study.md 6.3, the shared file of the memory-row discs.
OTHER_FILE = {(2290668, 0x350C57B6): "Stunt GP (Europe)"}


def hexes(text):
    return bytes(int(x, 16) for x in re.findall(r"0x([0-9a-f]{2})\b", text))


def trial_check(module):
    rows_text = open(os.path.join(ROOT, "src/apps/games_native_large_rows.inc")).read()
    rows = set()
    for m in re.finditer(r"\{(\d+)u,0x([0-9a-f]{8})u,(NATIVE_LARGE_\w+),\s*\{([^}]*)\}", rows_text):
        sha = hexes(m.group(4))
        assert len(sha) == 32
        if m.group(3) != "NATIVE_LARGE_M":
            continue
        if (int(m.group(1)), int(m.group(2), 16)) not in OTHER_FILE:
            rows.add((int(m.group(1)), int(m.group(2), 16), sha))
    trials_text = open(os.path.join(ROOT, "src/apps/games_cdda_trials.inc")).read()
    reader = re.search(r'trial_m=\{\s*"([^"]+)","([0-9a-f]{12})",(\d+)u,0x([0-9a-f]{8})u\}', trials_text)
    if not reader or reader.group(1) != "0:/KUI/apps/games/retail-native-cdda-m.kui":
        sys.exit("FAIL: trial_m")
    trials = set()
    for m in re.finditer(r'\{"[^"]+","[^"]+","[A-Z]",(\d+)u,0x([0-9a-f]{8})u,\s*\{([^}]*)\},&trial_m\}',
                         trials_text):
        trials.add((int(m.group(1)), int(m.group(2), 16), hexes(m.group(3))))
    if not rows or trials != rows:
        sys.exit("FAIL: the pressings that take reader M are not the rows' programs")
    if module:
        data = open(module, "rb").read()
        payload = data[64:]
        crc = struct.unpack_from("<I", data, 32)[0]
        if (data[40:52].decode() != reader.group(2) or len(payload) != int(reader.group(3)) or
                crc != int(reader.group(4), 16) or zlib.crc32(payload) != crc):
            sys.exit("FAIL: trial_m is not this module")
    print("trial table: %d pressings take reader M %s, the rows' programs%s" %
          (len(trials), reader.group(2), "; trial_m is this module" if module else ""))


def main():
    p = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    p.add_argument("--makelog")
    p.add_argument("--module")
    p.add_argument("--tail-module")
    p.add_argument("--arena-module")
    p.add_argument("--given", action="store_true")
    p.add_argument("programs", nargs="*")
    a = p.parse_args()
    if a.makelog and not (a.module and a.tail_module and a.arena_module and a.programs):
        sys.exit("--makelog needs --module, --tail-module, --arena-module and the programs")
    trial_check(a.module)
    with tempfile.TemporaryDirectory() as tmp:
        binary = os.path.join(tmp, "test-games-native-large-rows")
        subprocess.run([CC, "-std=c11", "-O1", "-g", "-Wall", "-Wextra", "-Werror", "-Wpedantic",
                        "-fsanitize=address,undefined", "-fno-omit-frame-pointer", "-fno-pie", "-no-pie",
                        "-Wl,--wrap=kui_sha256_update", "-Wl,--wrap=kui_sha256_digest", "-Iinclude", "-Itests"] + FIXTURE +
                       ["-DKUI_NATIVE_LARGE_ROWS=1", "-DKUI_NATIVE_SG2=1", "-DKUI_NATIVE_PLASMA_E=1",
                        "-DKUI_NATIVE_STUNT_GP=1",
                        "tests/test_games_native_large_rows.c"] +
                       SOURCES + ["-o", binary], cwd=ROOT, check=True)
        env = dict(os.environ, ASAN_OPTIONS="detect_leaks=0")
        r = subprocess.run([binary] + a.programs, env=env, cwd=ROOT)
        if r.returncode:
            sys.exit("FAIL: test_games_native_large_rows")
    if a.makelog:
        r = subprocess.run(["bash", "tools/native_large_rows.sh", "--check"] + ["--given"] * a.given +
                           [a.makelog, a.module, a.tail_module, a.arena_module] + a.programs,
                           cwd=ROOT)
        if r.returncode:
            sys.exit("FAIL: tools/native_large_rows.sh --check")
    print("test_games_native_large_rows: ok" +
          ("" if a.programs else " (rows and fixtures only)") + (" with the tool's check" if a.makelog else ""))


if __name__ == "__main__":
    main()
