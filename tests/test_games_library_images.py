#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Saved Games catalogue behavior and failure recovery on FAT32 and exFAT."""
from pathlib import Path
import argparse
import os
import shlex
import shutil
import struct
import sys
import tempfile
import zlib
from games_fixture import make_fixture
from test_images import run

ROOT = Path(__file__).resolve().parents[1]
BINARY = str(ROOT / "build/games-library-image")
CASES = ("cold", "groups", "stale", "rescan-subfolders", "rebuild-subfolders", "refresh-folder", "scan-volume-root", "cancel", "cancel-before", "cancel-readback", "stopped-first-scan", "crowded-folder",
         "first-write-fail", "load-read-fail", "corrupt-newer", "pending-newer", "epoch", "corrupt-epoch",
         "volume-identity", "generation-read-fail", "source-read-fail", "failed-invalidation-readonly",
         "activity", "activity-write-fail", "activity-corrupt", "empty-tables", "refused-tables")
EDITOR_CASES = ("query", "editor", "editor-write-fail", "editor-corrupt",
                "identity-move", "identity-duplicate", "identity-changed", "identity-conflict",
                "identity-representation", "identity-legacy", "identity-pair")
CASES += EDITOR_CASES + ("catalogue-v2", "catalogue-v3")
GROUP_CASES = ("capture-groups", "capture-duplicates", "capture-release-conflict", "capture-invalid",
               "capture-read-fail", "capture-cancel", "capture-passport", "capture-duplicate-copy", "capture-two-releases", "capture-label-collision",
               "capture-activity", "capture-activity-explicit", "capture-activity-capacity")
GROUP_CASES += ("numbered-media", "mixed-recv", "mixed-recv-reverse", "mixed-recv-release", "mixed-recv-invalid",
                "mixed-recv-marker", "mixed-recv-duplicate", "mixed-recv-io")
CASES += GROUP_CASES + ("extracted-sources", "recent-folders")


def private_formatter(base):
    """Enable only the formatter's private host copy of the production config."""
    config = (ROOT / "config/ffconf.h").read_text()
    marker = "#define FF_USE_MKFS 0"
    assert config.count(marker) == 1
    header = base / "formatter-ffconf.h"
    header.write_text(config.replace(marker, "#define FF_USE_MKFS 1"))
    binary = base / "format-fatfs-fixture"
    run(*shlex.split(os.environ.get("HOST_CC", "cc")), "-std=c11", "-O1", "-g",
        "-Wall", "-Wextra", "-Werror", "-Wpedantic",
        "-fsanitize=address,undefined", "-fno-sanitize-recover=all",
        "-fno-omit-frame-pointer", "-fno-pie", "-no-pie", "-include", str(header),
        "-I" + str(ROOT / "include"), "-I" + str(fatfs_source()),
        str(ROOT / "tests/format_fatfs_fixture.c"),
        str(fatfs_source() / "ff.c"),
        str(fatfs_source() / "ffunicode.c"), "-o", str(binary))
    return binary

def fatfs_source():
    dependency = ROOT / ".deps/fatfs/source"
    return dependency if dependency.is_dir() else ROOT / "fatfs/source"

