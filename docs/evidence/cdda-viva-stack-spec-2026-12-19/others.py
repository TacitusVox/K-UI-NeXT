# SPDX-License-Identifier: GPL-3.0-only
"""Viva stack spec: which corpus programs the change's keys can select.

Usage: python3 -I others.py GAMES_DIR games.json OUT.txt
Reads each corpus boot file in place for its CRC-32 and SHA-256 and writes
counts and corpus folder names only. The keys, all Viva's:
  - the memory-fit row: product, version, area, size and CRC-32;
  - the stage's IP edit: that row plus K-UI's Viva record (size and SHA-256);
  - the start row and the record pin (kui_native_viva_start): size 1581356
    and the start row's load 8C0B1480, under the image's SHA-256;
  - K-UI's trial row: product, version, region, size, CRC-32 and SHA-256."""
import hashlib
import json
import os
import sys
import zlib

SIZE, CRC = 1581356, 0x148A42B9
SHA = "de2e2d76fb01b50df1b82b51576fcbad88b3266448a4801133317b54178b884c"


def main():
    games_dir, games_json, out_path = sys.argv[1:4]
    corpus = json.load(open(games_json))
    size = crc = sha = prod = both = 0
    names = []
    bad = 0
    for g in corpus:
        b = open(os.path.join(games_dir, g["id"], g["boot"]), "rb").read()
        h = hashlib.sha256(b).hexdigest()
        if len(b) != g["program_bytes"] or h != g["program_sha256"]:
            bad += 1
        c = zlib.crc32(b) & 0xFFFFFFFF
        s, k, x = len(b) == SIZE, c == CRC, h == SHA
        p = g["product"].replace(" ", "") in ("T-45003D50",)
        size += s
        crc += k
        sha += x
        prod += p
        if s and k:
            both += 1
            names.append(g["id"])
    out = open(out_path, "w")
    w = out.write
    w("programs %d; size or SHA-256 not as games.json: %d\n" % (len(corpus), bad))
    w("size %d bytes: %d\n" % (SIZE, size))
    w("CRC-32 %08X: %d\n" % (CRC, crc))
    w("size and CRC-32 (the memory-fit row's file key): %d (%s)\n" % (both, " ".join(names)))
    w("SHA-256 %s...%s: %d\n" % (SHA[:8], SHA[-4:], sha))
    w("product T-45003D50: %d\n" % prod)
    out.close()


if __name__ == "__main__":
    main()
