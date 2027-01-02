#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Smash Pack's menu music (docs/smash-menu-music-spec.md): the player against
a modelled card and sound chip, and the stage's part on authored memory.

--player takes the built music.bin in place of an authored image, --menu the
owner's own menu program."""
import argparse
import os
from pathlib import Path
import shlex
import struct
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[1]


def main():
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("--player", type=Path)
    cli.add_argument("--menu", type=Path)
    args = cli.parse_args()
    with tempfile.TemporaryDirectory(prefix="kui-smash-music-") as folder:
        out = Path(folder)
        flags = [*shlex.split(os.environ.get("HOST_CC", "cc")), "-O1", "-g", "-Wall", "-Wextra", "-Werror",
                 "-Iinclude", "-Isrc/loader"]
        subprocess.run([*flags, "-std=c11", "-fsanitize=address,undefined", "-fno-sanitize-recover=all",
                        "tests/test_smash_menu_music.c", "-lm", "-o", str(out / "player")], cwd=ROOT, check=True)
        subprocess.run([str(out / "player")], check=True, env={**os.environ, "ASAN_OPTIONS": "detect_leaks=0"})
        image = args.player
        if not image:
            image = out / "music.bin"
            at = 0x8CFFC100
            image.write_bytes(struct.pack("<6I", 0x4353554D, 96, at, at + 64, at + 128, at + 192) + bytes(72) +
                              bytes(range(256)) * 3)
        subprocess.run([*flags, "-std=gnu11", "-Wno-array-bounds", "-Wno-stringop-overflow",
                        f'-DMUSIC_BIN="{image.resolve()}"', "tests/test_smash_menu_music_stage.c",
                        "-o", str(out / "stage")], cwd=ROOT, check=True)
        subprocess.run([str(out / "stage"), *([str(args.menu.resolve())] if args.menu else [])], check=True)


if __name__ == "__main__":
    main()
