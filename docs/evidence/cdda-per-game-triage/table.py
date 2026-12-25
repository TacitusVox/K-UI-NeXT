# SPDX-License-Identifier: GPL-3.0-only
# Per-game triage: one row per soundtrack disc (4 or more HD audio tracks) with K-UI's routed answer, the reader,
# the launch check's log, the group (groups_today.py's sort) and the program's CRC-32, read in place from the
# owner's corpus (B2_CORPUS). Prints ids, titles, products, sizes, CRC-32s, answers and flags only.
# usage: B2_CORPUS=... python3 -I table.py REPO GATES.jsonl ROUTED.jsonl > soundtrack.tsv
import json, sys, os, zlib
repo, gates, routed = sys.argv[1:4]
sys.path.insert(0, os.path.join(repo, 'docs/evidence/cdda-b2-study-2026-12-05')); import corpus
C = corpus.load()
G = {json.loads(l)['id']: json.loads(l) for l in open(gates)}
R = {json.loads(l)['id']: json.loads(l) for l in open(routed)}
meta = {g['id']: g for g in json.load(open(os.path.join(repo, 'docs/evidence/cd-audio-corpus-2026-11-20/games.json')))}
def group(g, r):
    if r['result'] == 'READY': return 'A'
    if g['sci'] != 1: return 'F'
    if not g['heap'] or not g['call'] or not g['release']: return 'E'
    if not g['layout']: return 'D'
    if g['record']: return 'C'
    return 'B'
def crc(p):
    c = 0
    with open(p, 'rb') as f:
        while True:
            b = f.read(1 << 20)
            if not b: break
            c = zlib.crc32(b, c)
    return '%08X' % c
print('\t'.join(['id', 'title', 'region', 'product', 'version', 'hd_tracks', 'tracks', 'bytes', 'crc32', 'driver', 'group', 'answer', 'reader', 'log']))
for i in sorted(meta):
    m = meta[i]
    if m['hd_audio_tracks'] < 4: continue
    r = R[i]; g = G[i]
    print('\t'.join(str(x) for x in [i, m['title'], m['region'], m['product'], m['version'], m['hd_audio_tracks'], m['tracks'],
          m['program_bytes'], crc(C[i]['path']), m['driver_family'], group(g, r), r['result'], r['reader'], ' | '.join(r['log'])]))
