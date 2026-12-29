# SPDX-License-Identifier: GPL-3.0-only
"""The model's disc from a game's startup-info.json: tracks, and files by name, first sector and size.
Only files that are on hand hold their bytes; every other file reads as zeros. usage: make_disc.py GAME_DIR > DISC"""
import json, os, sys
d = os.path.abspath(sys.argv[1]); j = json.load(open(os.path.join(d, 'startup-info.json')))
for t in j['tracks']: print('track', t['number'], t['start_lba'])
for f in j['inventory']:
    p = os.path.join(d, f['path'])
    print(f['path'], f['lba'], f['bytes'], p if os.path.exists(p) else '')
