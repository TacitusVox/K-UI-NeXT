#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""KUI_CE_SOFDEC_CLOCK: the stage's search and the controller's change, the second with the first's seed."""
import os
import shlex
import subprocess
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
FLAGS = ["-std=gnu11", "-O1", "-g", "-Wall", "-Wextra", "-Werror", "-fsanitize=address,undefined",
         "-fno-sanitize-recover=all", "-DKUI_RETAIL_CE=1", "-DKUI_ARMADA_CE_SOFDEC_CLOCK=1",
         "-I" + str(ROOT / "include"), "-I" + str(ROOT / "src/loader"), "-I" + str(ROOT / "src")]
TEST = str(ROOT / "tests/test_ce_sofdec_clock.c")
CORE = [str(ROOT / "src/core" / n) for n in ("retail_image.c", "data.c")]


def main():
    cc = shlex.split(os.environ.get("HOST_CC", "cc"))
    env = {**os.environ, "ASAN_OPTIONS": "detect_leaks=0"}
    with tempfile.TemporaryDirectory() as scratch:
        base = Path(scratch)
        subprocess.run([*cc, *FLAGS, "-DSOFDEC_STAGE=1", "-DKUI_RETAIL_EXTENDED_MAP=1", TEST, *CORE,
                        "-o", str(base / "stage")], check=True)
        subprocess.run([str(base / "stage"), str(base / "seed")], check=True, env=env)
        subprocess.run([*cc, *FLAGS, "-DKUI_RETAIL_ASYNC=1", "-DKUI_ARMADA_CE_STREAM=1",
                        "-DKUI_ARMADA_CE_STREAM_TRANSPORT_TEST=1", TEST, *CORE, str(ROOT / "src/core/retail_cursor.c"),
                        "-o", str(base / "reader")], check=True)
        subprocess.run([str(base / "reader"), str(base / "seed")], check=True, env=env)


if __name__ == "__main__":
    main()