def fixture(base, enhanced=False, capture_case=None):
    games = base / "Games"
    make_fixture(games / "Skies of Arcadia Disc 1", b"SYNTHETIC DISC ONE")
    make_fixture(games / "Skies of Arcadia Disc 2", b"SYNTHETIC DISC TWO")
    run(sys.executable, str(ROOT / "tools/gdi_optimize.py"),
        str(games / "Skies of Arcadia Disc 2" / "disc.gdi"),
        str(games / "Skies of Arcadia Disc 2-2048"))
    simple = ["Standalone", "Duplicate Disc 1", "Duplicate Disc 01", "Duplicate Disc 2",
              "Skies of Arcadia (Japan) Disc 1", "Skies of Arcadia (Japan) Disc 2"]
    simple += [f"Filler {number:02}" for number in range(10)]
    for name in simple:
        folder = games / name
        folder.mkdir(parents=True)
        (folder / "selected.iso").write_bytes(b"SYNTHETIC IMAGE; LISTING ONLY")
    (base / "KUI").mkdir()
    if capture_case == "extracted-sources":
        wrapped = games / "Armada"
        make_fixture(wrapped / "Extracted", b"ARMADA", gdi_name="Armada.gdi")
        run(sys.executable, str(ROOT / "tools/gdi_optimize.py"), str(wrapped / "Extracted/Armada.gdi"),
            str(wrapped / "Extracted-2048"))
        (wrapped / "MDK2.iso").write_bytes(b"TEMPORARY TEST IMAGE")
        (wrapped / ".Trash-1000").mkdir()
        (wrapped / "Extracted/._Armada.gdi").write_bytes(b"HIDDEN SIDECAR")
        make_fixture(games / "Only raw/extracted", b"ONLY RAW")
        make_fixture(games / "Direct", b"DIRECT")
        make_fixture(games / "Direct/.kui-vga/disc.gdi", b"DIRECT")
        (games / "Direct/extracted").mkdir()
        (games / "Direct/extracted-2048").mkdir()
        (games / "Direct/extracted-2048/README.txt").write_text("Sidecar folder")
        (games / "Direct/Artwork").mkdir()
        (games / "Direct/Artwork/cover.jpg").write_bytes(b"SIDECAR")
        make_fixture(games / "Collection/extracted", b"FIRST")
        make_fixture(games / "Collection/Other game", b"SECOND")
        make_fixture(games / "Disc set/extracted", b"DISC ONE")
        make_fixture(games / "Disc set/extracted-2048", b"SECOND RAW DISC")
        make_fixture(games / "Independent/extracted", b"ONE")
        (games / "Independent/extracted/another.cdi").write_bytes(b"OTHER SELECTOR")
    elif capture_case == "numbered-media":
        for family in ("Verified", "Mixed region", "Mixed revision"):
            for disc in (1, 2):
                folder = games / f"{family} Disc {disc}"
                make_fixture(folder, b"VERIFIED TEST")
                track = folder / "track03.bin"
                data = bytearray(track.read_bytes())
                data[48:64] = f"5BFD GD-ROM{disc}/2  ".encode()
                data[64:72] = b"J       " if family == "Mixed region" and disc == 2 else b"E       "
                data[80:90] = b"KUI-1234  "
                data[90:96] = b"V1.002" if family == "Mixed revision" and disc == 2 else b"V1.001"
                track.write_bytes(data)
    elif capture_case and capture_case.startswith("mixed-recv"):
        # The owner's 2026-10-28 Library-startup-01.zip manifest names the
        # original pair exactly this way: unnumbered Disc1, explicitly D2.
        # Fixed fields are the owner's Disc1 IP / Redump Disc2 (2876) fields;
        # payloads, filesystem and bootstrap data remain fully synthetic.
        names = ["RESIDENT_EVIL_CODE_VERONICA", "RESIDENT_EVIL_CODE_VERONICA_D2"]
        if capture_case == "mixed-recv-reverse":
            names[1] = "RESIDENT EVIL CODE VERONICA D2"  # explicit row sorts first
        if capture_case == "mixed-recv-marker":
            names[1] = "RESIDENT_EVIL_CODE_VERONICA_D3"  # folder cannot supply the ordinal
        if capture_case == "mixed-recv-duplicate":
            names.append("RESIDENT_EVIL_CODE_VERONICA (2)")  # extra real Disc2 copy
        for index, name in enumerate(names):
            folder = games / name
            make_fixture(folder, b"RESIDENT EVIL CODE VERONICA", gdi_name=f"{name}.gdi")
            track = folder / "track03.bin"
            data = bytearray(track.read_bytes())
            data[16+32:16+48] = f"5EE7 GD-ROM{1 if index == 0 else 2}/2  ".encode()
            data[16+48:16+56] = b" U      "
            data[16+56:16+64] = b"0799A10 "
            data[16+64:16+74] = b"T1204N    "
            if index == 1 and capture_case == "mixed-recv-release":
                data[16+74:16+80] = b"V1.001"
            if index == 1 and capture_case == "mixed-recv-invalid":
                data[16+44] = ord("?")
            track.write_bytes(data)
        run(sys.executable, str(ROOT / "tools/gdi_optimize.py"),
            str(games / names[1] / f"{names[1]}.gdi"), str(games / (names[1] + "-2048")))
    elif capture_case:
        # Synthetic payloads with factual release fields from Redump's own
        # published IP headers: https://redump.info/disc/3028 /3029 /3034.
        # No retail executable, audio or artwork bytes are used.
        names = ["Shenmue", "Shenmue (2)", "Shenmue (3)"]
        if capture_case in ("capture-passport", "capture-duplicate-copy"):
            names.append("Shenmue (4)")
        elif capture_case == "capture-two-releases":
            names += ["Shenmue (4)", "Shenmue (5)"]
        for disc, name in enumerate(names, 1):
            folder = games / name
            make_fixture(folder, b"SHENMUE")
            track = folder / "track03.bin"
            data = bytearray(track.read_bytes())
            at = 16
            actual_disc = 1 if capture_case == "capture-duplicates" and disc == 2 else disc
            if capture_case == "capture-duplicate-copy" and disc == 4:
                actual_disc = 1
            elif capture_case == "capture-two-releases" and disc >= 4:
                actual_disc = disc - 3
            data[at+32:at+48] = f"5BFD GD-ROM{actual_disc}/4  ".encode()
            data[at+48:at+56] = b"E       " if capture_case == "capture-two-releases" and disc >= 4 else b"U       "
            data[at+56:at+64] = b"0799810 "
            data[at+64:at+74] = b"MK-51059  "
            newer = (capture_case == "capture-release-conflict" and disc == 3) or (capture_case in ("capture-passport", "capture-two-releases") and disc >= 4)
            data[at+74:at+80] = b"V1.004" if newer else b"V1.003"
            if capture_case == "capture-invalid" and disc == 3:
                data[at+44] = ord("?")
            track.write_bytes(data)
        run(sys.executable, str(ROOT / "tools/gdi_optimize.py"),
            str(games / "Shenmue (2)/disc.gdi"), str(games / "Shenmue (2)-2048"))
        if capture_case == "capture-label-collision":
            long_title = "海" * 36
            for ordinal in range(1, 5):
                folder = games / (long_title if ordinal == 1 else f"{long_title} ({ordinal})")
                make_fixture(folder, b"SYNTHETIC RELEASE A" if ordinal < 3 else b"SYNTHETIC RELEASE B")
                track = folder / "track03.bin"
                data = bytearray(track.read_bytes())
                data[16+32:16+48] = f"0000 GD-ROM{1 if ordinal % 2 else 2}/2  ".encode()
                data[16+64:16+74] = b"KUI-1234  "
                track.write_bytes(data)
        for name in ("Shenmue II D1", "Shenmue II D2", "RE_CODE_VERONICA_D1", "RE_CODE_VERONICA_D2"):
            folder = games / name
            folder.mkdir()
            (folder / "selected.iso").write_bytes(b"SYNTHETIC IMAGE; LISTING ONLY")
    if enhanced:
        make_fixture(games / "Verified", b"SYNTHETIC VERIFIED")
        shutil.copytree(games / "Verified", games / "Copy")
        staging = base / "Staging"
        staging.mkdir()
        run(sys.executable, str(ROOT / "tools/gdi_optimize.py"),
            str(games / "Verified/disc.gdi"), str(staging / "Cooked"))
        covers = base / "KUI/covers"
        covers.mkdir()
        def chunk(kind, payload):
            return struct.pack(">I", len(payload)) + kind + payload + struct.pack(">I", zlib.crc32(kind + payload))
        red = bytes((255, 0, 0, 255)) * 2
        png = b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", struct.pack(">IIBBBBB", 2, 2, 8, 6, 0, 0, 0))
        png += chunk(b"IDAT", zlib.compress(b"\0" + red + b"\0" + red)) + chunk(b"IEND", b"")
        (covers / "assigned.png").write_bytes(png)
        (covers / "bad.png").write_bytes(b"NOT AN IMAGE")
    entries = []

    def walk(folder, relative):
        for path in sorted(folder.iterdir(), key=lambda p: p.name):
            name = relative / path.name
            entries.append(f"{'D' if path.is_dir() else 'F'} {name.as_posix()}")
            if path.is_dir():
                walk(path, name)
    for top in ("KUI", "Games") + (("Staging",) if enhanced else ()):
        entries.append(f"D {top}")
        walk(base / top, Path(top))
    (base / "manifest.txt").write_text("\n".join(entries) + "\n")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--case", action="append", choices=CASES)
    args = parser.parse_args()
    with tempfile.TemporaryDirectory(prefix="kui-games-library-") as temp:
        base = Path(temp)
        source = base / "fixture"
        fixture(source)
        enhanced = base / "enhanced-fixture"
        if any(case in EDITOR_CASES for case in args.case or CASES):
            fixture(enhanced, enhanced=True)
        formatter = None
        capture_sources = {}
        for case in args.case or CASES:
            if case in GROUP_CASES or case == "extracted-sources":
                capture_sources[case] = base / case
                fixture(capture_sources[case], capture_case=case)
        for kind in ("fat32", "exfat"):
            clean = base / f"{kind}-clean.img"
            mkfs = shutil.which("mkfs.fat" if kind == "fat32" else "mkfs.exfat")
            if mkfs:
                with clean.open("wb") as stream:
                    stream.truncate(96 * 1024 * 1024)
                run(mkfs, "-F", "32", str(clean)) if kind == "fat32" else run(mkfs, str(clean))
            else:
                if formatter is None:
                    formatter = private_formatter(base)
                print(run(str(formatter), kind, str(clean)).strip())
            checker = shutil.which("fsck.fat" if kind == "fat32" else "fsck.exfat")
            if not checker:
                print(f"NOTE {kind}: fsck unavailable; validating through production FatFs only")
            for case in args.case or CASES:
                card = base / f"{kind}-{case}.img"
                shutil.copyfile(clean, card)
                selected_source = capture_sources.get(case, enhanced if case in EDITOR_CASES else source)
                run(BINARY, str(card), str(selected_source), "seed", case)
                output = run(BINARY, str(card), str(selected_source), "check", case)
                assert f"PASS Games catalogue {case}; production writes stayed under KUI" in output
                for line in output.splitlines():
                    if line.startswith("EVIDENCE "):
                        print(f"{kind}/{case}: {line}")
                if checker:
                    run(checker, "-n", str(card))
                card.unlink()
                print(f"PASS {kind} saved Games catalogue: {case}")
    print("PASS saved Games catalogue images")


if __name__ == "__main__":
    main()
