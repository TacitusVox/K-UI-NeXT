# SPDX-License-Identifier: GPL-3.0-only
# Group F's early-SDK rows (the early-SDK study's 41) in a launch-check run over the 426: each row's first and
# repeat result and its last log lines, soundtrack discs (four or more CD tracks) marked.
# usage: python3 -I summarize.py REPO RUN.jsonl
import json,sys
repo,run=sys.argv[1],sys.argv[2]
ev=repo+'/docs/evidence'
L=json.load(open(ev+'/cdda-early-sdk-2026-12-12/outputs/landing.json'))
md={g['id']:g for g in json.load(open(ev+'/cd-audio-corpus-2026-11-20/games.json'))}
rows={json.loads(l)['id']:json.loads(l) for l in open(run)}
assert len(rows)==426 and set(L)<=set(rows)
for i in sorted(L,key=lambda k:(-(md[k]['hd_audio_tracks']>=4),int(k.split('-')[0]))):
    r=rows[i];g=md[i]
    print('%s\t%s %s %s\t%d CD tracks%s\t%s/%s\t%s'%(i,g['region'],g['product'],g['version'],g['hd_audio_tracks'],
        ' (soundtrack)' if g['hd_audio_tracks']>=4 else '',r['first']['result'],r['repeat']['result'],
        ' | '.join(r['first']['lines'][-2:])))
