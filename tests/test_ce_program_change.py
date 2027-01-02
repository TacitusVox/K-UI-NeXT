#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Changes in a Windows CE game's own program: the stage's search and the controller's change, the second with the
first's seed, for each switch alone and for all of them."""
import os
import shlex
import subprocess
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
FLAGS = ["-std=gnu11", "-O1", "-g", "-Wall", "-Wextra", "-Werror", "-fsanitize=address,undefined",
         "-fno-sanitize-recover=all", "-DKUI_RETAIL_CE=1", "-DKUI_ARMADA_CE_PROGRAM_CHANGE=1",
         "-I" + str(ROOT / "include"), "-I" + str(ROOT / "src/loader"), "-I" + str(ROOT / "src")]
SWITCHES = ("SOFDEC_CLOCK", "SCREEN_WAIT", "TV60")
TEST = str(ROOT / "tests/test_ce_program_change.c")
CORE = [str(ROOT / "src/core" / n) for n in ("retail_image.c", "data.c")]


def main():
    cc = shlex.split(os.environ.get("HOST_CC", "cc"))
    env = {**os.environ, "ASAN_OPTIONS": "detect_leaks=0"}
    sets = [(s,) for s in SWITCHES] + ([SWITCHES] if len(SWITCHES) > 1 else [])
    for chosen in sets:
        flags = [*FLAGS, *("-DKUI_ARMADA_CE_" + s + "=1" for s in chosen)]
        with tempfile.TemporaryDirectory() as scratch:
            base = Path(scratch)
            subprocess.run([*cc, *flags, "-DPROGRAM_STAGE=1", "-DKUI_RETAIL_EXTENDED_MAP=1", TEST, *CORE,
                            "-o", str(base / "stage")], check=True)
            subprocess.run([str(base / "stage"), str(base / "seed")], check=True, env=env)
            subprocess.run([*cc, *flags, "-DKUI_RETAIL_ASYNC=1", "-DKUI_ARMADA_CE_STREAM=1",
                            "-DKUI_ARMADA_CE_STREAM_TRANSPORT_TEST=1", TEST, *CORE,
                            str(ROOT / "src/core/retail_cursor.c"), "-o", str(base / "reader")], check=True)
            subprocess.run([str(base / "reader"), str(base / "seed")], check=True, env=env)


if __name__ == "__main__":
    main()
