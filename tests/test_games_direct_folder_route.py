#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""A direct start whose game program is in a folder (docs/pack-quake3-cdda-spec.md, 5.1 and 7.3, K1).

The actual Games launcher (src/apps/games_retail.c) prepares launches on FAT32 and exFAT card images, in the
harness of tests/test_games_native_cdda_route.py. The disc is authored: a launcher, a folder of the root
directory with the game program in it, and a row that names both (direct.row, with the folder as its last
word), by wrapping the row lookup. Direct starts without a folder are that test's own cases.
Host decisions only: no console and no game.
"""
import hashlib
import sys
import tempfile
import zlib
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path[:0] = [str(ROOT / "tests"), str(ROOT / "tools")]
from test_games_native_cdda_route import (
    CDDA, CDDA_PATH, DIRECT_B, DIRECT_TARGET, DUAL_PATH, NEW_X, Cards, build, exec_reads, make_disc, refused, run,
    synthetic_cdda_module)

FOLDER = "PROGRAMS"
FOLDER_AT, FIRST = 26, 30           # sectors of track 3: the folder's directory, and the game program
GAME = bytes((n * 89 + (n >> 9) * 7 + 31) & 255 for n in range(6001))
STARTING = "CD music: this disc's launcher is skipped; starting "


def make_folder_disc(folder, change=None, row_folder=FOLDER):
    """make_disc's fixture with GAME.BIN in the folder PROGRAMS, and direct.row for the pair. change:
    'no folder'        the root directory has no PROGRAMS;
    'folder is a file' PROGRAMS is a file;
    'file is a folder' GAME.BIN in PROGRAMS is a folder;
    'larger', 'smaller' GAME.BIN's directory record has another size;
    'root only'        GAME.BIN is in the root directory and PROGRAMS has no such file;
    'no file'          neither has one.
    row_folder None, with 'root only': the row that names the root directory, as today's."""
    from games_fixture import record, RAW, DATA, SESSION
    make_disc(folder)
    track = folder / "track03.bin"
    raw = bytearray(track.read_bytes())
    at = lambda lba, offset=0: lba * RAW + 16 + offset

    def put(lba, offset, data):
        assert not any(raw[at(lba, offset):at(lba, offset) + len(data)])
        raw[at(lba, offset):at(lba, offset) + len(data)] = data

    for n in range(0, len(GAME), DATA):
        put(FIRST + n // DATA, 0, GAME[n:n + DATA])
    size = {"larger": len(GAME) + DATA, "smaller": len(GAME) - 1}.get(change, len(GAME))
    game = record(DIRECT_TARGET.encode("ascii") + b";1", SESSION + FIRST, size, change == "file is a folder")
    root = b""
    if change != "no folder":
        is_file = change == "folder is a file"
        root += record(FOLDER.encode("ascii") + (b";1" if is_file else b""), SESSION + FOLDER_AT, DATA, not is_file)
    if change == "root only":
        root += game
    put(20, 116, root)                          # after the directory's own two records and 1ST_READ.BIN's
    inside = (record(b"\0", SESSION + FOLDER_AT, DATA, True) + record(b"\1", SESSION + 20, DATA, True) +
              record(b"ANOTHER.BIN;1", SESSION + FIRST + 8, 100))
    put(FOLDER_AT, 0, inside + (b"" if change in ("root only", "no file") else game))
    ip = b"".join(bytes(raw[at(n):at(n) + DATA]) for n in range(16))
    launcher = b"".join(bytes(raw[at(n):at(n) + DATA]) for n in (21, 22))
    track.write_bytes(bytes(raw))
    (folder / "direct.row").write_text(
        f"KUI-TEST V1.000 JUE {zlib.crc32(ip):08x} {len(launcher)} {hashlib.sha256(launcher).hexdigest()} "
        f"{DIRECT_TARGET} {len(GAME)} {hashlib.sha256(GAME).hexdigest()}{' ' + row_folder if row_folder else ''}\n",
        encoding="ascii")
    return folder


def audit():
    from test_games_library_images import private_formatter
    from test_loader_probe_images import partition_image
    cases = []
    with tempfile.TemporaryDirectory(prefix="kui-direct-folder-") as temporary:
        work = Path(temporary)
        binary = build(work, direct=True)
        formatter = private_formatter(work)
        module = work / "module.kui"
        module.write_bytes(synthetic_cdda_module())
        for kind in ("fat32", "exfat"):
            volume, clean = work / f"{kind}.volume", work / f"{kind}.clean"
            run([formatter, kind, volume])
            partition_image(volume, clean, kind)
            cards = Cards(binary, work, kind, clean)

            def launch(name, reader=CDDA | NEW_X, **options):
                disc = make_folder_disc(work / f"{kind}-{name}", **options)
                [result] = cards.launches(disc, "cdda-reader", "off", [(CDDA_PATH, module), (DUAL_PATH, module)],
                                          [("ready", "whole", reader)])
                cases.append((kind, name))
                return result

            # In the folder: the game is the boot program, and all that is staged is what the same file in the
            # root directory gives.
            started = launch("in the folder")
            assert started.prepared and not started.refusal, started.stdout[-4000:]
            assert STARTING + FOLDER + "/" + DIRECT_TARGET in started.log, started.log
            assert started.map["boot_lba"] == 45000 + FIRST and started.map["boot_bytes"] == len(GAME)
            assert started.map["boot_crc"] == zlib.crc32(GAME) and started.report["bootfile"] == DIRECT_TARGET
            assert exec_reads(started, 4096) == [1] and exec_reads(started, len(GAME), FIRST) == [1]
            root = launch("in the root, a row without a folder", change="root only", row_folder=None)
            assert root.prepared and STARTING + DIRECT_TARGET in root.log, root.log
            assert root.payload == started.payload and root.report == started.report
            without = lambda launched: [line for line in launched.log if not line.startswith(STARTING)]
            assert without(root) == without(started)

            # Anything else there: today's refusal, the card as it was, and a line that names what was looked for.
            no_folder = f"CD music: the folder {FOLDER} is not in the root directory as reviewed ("
            no_file = f"CD music: {DIRECT_TARGET} is not in the folder {FOLDER} as reviewed ("
            for change, said in (("no folder", no_folder), ("folder is a file", no_folder),
                                 ("file is a folder", no_file), ("no file", no_file), ("root only", no_file),
                                 ("larger", no_file),
                                 ("smaller", f"CD music: {FOLDER}/{DIRECT_TARGET} has {len(GAME) - 1} bytes,"
                                             f" not the reviewed {len(GAME)}")):
                refusal = launch(change, change=change)
                refused(refusal, DIRECT_B)
                assert [line for line in refusal.log if line.startswith(said)], (change, refusal.log)
                assert not refusal.route["builds"] and exec_reads(refusal, len(GAME), FIRST) == [0]

            # CD music Off asks no row: the launcher starts.
            off = launch("CD music Off", reader=NEW_X)
            assert off.prepared and off.route["direct-candidates"] == 0 and off.map["boot_bytes"] == 4096
            assert not [line for line in off.log if line.startswith(STARTING) or FOLDER in line]
    return cases


if __name__ == "__main__":
    found = audit()
    print(f"PASS direct start from a folder: {len(found)} cases on FAT32 and exFAT")
