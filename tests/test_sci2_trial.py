#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Exercise the GUI's read/guarded scratch gate on real FAT32 and exFAT images."""
import argparse
import os
from pathlib import Path
import shlex
import subprocess
import tempfile

ROOT = Path(__file__).resolve().parents[1]


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--native", action="store_true", help="exercise GUI-only native SCI2")
    args = parser.parse_args()
    native = [
        "-DKUI_SCI2_RIPPER=1", "-DKUI_SCI2_STORAGE_GUI=1", "-DKUI_SCI2_NATIVE_GUI=1",
        "-DKUI_SCI2_SPECIAL_GUI=1", "-Wl,--wrap=f_open,--wrap=f_mount",
    ] if args.native else []
    with tempfile.TemporaryDirectory(prefix="kui-sci2-gate-") as folder:
        binary = Path(folder) / "trial"
        subprocess.run([
            *shlex.split(os.environ.get("CC", "cc")), "-std=c11", "-O1", "-g", *native,
            "-Wall", "-Wextra", "-Werror", "-Wpedantic",
            "-fsanitize=address,undefined", "-fno-omit-frame-pointer",
            "-Iinclude", "-I.deps/fatfs/source", "-Itests/stubs", "-Isrc/dreamcast",
            "-Ifirmware/kui-wifi/components/kwlink/include", "tests/test_sci2_trial.c",
            "src/dreamcast/sci2_trial.c", "src/core/storage_probe.c", "src/core/data.c",
            "src/core/diskio.c", "src/core/clock.c", ".deps/fatfs/source/ff.c",
            ".deps/fatfs/source/ffunicode.c", "-Wl,--wrap=f_read,--wrap=f_write,--wrap=f_unlink",
            "-o", binary,
        ], check=True, cwd=ROOT)
        for fs, mkfs, fsck in (("FAT32", ["mkfs.fat", "-F", "32"], "fsck.fat"),
                                ("exFAT", ["mkfs.exfat", "-c", "131072"], "fsck.exfat")):
            image = Path(folder) / f"{fs}.img"
            with image.open("wb") as f:
                f.truncate(96 << 20)
            subprocess.run([*mkfs, image], check=True, stdout=subprocess.PIPE)
            subprocess.run([binary, image], check=True)
            subprocess.run([fsck, "-n", image], check=True)
            print(f"PASS {fs} SCI2 trial image", flush=True)


if __name__ == "__main__":
    main()
