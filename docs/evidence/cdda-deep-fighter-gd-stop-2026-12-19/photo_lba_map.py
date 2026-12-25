#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Deep Fighter GD STOP study: map each photo's LBA onto the four pressings.

usage: python3 -I photo_lba_map.py <games folder>

Reads each pressing's startup-info.json (the corpus extractor's track and
file inventory) and disc.gdi in place, and its 1ST_READ.BIN only to hash
and compare it. Prints tracks, files and offsets; no game bytes.
"""
import hashlib
import json
import os
import sys

GAMES = sys.argv[1]
PROGRAMS = {
    "226": ("226-T17704D-05-DEEP-FIGHTER", "6df88948f8a95e79c1d62be816bd68e7289588afd74309943f1d61731b5e6193",
            "3b3c3884363d35c1df1240908ed929d11de66bc699378acba62b7643ff170af6",
            "214cc9a3a2a757b3e35611301f784a6e1556d976ba8bb028c0f83ca2d3863e8a"),
    "228": ("228-T17704D-09-DEEP-FIGHTER", "36e8b89de0a01bbb27e24b333a4e2e23ff5cc3fdea43183d0e22d2f440529953",
            "70873e80b8ab0c838009a3a8e1c3adcbb62503e336fd92ba44ea7d06ec9c5244",
            "0ae9638352789f3a7513248198a8f715293e22751bd0d2ee303cce5eb7080497"),
    "230": ("230-T17704D-18-DEEP-FIGHTER", "2081464dda70a3a1c28170bf82fdae9a0895e74bc528e7812dccce6ba6222641",
            "cdc3a584fc9fc73204c0a542a462bb105c6318dc74c2c79c3967dd44272561ab",
            "855bc609682c8782959b3c407116e3f334142bf9edf1ee112e928566a0af4536"),
    "232": ("232-T17705N-DEEP-FIGHTER", "c97ac5a5b6d1c2eaff761cde9e7353b6e9f6d2853ec8660b6ea0f31c4dc647c3",
            "3e6f85b9ab77c52096d0ca6e8f4826efc2996df6244fa5238c7a0232cc480f41",
            "214cc9a3a2a757b3e35611301f784a6e1556d976ba8bb028c0f83ca2d3863e8a"),
}
# photo: (LBA as shown, count, command, destination) from pages.txt
PHOTOS = [(1, 0x5750D, 8, 0x10, 0xAC4B5DA8), (2, 0xAF0F, 1, 0x11, 0x0C493A40),
          (3, 0x5AE68, 8, 0x10, 0xAC4B5DA8), (4, 0x5750D, 8, 0x10, 0xAC4B5FC8)]
RAW = 2352
NEEDED = 16 + 2048          # header + data the reader takes from each stored sector
CLUSTER = 131072            # the owner's card: exFAT, 128 KiB clusters [record]

info, gdi, program = {}, {}, {}
for gid, (folder, sha_bin, sha_info, sha_gdi) in PROGRAMS.items():
    base = os.path.join(GAMES, folder)
    for name, digest in (("1ST_READ.BIN", sha_bin), ("startup-info.json", sha_info), ("disc.gdi", sha_gdi)):
        if hashlib.sha256(open(os.path.join(base, name), "rb").read()).hexdigest() != digest:
            sys.exit("%s/%s differs from the hash this study read" % (folder, name))
    info[gid] = json.load(open(os.path.join(base, "startup-info.json"), encoding="utf-8"))
    rows = [line.split() for line in open(os.path.join(base, "disc.gdi"), encoding="utf-8").read().splitlines()[1:] if line.strip()]
    gdi[gid] = {int(r[0]): (int(r[1]), int(r[2]), int(r[3]), int(r[5])) for r in rows}
    program[gid] = open(os.path.join(base, "1ST_READ.BIN"), "rb").read()

print("# Inputs: 1ST_READ.BIN, startup-info.json and disc.gdi of the four pressings; hashes as in README.md")
print("\n## layouts (from disc.gdi: track, start LBA, type 4 data / 0 audio, stored sector bytes)")
for gid in PROGRAMS:
    d = info[gid]
    t = gdi[gid]
    print("%s %s %s %s: %d tracks; track 3 %d; track 19 %d (type %d); track 20 %d (type %d, %d bytes, file offset %d)" % (
        gid, d["product"], d["version"], d["region"], len(t), t[3][0], t[19][0], t[19][1], t[20][0], t[20][1], t[20][2], t[20][3]))
print("226 and 232 disc.gdi identical: %s" % (PROGRAMS["226"][3] == PROGRAMS["232"][3]))

print("\n## each photo's LBA on each pressing")
for photo, lba, count, command, dest in PHOTOS:
    print("\nphoto %d: CMD 0x%02X, LBA %05X (%d), count %d, DEST %08X" % (photo, command, lba, lba, count, dest))
    for gid in PROGRAMS:
        d = info[gid]
        tr = [t for t in d["tracks"] if t["start_lba"] <= lba < t["end_lba"]]
        files = sorted((e for e in d["inventory"] if not (e["flags"] & 2)), key=lambda e: e["lba"])
        hit = [e for e in files if e["lba"] <= lba < e["lba"] + (e["bytes"] + 2047) // 2048]
        if not tr:
            print("  %s: in no track (a read here is refused as a gap or out of range)" % gid)
            continue
        t = tr[0]
        kind = "data" if t["control"] & 4 else "audio"
        text = "  %s: track %d (%s, %d..%d), +%d" % (gid, t["number"], kind, t["start_lba"], t["end_lba"], lba - t["start_lba"])
        for e in hit:
            text += "; %s (LBA %d, %d bytes) sector +%d of %d" % (e["path"], e["lba"], e["bytes"], lba - e["lba"], (e["bytes"] + 2047) // 2048)
        if kind == "data":
            first = gdi[gid][t["number"]][3] + (lba - t["start_lba"]) * RAW
            last = gdi[gid][t["number"]][3] + (lba + count - 1 - t["start_lba"]) * RAW + NEEDED
            b0, b1 = first // 512, (last + 511) // 512 - 1
            c0, c1 = first // CLUSTER, (last - 1) // CLUSTER
            text += "; track file bytes %d..%d, 512-byte blocks %d..%d (%d), 128 KiB cluster %d..%d" % (
                first, last - 1, b0, b1, b1 - b0 + 1, c0, c1)
        print(text)

print("\n## TEXTURE.PAK on each pressing")
for gid in PROGRAMS:
    d = info[gid]
    tp = [e for e in d["inventory"] if e["path"].upper().endswith("TEXTURE.PAK")]
    t20 = gdi[gid][20][0]
    for e in tp:
        print("%s: %s LBA %d, %d bytes, track 20 +%d" % (gid, e["path"], e["lba"], e["bytes"], e["lba"] - t20))

print("\n## the four programs (load address 8C010000)")
for gid in PROGRAMS:
    print("%s: %d bytes" % (gid, len(program[gid])))
for a, b in (("226", "230"), ("226", "232"), ("226", "228")):
    x, y = program[a], program[b]
    n = min(len(x), len(y))
    diff = [i for i in range(n) if x[i] != y[i]]
    print("%s vs %s: sizes differ by %+d; %d of the first %d bytes differ%s" % (
        a, b, len(y) - len(x), len(diff), n,
        "" if not diff else " (from %08X to %08X)" % (0x8C010000 + diff[0], 0x8C010000 + diff[-1])))
print("photo 4 DEST - photo 1 DEST = %+#x" % (0xAC4B5FC8 - 0xAC4B5DA8))

print("\n## the pages' numbers as 32-bit words in the programs (4-byte aligned; literal pools are)")
LOOK = {0xAF0F: "LBA 44815", 0xAFA5: "FAD 44965", 0x5750D: "LBA 357645", 0x5AE68: "LBA 372328",
        0x0C493A40: "DEST 0C493A40", 0x8C493A40: "8C493A40", 0xAC493A40: "AC493A40",
        0x8C4B5DA8: "8C4B5DA8", 0xAC4B5DA8: "AC4B5DA8", 0x8C4B5FC8: "8C4B5FC8", 0xAC4B5FC8: "AC4B5FC8"}
for gid in PROGRAMS:
    b = program[gid]
    hits = {}
    for o in range(0, len(b) - 3, 4):
        v = int.from_bytes(b[o:o + 4], "little")
        if v in LOOK:
            hits.setdefault(LOOK[v], []).append(0x8C010000 + o)
    print("%s: %s" % (gid, "; ".join("%s at %s" % (k, " ".join("%08X" % a for a in v)) for k, v in sorted(hits.items())) or "none"))
