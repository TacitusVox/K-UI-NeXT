#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""The inputs of the stream-port study: each of the eight discs' boot
program and sound driver files, by size and SHA-256.

usage: python3 -I inventory.py GAMES_DIR GAMES_JSON

GAMES_DIR is the `games` folder of the CD-audio bundle of 20 November 2026
(the owner's; read, never copied). GAMES_JSON is
docs/evidence/cd-audio-corpus-2026-11-20/games.json. Each program's hash is
checked against that record and against programs.py here. Printed: names,
sizes, hashes, the version text the sound library and the driver carry, and
the file names the program holds for its driver and its sound data. No game
bytes beyond those short texts.
"""
import hashlib
import json
import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from programs import BASE, PROGRAMS  # noqa: E402

TEXT = re.compile(rb"[\x20-\x7e]{6,}")


def driver_line(path):
    data = open(path, "rb").read()
    body = data[32:] if data[:4] == b"SDRV" else data
    return "%d bytes, SHA-256 %s; version %d.%02x.%02x, dated %s" % (
        len(data), hashlib.sha256(data).hexdigest(), body[0x20], body[0x21], body[0x22],
        body[0x50:0x5A].decode("ascii", "replace"))


def main():
    games_dir, games_json = sys.argv[1:3]
    record = {g["id"][:3]: g for g in json.load(open(games_json))}
    good = True
    for sha, row in sorted(PROGRAMS.items(), key=lambda item: item[1]["id"]):
        game = record[row["id"]]
        folder = os.path.join(games_dir, game["id"])
        image = open(os.path.join(folder, game["boot"]), "rb").read()
        found = hashlib.sha256(image).hexdigest()
        same = found == sha == game["program_sha256"] and len(image) == row["bytes"] == game["program_bytes"]
        good &= same
        print("== %s (%s, %s, %s, %s)" % (game["id"], game["title"], game["product"], game["region"], game["version"]))
        print("  %s: %d bytes, SHA-256 %s: %s" % (
            game["boot"], len(image), found, "as games.json and programs.py" if same else "DIFFERS"))
        print("  audio tracks in the high-density area: %d" % game["hd_audio_tracks"])
        for match in TEXT.finditer(image):
            text = match.group()
            low = text.lower()
            if low.startswith(b"sd ver") or low.startswith(b"sd for dc ver"):
                print("  sound library text at %08x: %s" % (BASE + match.start(), text.decode("ascii")))
            elif low.endswith(b".drv") or low.endswith(b".mlt"):
                print("  file name at %08x: %s" % (BASE + match.start(), text.decode("ascii")))
        for at, names, files in sorted(os.walk(folder)):
            for name in sorted(files):
                if name.upper().endswith(".DRV"):
                    where = os.path.relpath(os.path.join(at, name), folder)
                    print("  %s: %s" % (where, driver_line(os.path.join(at, name))))
    print("all eight programs are the recorded ones: %s" % ("yes" if good else "NO"))
    return 0 if good else 1


if __name__ == "__main__":
    sys.exit(main())
