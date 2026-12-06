#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""The two Sakatsuku programs: digests, sound drivers and track tables.

Usage: python3 -I sakatsuku_programs.py GAMES_DIR

GAMES_DIR is the CD audio corpus: one folder per disc, each with its boot
program, its driver files, disc.gdi and startup-info.json. This prints, for
the two Sakatsuku discs, each program's and driver's size, CRC-32 and
SHA-256, and each disc's track table. The CRC-32 is zlib's, the one K-UI's
extent_crc computes: MDK2's program, if present, is printed as the check
against K-UI's binding constant 682d90e3. Last, it counts the corpus's boot
programs of the same size. No game bytes are printed.
"""
import hashlib
import json
import os
import sys
import zlib

FOLDERS = ("1033-HDR-0126-SAKATUKUTOKUDAIGO", "1035-HDR-0183-SAKATUKUTOKUDAIGO2")
FILES = ("1ST_READ.BIN", "MANATEE.DRV", "DPETC/MANATEE.DRV", "NAMIHEI.DRV")
MDK2 = "682-T12502N-MDK2"
PREGAP = 150  # sectors before each high-density track after the first


def digest(path):
    with open(path, "rb") as f:
        data = f.read()
    return len(data), zlib.crc32(data) & 0xFFFFFFFF, hashlib.sha256(data).hexdigest()


def boot_program(folder):
    """The disc's boot program, as its startup record names it."""
    name = "1ST_READ.BIN"
    info = os.path.join(folder, "startup-info.json")
    if os.path.isfile(info):
        with open(info) as f:
            name = json.load(f).get("boot_path") or name
    path = os.path.join(folder, name)
    return path if os.path.isfile(path) else None


def tracks(folder):
    with open(os.path.join(folder, "disc.gdi")) as f:
        rows = [line.split() for line in f.read().splitlines()[1:] if line.split()]
    return [(int(r[0]), int(r[1]), int(r[2]), int(r[3])) for r in rows]


def main(root):
    for name in FOLDERS:
        folder = os.path.join(root, name)
        print("==", name)
        for rel in FILES:
            n, crc, sha = digest(os.path.join(folder, rel))
            print(f"{rel:18} {n:>9} bytes  crc32 {crc:08x}  sha256 {sha}")
        table = tracks(folder)
        print("tracks: number, start LBA, control (0 audio, 4 data), sector bytes")
        for i, (number, lba, control, size) in enumerate(table):
            line = f"  {number} {lba} {control} {size}"
            if control == 0 and lba >= 45000 and i + 1 < len(table):
                sectors = table[i + 1][1] - PREGAP - lba
                line += f"  audio, high density: {sectors} sectors, {sectors / 75:.2f} s"
            print(line)
    mdk2 = os.path.join(root, MDK2, "1ST_READ.BIN")
    if os.path.isfile(mdk2):
        n, crc, _ = digest(mdk2)
        print(f"check: {MDK2} program {n} bytes, crc32 {crc:08x} (K-UI binds 682d90e3)")
    size = os.path.getsize(os.path.join(root, FOLDERS[0], "1ST_READ.BIN"))
    discs = sorted(d for d in os.listdir(root) if os.path.isdir(os.path.join(root, d)))
    programs = [(d, boot_program(os.path.join(root, d))) for d in discs]
    found = [(d, p) for d, p in programs if p]
    same = [d for d, p in found if os.path.getsize(p) == size]
    print(f"corpus: {len(discs)} discs, {len(found)} boot programs found, "
          f"{len(same)} of {size} bytes:")
    for d in same:
        print("  ", d)


if __name__ == "__main__":
    if len(sys.argv) != 2:
        sys.exit(__doc__)
    main(sys.argv[1])
