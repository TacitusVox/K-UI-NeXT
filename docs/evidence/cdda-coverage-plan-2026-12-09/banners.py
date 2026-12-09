#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Library banners in each startup program of the CD audio corpus.
usage: python3 -I banners.py GAMES_JSON GAMES_DIR > banners.json

Reads <GAMES_DIR>/<id>/<boot>, the boot file named in the corpus table
(docs/evidence/cd-audio-corpus-2026-11-20/games.json), and keeps only the
SDK and middleware version banners, "<name> Ver <version> Build:<date>", as
short strings. No game bytes are written."""
import json, os, re, sys
BANNER = re.compile(rb'([A-Za-z][A-Za-z0-9_]{0,15}(?: [A-Za-z][A-Za-z0-9_]{0,15})?)\s?Ver(?:sion)?[ .]?\s?([0-9][0-9A-Za-z.]*)\s?Build:\s?([A-Z][a-z]{2} ?[0-9 ]{1,2} [0-9]{4})')
EXTRA = {
    'Shinobi Library': re.compile(rb'Shinobi Library for Dreamcast Version ([0-9][0-9.a-z]*)'),
    'KallistiOS': re.compile(rb'KallistiOS ([0-9][0-9.a-z]*)'),
    'Windows CE': re.compile(rb'(W\x00i\x00n\x00d\x00o\x00w\x00s\x00 \x00C\x00E\x00)'),
}
games, root = sys.argv[1:3]
out = {}
for g in json.load(open(games)):
    gid = g['id']
    p = os.path.join(root, gid, g['boot'])
    if not os.path.isfile(p):
        out[gid] = None; continue
    b = open(p, 'rb').read()
    libs = {}
    for m in BANNER.finditer(b):
        name = m.group(1).decode().strip()
        libs.setdefault(name, set()).add('%s (%s)' % (m.group(2).decode().rstrip('.'), m.group(3).decode()))
    for name, rx in EXTRA.items():
        for m in rx.finditer(b):
            libs.setdefault(name, set()).add(m.group(1).decode('latin-1').replace('\x00', ''))
    out[gid] = {k: sorted(v) for k, v in sorted(libs.items())}
json.dump(out, sys.stdout, indent=1, sort_keys=True)
