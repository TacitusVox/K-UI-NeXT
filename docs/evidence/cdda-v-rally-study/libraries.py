#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Which discs the owner has already heard with CD music carry the same library code as the two V-Rally programs.

usage: B2_CORPUS=CORPUS python3 -I libraries.py CORPUS > outputs/libraries.txt

The list of heard discs, or copies of them, is the one of ../cdda-per-game-triage/standing.py. A routine is compared
from its first instruction to its first return, as bytes, with every word it only loads left out: the code must match,
the addresses may differ. Prints addresses, lengths, counts and folder names only.
"""
import glob
import importlib.util
import os
import struct
import sys

sys.dont_write_bytecode = True  # it loads two scripts of other evidence folders

HERE = os.path.dirname(os.path.abspath(__file__))
BASE = 0x8C010000
# title, address in 1314 (Test Drive V-Rally, U)
ROUTINES = [
    ("hardware start, the borrowed call", 0x8C20C484), ("controllers, start", 0x8C20647C),
    ("controllers, submit", 0x8C2222AC), ("picture mode", 0x8C210560), ("exit", 0x8C207434),
    ("memory cards, start", 0x8C224498), ("disc, start", 0x8C20A46C), ("disc, read a file", 0x8C205DC6),
    ("disc, contents", 0x8C20ADD2), ("disc, ask for the status", 0x8C20AE94), ("disc, play tracks", 0x8C20AF64),
    ("disc, pause", 0x8C20B212), ("disc, resume", 0x8C20B2CE), ("sound, start", 0x8C0BD3D2),
    ("sound, load the driver", 0x8C0BD4EA), ("sound, its interrupt", 0x8C0BCFE2), ("sound, open a port", 0x8C0BBF82),
    ("sound, play a port", 0x8C0BBAC4), ("sound, CD volume", 0x8C0BCCFC), ("sound, copy to its memory", 0x8C09F346)]


def module(name, path):
    spec = importlib.util.spec_from_file_location(name, os.path.join(HERE, "..", path))
    made = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(made)
    return made


def half(data, at):
    return struct.unpack_from("<H", data, at - BASE)[0]


def pieces(data, at):
    """the routine's code from its first instruction to its first return, without the words it loads and their padding"""
    end = at
    while half(data, end) != 0x000B and half(data, end) & 0xF0FF != 0x402B:
        end += 2
    end += 4
    loaded = set()
    for p in range(at - 0x420, end, 2):
        op = half(data, p)
        if op >> 12 == 0xD:
            word = (p & ~3) + 4 + 4 * (op & 0xFF)
            loaded.update((word, word + 2))
        elif op >> 12 == 9:
            loaded.add(p + 4 + 2 * (op & 0xFF))
        elif op >> 8 == 0xC7:
            loaded.add((p & ~3) + 4 + 4 * (op & 0xFF))
        elif op == 0xFFFF:
            loaded.add(p)
    out, first = [], None
    for p in range(at, end + 2, 2):
        if p in loaded or p >= end:
            if first is not None and p - first >= 16:
                out.append((first, p))
            first = None
        elif first is None:
            first = p
    return out


def find(data, start, runs, other):
    """the routine's address in another program, where every piece stands at the same distance, or None"""
    a, b = runs[0]
    key = data[a - BASE:b - BASE]
    at = other.find(key)
    while at >= 0:
        if all(other[at + x - a:at + y - a] == data[x - BASE:y - BASE] for x, y in runs):
            return BASE + at - (a - start)
        at = other.find(key, at + 2)
    return None


def main(corpus):
    folders = {os.path.basename(f).split("-")[0]: f for f in glob.glob(os.path.join(corpus, "games", "*"))}
    known = module("corpus", "cdda-b2-study-2026-12-05/corpus.py").load().values()
    paths = {v["id"].split("-")[0]: v["path"] for v in known}
    standing = module("standing", "cdda-per-game-triage/standing.py")
    heard = {k: open(paths[k], "rb").read() for k in sorted(standing.HEARD | standing.EVIDENCE) if k in paths}
    a, b = (open(os.path.join(folders[k], "1ST_READ.BIN"), "rb").read() for k in ("1314", "1393"))
    print("%d programs of discs heard with CD music, or copies of them" % len(heard))
    few = set()
    for title, at in ROUTINES:
        runs = pieces(a, at)
        twin = find(a, at, runs, b)
        assert twin
        same = [k for k, data in heard.items() if find(a, at, runs, data)]
        if title.startswith("sound"):
            few.update(same)
        print("  %-34s 1314 %08X  1393 %08X  %3d bytes of code, the same in %2d of them" % (
            title, at, twin, sum(y - x for x, y in runs), len(same)))
    print("discs whose sound library matches in at least one of its routines:")
    for k in sorted(few):
        print("  " + os.path.basename(folders[k]))
    for title, text in (("movie library", b"CRI SFD  Ver.1.21"), ("its file library", b"ADXF Ver.5.53")):
        assert text in a and text in b
        print("the same version of the %s: %s" % (title, " ".join(k for k in heard if text in heard[k])))
    for name in ("AUDIO64.DRV", "MANATEE2.DRV"):
        home = folders["1314"]
        mine = [open(os.path.join(home, f), "rb").read() for f in os.listdir(home) if f.upper() == name][0]
        same = []
        for k in heard:
            files = [os.path.join(folders[k], f) for f in os.listdir(folders[k])] if k in folders else []
            if mine in heard[k] or any(os.path.isfile(f) and os.path.getsize(f) == len(mine) and open(f, "rb").read() == mine
                                       for f in files):
                same.append(k)
        print("the same %s, on the disc or in the program: %s" % (name, " ".join(same)))


if __name__ == "__main__":
    main(sys.argv[1])
