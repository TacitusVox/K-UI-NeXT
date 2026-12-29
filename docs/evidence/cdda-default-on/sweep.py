#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""The last sweep of 27 December 2026: of the 426 regular discs with a high-density CD track in the upload of 20 November,
those outside the 183 (one to three such tracks) with more than 100 s of them, and K-UI's launch answer of 19 December."""
import csv
import json
from pathlib import Path

E = Path(__file__).resolve().parents[1]
games = {g["id"]: g for g in json.load(open(E / "cd-audio-corpus-2026-11-20/games.json"))}
counted = {r["id"] for r in csv.DictReader(open(E / "cdda-per-game-triage/outputs/soundtrack.tsv"), delimiter="\t")}
routed = [json.loads(line) for line in open(E / "cdda-per-game-triage/outputs/routed426.jsonl")]
rest = [r for r in routed if r["id"] not in counted]
long = [(r, games[r["id"]]) for r in rest if games[r["id"]]["hd_audio_sectors"] > 7500]
print(f"{len(routed)} discs, {len({games[r['id']]['title'] for r in routed})} titles as written; {len(counted)} counted, "
      f"{len({games[i]['title'] for i in counted})} titles; {len(rest)} not, {len(long)} of them over 100 s")
for r, g in sorted(long, key=lambda x: (x[0]["result"] != "READY", x[1]["title"], x[1]["region"])):
    print("\t".join([r["result"], g["title"], g["region"], g["product"], g["version"], str(g["hd_audio_tracks"]),
                     f"{g['hd_audio_sectors'] / 75:.0f} s"]))
