# SPDX-License-Identifier: GPL-3.0-only
"""Early-SDK study: the input inventory. Hashes every one of the owner's 426 startup programs in place and
compares it with the corpus list (docs/evidence/cd-audio-corpus-2026-11-20/games.json); lists the early-SDK
programs (those driver_survey.py found an early driver in) with their full SHA-256 and library versions.
Prints ids, sizes, hashes and versions only.

usage: python3 -I inputs.py GAMES_DIR DRIVER.json"""
import hashlib, json, os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from shlib import REPO, corpus

games, driver = sys.argv[1:3]
paths, meta = corpus(games)
drv = json.load(open(driver))
banners = json.load(open(os.path.join(REPO, 'docs/evidence/cdda-coverage-plan-2026-12-09/banners.json')))
same = 0
digest = {}
for k in sorted(paths):
    b = open(paths[k], 'rb').read()
    digest[k] = hashlib.sha256(b).hexdigest()
    same += len(b) == meta[k]['program_bytes'] and digest[k] == meta[k]['program_sha256']
print('programs read: %d; equal to the corpus list (bytes and SHA-256): %d' % (len(paths), same))


def lib(k, name):
    v = banners.get(k, {}).get(name)
    return v[0].split()[0] if v else '-'


print('the early-SDK programs: id, bytes, SHA-256, syInt, pd, syMalloc, Shinobi, CD-DA tracks in the high area')
for k in sorted(k for k in drv if drv[k]['windows']):
    print('  %s %d %s %s %s %s %s %s' % (k, meta[k]['program_bytes'], digest[k], lib(k, 'syInt'), lib(k, 'pd'),
                                        lib(k, 'syMalloc'), lib(k, 'Shinobi'), meta[k].get('hd_audio_tracks')))
