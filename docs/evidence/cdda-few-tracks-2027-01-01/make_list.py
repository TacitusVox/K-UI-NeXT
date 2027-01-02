#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Group every regular disc with one to three CD audio tracks for testing.

Reads the corpus of 20 November 2026 and the K-UI answers of 19 December 2026,
and the host reading of the programs on hand (program-answers.tsv). Writes few-tracks.tsv.
Metadata only; no game bytes."""
import collections, csv, json
from pathlib import Path
here = Path(__file__).resolve().parent
ev = here.parent
games = json.loads((ev / 'cd-audio-corpus-2026-11-20/games.json').read_text())
games = games if isinstance(games, list) else games['games']
few = [g for g in games if 1 <= (g.get('hd_audio_tracks') or 0) <= 3]
read = {r['id']: r for r in csv.DictReader((here / 'program-answers.tsv').open(), delimiter='\t')}
sweep = {}
for line in (ev / 'cdda-default-on/sweep.tsv').read_text().splitlines()[1:]:
    answer, _, _, product, version = line.split('\t')[:5]
    sweep[' '.join(product.split()), version] = answer
titles = collections.defaultdict(set)
for g in few:
    titles[g['hd_audio_sectors']].add(g['title'])
# The three US discs the corpus lacks (us-cd-audio-survey-2026-11-10.json).
for ident, title, product, version, tracks, sectors in (
        ('US-T9706N-NBA-SHOWTIME', 'NBA SHOWTIME:NBA ON NBC', 'T-9706N', 'V1.003', 1, 319705),
        ('US-T36807N-OMIKRON', 'OMIKRON THE NOMAD SOUL', 'T36807N', 'V1.001', 1, 21239),
        ('US-T40212N-SOLDIER-OF-FORTUNE', 'SOLDIER OF FORTUNE', 'T40212N', 'V1.001', 2, 15326)):
    few.append({'id': ident, 'title': title, 'region': 'U', 'product': product, 'version': version,
                'hd_audio_tracks': tracks, 'hd_audio_sectors': sectors})
# Stopped at the start on the console on 11 December 2026 or 1 January 2027, or would stop the same way on the PC
# (docs/cdda-few-tracks-failures.md).
fails = {('T-9706D-50', 'V1.001'), ('T-9706N', 'V1.003')}
# The same, and fixed by CD music reader sm2 (docs/evidence/cdda-sound-memory-2-build): run on the console, not run.
done = {('T-9703N', 'V1.002'), ('T9712N', 'V1.001'), ('T41405N', 'V1.001'), ('T27903M', 'V1.001')}
fixed = {('T-9703N', 'V2.000'), ('T-9703D-50', 'V1.006')}
rows = []
for g in few:
    n = g['hd_audio_sectors']
    r = read.get(g['id'], {})
    answer = r.get('kui_2027_01_01') or sweep.get((' '.join(g['product'].split()), g['version']), 'not run')
    asks = r.get('program', 'not on hand')
    # The same exact length in five or more differently titled discs is filler.
    filler = len(titles[n]) >= 5 and n not in (1291,)
    if asks == 'never asks':
        group = 'skip: program never asks'
    elif g['product'].startswith('T36805D'):
        group = 'skip: console sent no request'
    elif asks in ('loader only', 'asks in second program'):
        group = 'K-UI starts it; the game is a second program'
    elif (g['product'], g['version']) in done:
        group = 'done: works on the console with reader sm2'
    elif (g['product'], g['version']) in fixed:
        group = 'fixed by reader sm2, not run'
    elif (g['product'], g['version']) in fails:
        group = 'needs a fix first: stops at the start'
    elif asks == 'holds the call; caller not found':
        group = 'test last: may never ask' if answer == 'READY' else 'K-UI refuses'
    elif asks == 'asks':
        group = 'test now' if answer == 'READY' else 'K-UI refuses'
    elif filler:
        group = 'skip: same filler track on many discs'
    elif n <= 975:
        group = 'skip: 13 seconds or less'
    elif n == 7740:
        group = 'skip: length of a track that is never asked for'
    elif n == 3877:
        group = 'skip: same track as the Japanese disc, never asked for'
    elif answer == 'READY':
        group = 'K-UI starts it; program not read'
    elif answer != 'not run':
        group = 'K-UI refuses'
    else:
        group = 'no K-UI answer; program not read'
    rows.append([group, g['title'], g['region'], g['product'], g['version'],
                 g['hd_audio_tracks'], f'{n/75:.1f}', answer, asks])
rows.sort(key=lambda r: (r[0], r[1], r[2], r[4]))
with (here / 'few-tracks.tsv').open('w', newline='') as out:
    w = csv.writer(out, delimiter='\t', lineterminator='\n')
    w.writerow('group title region product version tracks seconds kui_answer program'.split())
    w.writerows(rows)
for k, v in sorted(collections.Counter(r[0] for r in rows).items()):
    print(v, k)
print(len(rows), 'discs')
