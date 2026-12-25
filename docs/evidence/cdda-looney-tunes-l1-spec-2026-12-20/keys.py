# SPDX-License-Identifier: GPL-3.0-only
"""docs/cdda-looney-tunes-l1-spec.md: which corpus programs the change's keys can select.

Usage: python3 -I -B keys.py GAMES_DIR games.json OUT.txt
Reads each corpus boot file in place for its size, CRC-32 and SHA-256 and
writes counts and corpus folder names only. The keys:
  - the memory-fit row (reader S): product T15108D, version V1.001, area E,
    size 2,217,196 and CRC-32 BDDED551 (SPACERACE.BIN, a second program on
    its disc, outside the corpus's boot files);
  - K-UI's trial row: product, version and region (the disc), the launcher's
    size 108,344 (the size the selector sees), SPACERACE.BIN's CRC-32 and
    SHA-256 (the whole-program check after the direct start)."""
import hashlib
import json
import os
import sys
import zlib

FIT_SIZE, FIT_CRC = 2217196, 0xBDDED551
FIT_SHA = "9183b340df1c1426fc6f3fcd98e15ed5623cb228b4f846f95b8b34cdb8b95c10"
LAUNCHER = 108344


def main():
    games_dir, games_json, out_path = sys.argv[1:4]
    corpus = json.load(open(games_json))
    n = {k: 0 for k in ("bad", "fit_size", "fit_crc", "fit_both", "fit_sha", "product",
                        "disc", "launcher_size")}
    disc = []
    for g in corpus:
        b = open(os.path.join(games_dir, g["id"], g["boot"]), "rb").read()
        h = hashlib.sha256(b).hexdigest()
        n["bad"] += len(b) != g["program_bytes"] or h != g["program_sha256"]
        c = zlib.crc32(b) & 0xFFFFFFFF
        n["fit_size"] += len(b) == FIT_SIZE
        n["fit_crc"] += c == FIT_CRC
        n["fit_both"] += len(b) == FIT_SIZE and c == FIT_CRC
        n["fit_sha"] += h == FIT_SHA
        p = g["product"].strip() == "T15108D"
        n["product"] += p
        if p and g["version"] == "V1.001" and g["region"] == "E":
            n["disc"] += 1
            disc.append("%s (boot %d bytes)" % (g["id"], len(b)))
        n["launcher_size"] += len(b) == LAUNCHER
    with open(out_path, "w") as out:
        w = out.write
        w("programs %d; size or SHA-256 not as games.json: %d\n" % (len(corpus), n["bad"]))
        w("memory-fit row: size %d: %d; CRC-32 %08X: %d; both: %d; SHA-256 %s...%s: %d\n" % (
            FIT_SIZE, n["fit_size"], FIT_CRC, n["fit_crc"], n["fit_both"], FIT_SHA[:8], FIT_SHA[-4:],
            n["fit_sha"]))
        w("product T15108D: %d\n" % n["product"])
        w("trial row's disc key (T15108D, V1.001, E): %d (%s)\n" % (n["disc"], "; ".join(disc)))
        w("boot files of %d bytes (the trial row's size): %d\n" % (LAUNCHER, n["launcher_size"]))


if __name__ == "__main__":
    main()
