#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Nested Games lookup scopes on the production media layer, FAT32 and exFAT."""
from pathlib import Path
import os
import shlex
import tempfile
from test_games_library_images import private_formatter
from test_images import run

ROOT = Path(__file__).resolve().parents[1]
SOURCES = ("tests/test_games_lookup_scope.c", "src/apps/games_storage.c", "src/core/storage_probe.c",
           "src/core/diskio.c", "src/core/data.c", "src/core/clock.c", "src/core/hash.c",
           ".deps/fatfs/source/ff.c", ".deps/fatfs/source/ffunicode.c")


def main():
    with tempfile.TemporaryDirectory(prefix="kui-games-lookup-scope-") as temporary:
        base = Path(temporary)
        binary = base / "games-lookup-scope"
        run(*shlex.split(os.environ.get("HOST_CC", "cc")), "-std=c11", "-O1", "-g",
            "-Wall", "-Wextra", "-Werror", "-Wpedantic",
            "-fsanitize=address,undefined", "-fno-sanitize-recover=all",
            "-fno-omit-frame-pointer", "-fno-pie", "-no-pie",
            "-I" + str(ROOT / "include"), "-I" + str(ROOT / ".deps/fatfs/source"),
            "-I" + str(ROOT / "src/dreamcast"), *(str(ROOT / path) for path in SOURCES),
            "-o", str(binary))
        formatter = private_formatter(base)
        os.environ.setdefault("ASAN_OPTIONS", "detect_leaks=0")
        os.environ.setdefault("UBSAN_OPTIONS", "halt_on_error=1")
        for kind in ("fat32", "exfat"):
            card = base / f"{kind}.img"
            run(str(formatter), kind, str(card))
            output = run(str(binary), str(card))
            assert "PASS nested Games lookup scopes" in output, output
            for line in output.splitlines():
                if line.startswith("EVIDENCE "):
                    print(f"{kind}: {line}")
            print(f"PASS {kind}: nested Games lookup scopes", flush=True)


if __name__ == "__main__":
    main()
