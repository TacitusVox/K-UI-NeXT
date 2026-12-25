#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""map_slots.py COMBINED_SLOTS STANDALONE_SLOTS: each disc of the B1 map round against the
track map (docs/cdda-b1-lease-home-study.md 6.1.3). With CD music Off and New (X), K-UI maps the
disc for the combined module first (games_retail.c map_tracks: a refusal if it is full), then,
if the standalone takes the launch, for the standalone (a remap only if its map is smaller).
A disc needs its track count plus its data tracks' pieces on the card (background_map_refusal);
each data track is at least one piece. The pieces on the owner's card are not known here, so
the table gives the least need and how many data pieces each map leaves room for."""
import json, sys
from pathlib import Path
combined, standalone = int(sys.argv[1]), int(sys.argv[2])
EV = Path(__file__).resolve().parents[1]
games = json.load(open(EV / "cd-audio-corpus-2026-11-20" / "games.json"))
REQUIRED = ["1147", "1324", "226", "232", "1358", "1359", "1314", "1393", "449"]
OPTIONAL = ["1322", "228", "230", "239"]
by = {g["id"].split("-")[0]: g for g in games}
limit = min(combined, standalone)
print("id\tset\ttitle\tregion\tproduct\tversion\ttracks\taudio\tdata\tleast_need\tcombined_slots\tstandalone_slots\tdata_pieces_allowed\tfits_if_each_data_track_one_piece")
bad = []
for i in REQUIRED + OPTIONAL:
    g = by[i]
    audio = g["hd_audio_tracks"] + g["ld_audio_tracks"]
    data = g["tracks"] - audio
    need = g["tracks"] + data
    allowed = limit - g["tracks"]
    fits = need <= limit
    if not fits and i in REQUIRED: bad.append(i)
    print("\t".join(map(str, [i, "required" if i in REQUIRED else "optional", g["title"], g["region"], g["product"],
                                g["version"], g["tracks"], audio, data, need, combined, standalone, allowed,
                                "yes" if fits else "NO"])))
print("required discs that cannot fit: %s" % (", ".join(bad) or "none"))
