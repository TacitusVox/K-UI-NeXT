#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Card reads and results of the Games scan and of image inspection, on FAT32 and exFAT images."""
from pathlib import Path
import argparse
import os
import shlex
import tempfile
from games_fixture import make_fixture
from test_games_library_images import private_formatter
from test_images import run

ROOT = Path(__file__).resolve().parents[1]
SOURCES = """
    src/apps/compact_cover.c src/apps/cover_image.c src/apps/cover_jpeg.c src/apps/cover_png_rows.c
    src/apps/game_launch_settings_file.c src/apps/game_profile_file.c src/apps/games.c
    src/apps/games_activity_file.c src/apps/games_covers.c src/apps/games_identity.c src/apps/games_library.c
    src/apps/games_metadata_file.c src/apps/games_scan_log.c src/apps/games_selection.c src/apps/games_storage.c
    src/apps/internet_cover.c src/core/clock.c src/core/command.c src/core/data.c src/core/destination.c
    src/core/diskio.c src/core/game_cover.c src/core/game_image.c src/core/game_launch_settings.c
    src/core/game_metadata.c src/core/game_profile.c src/core/game_ram_patches.c src/core/games_activity.c
    src/core/games_group.c src/core/games_metadata.c src/core/games_query.c src/core/games_selection.c
    src/core/hash.c src/core/japanese_text.c src/core/lzo1x.c src/core/pvr_texture.c src/core/retail_image.c
    src/core/smash_native_child.c src/core/storage_probe.c src/core/zso.c third_party/tjpgd/tjpgd.c
    .deps/fatfs/source/ff.c .deps/fatfs/source/ffunicode.c
""".split()
MINIZ_FLAGS = ("-DMINIZ_NO_ARCHIVE_APIS", "-DMINIZ_NO_STDIO", "-DMINIZ_NO_TIME", "-DMINIZ_NO_ZLIB_APIS",
               "-DMINIZ_NO_MALLOC", "-DLZO_CFG_NO_UNALIGNED=1")
CASES = ("scan", "limits", "inspect", "crowded")


def build(tree, base):
    """The harness of this checkout over the production sources of `tree`."""
    compiler = shlex.split(os.environ.get("HOST_CC", "cc"))
    includes = ["-I" + str(tree / name) for name in (
        "include", ".deps/fatfs/source", "firmware/kui-wifi/components/kwlink/include",
        "third_party/miniz", "third_party/minilzo", "src/dreamcast")]
    miniz = base / "miniz.o"
    run(*compiler, "-O2", "-std=c11", *includes, *MINIZ_FLAGS, "-c",
        str(tree / "third_party/miniz/miniz.c"), "-o", str(miniz))
    binary = base / "games-scan-reads"
    run(*compiler, "-std=c11", "-O1", "-g", "-Wall", "-Wextra", "-Werror", "-Wpedantic",
        "-fsanitize=address,undefined", "-fno-sanitize-recover=all", "-fno-omit-frame-pointer",
        "-fno-pie", "-no-pie", *includes, str(miniz), *(str(tree / path) for path in SOURCES),
        str(ROOT / "tests/games_scan_reads.c"), "-Wl,--wrap=calloc,--wrap=realloc,--wrap=f_opendir,--wrap=f_readdir,--wrap=f_closedir",
        "-lm", "-o", str(binary))
    return binary


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--case", action="append", choices=CASES)
    parser.add_argument("--tree", type=Path, default=ROOT, help="measure another checkout's sources")
    args = parser.parse_args()
    os.environ.setdefault("ASAN_OPTIONS", "detect_leaks=0")
    os.environ.setdefault("UBSAN_OPTIONS", "halt_on_error=1")
    with tempfile.TemporaryDirectory(prefix="kui-games-scan-reads-") as temporary:
        base = Path(temporary)
        binary = build(args.tree.resolve(), base)
        formatter = private_formatter(base)
        make_fixture(base / "game", b"SCAN FIXTURE")
        for kind in ("fat32", "exfat"):
            for case in args.case or CASES:
                card = base / f"{kind}-{case}.img"
                run(str(formatter), kind, str(card))
                output = run(str(binary), str(card), case, str(base / "game"))
                assert f"PASS {case}" in output, output
                for line in output.splitlines():
                    if line.startswith("EVIDENCE "):
                        print(f"{kind}: {line}")
                print(f"PASS {kind}: Games {case} reads", flush=True)
                card.unlink()


if __name__ == "__main__":
    main()
