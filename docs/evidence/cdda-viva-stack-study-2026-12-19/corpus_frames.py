# SPDX-License-Identifier: GPL-3.0-only
"""Count large fixed stack frames in every program of the CD music corpus.

Usage: python3 -I corpus_frames.py GAMES_DIR games.json OUT.txt

GAMES_DIR holds one folder per corpus entry (games.json 'id'), each with its
boot file ('boot'). Every file is read in place and its SHA-256 is checked
against games.json. Nothing of the files is written: only folder ids, file
offsets, sizes and counts.

The frame rule is frames.py's (docs/evidence/cdda-viva-stack-2026-12-19),
applied to the raw halfwords instead of a disassembly:
  - a 'sub Rm,r15' with 'sts.l pr,@-r15' among the three halfwords before it;
  - its size is the nearest load of Rm among the 40 halfwords before it
    (mov.w or mov.l from a PC-relative literal, or mov #imm).
The same rule is also applied to 'add Rm,r15' with a negative size, and
reported in its own column. Frames made any other way are not counted, so
the counts are lower bounds."""
import hashlib
import json
import os
import struct
import sys

KIB8 = 8192


def h16(b, o):
    return struct.unpack_from("<H", b, o)[0]


def literal_load(b, o, reg):
    op = h16(b, o)
    top = op >> 12
    if (op >> 8) & 15 != reg:
        return None
    if top == 0x9:  # mov.w @(disp,PC),Rn
        a = o + 4 + (op & 255) * 2
        if a + 2 <= len(b):
            v = h16(b, a)
            return v - 0x10000 if v & 0x8000 else v
    elif top == 0xD:  # mov.l @(disp,PC),Rn
        a = ((o & ~3) + 4) + (op & 255) * 4
        if a + 4 <= len(b):
            v = struct.unpack_from("<I", b, a)[0]
            return v - 0x100000000 if v & 0x80000000 else v
    elif top == 0xE:  # mov #imm,Rn
        v = op & 255
        return v - 0x100 if v & 0x80 else v
    return None


def frames(b):
    sub, add = [], []
    n = len(b) & ~1
    for o in range(0, n, 2):
        op = h16(b, o)
        if (op & 0xFF0F) not in (0x3F08, 0x3F0C):
            continue
        if not any(o - k >= 0 and h16(b, o - k) == 0x4F22 for k in (2, 4, 6)):
            continue
        reg = (op >> 4) & 15
        size = None
        for k in range(2, 82, 2):
            if o - k < 0:
                break
            size = literal_load(b, o - k, reg)
            if size is not None:
                break
        if size is None:
            continue
        if op & 0xF == 0x8 and size > 0:
            sub.append((size, o))
        elif op & 0xF == 0xC and size < 0:
            add.append((-size, o))
    return sub, add


def main():
    games_dir, games_json, out_path = sys.argv[1:4]
    corpus = json.load(open(games_json))
    rows = []
    bad_hash = 0
    for g in corpus:
        path = os.path.join(games_dir, g["id"], g["boot"])
        b = open(path, "rb").read()
        if len(b) != g["program_bytes"] or hashlib.sha256(b).hexdigest() != g["program_sha256"]:
            bad_hash += 1
        sub, add = frames(b)
        allf = sub + add
        big = sorted((f for f in allf if f[0] >= KIB8), reverse=True)
        rows.append((g["id"], g["boot"], max((f[0] for f in allf), default=0),
                     sum(1 for f in sub if f[0] >= KIB8), sum(1 for f in add if f[0] >= KIB8), big))
    out = open(out_path, "w")
    w = out.write
    w("programs %d; size or SHA-256 not as games.json: %d\n" % (len(rows), bad_hash))
    hit = [r for r in rows if r[3] + r[4]]
    w("programs with a fixed frame of 8 KiB or more: %d (sub form %d, add form %d)\n"
      % (len(hit), sum(1 for r in rows if r[3]), sum(1 for r in rows if r[4])))
    bands = ((8192, 16384), (16384, 32768), (32768, 1 << 31))
    for lo, hi in bands:
        w("  largest frame %6d..%-10d bytes: %d programs\n"
          % (lo, hi - 1, sum(1 for r in hit if lo <= r[2] < hi)))
    w("programs with two or more frames of 8 KiB or more: %d\n"
      % sum(1 for r in hit if r[3] + r[4] >= 2))
    two = [r for r in hit if len(r[5]) >= 2 and r[5][0][0] + r[5][1][0] > 0x7300]
    w("programs whose two largest frames together exceed the IP window"
      " (8C008100-8C00F400, 29,440 bytes): %d\n" % len(two))
    w("\nid | boot | largest frame | frames >= 8 KiB (sub, add) | file offsets of those frames\n")
    for r in sorted(hit, key=lambda r: -r[2]):
        offs = " ".join("%x:%d" % (o, s) for s, o in r[5][:6])
        w("%s | %s | %d | %d, %d | %s%s\n" % (r[0], r[1], r[2], r[3], r[4], offs,
                                              " ..." if len(r[5]) > 6 else ""))
    out.close()


if __name__ == "__main__":
    main()
