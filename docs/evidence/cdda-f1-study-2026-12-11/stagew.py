#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""F-1 study: which programs write into the reader's stage window
[0CE00000, 0CFF0000) before their first heap start-up call (the model's
base run). usage: stagew.py REPO BASE_JSONL"""
import json,sys,os,collections
repo,basef=sys.argv[1:3]
EV=os.path.join(repo,'docs/evidence/cdda-ef-sizing-2026-12-09/')
why=json.load(open(EV+'why.json')); sub=json.load(open(EV+'subsets.json'))
corpus=json.load(open(os.path.join(repo,'docs/evidence/cdda-d1-round/corpus-on.json')))
rows={}
for l in open(basef):
    r=json.loads(l); rows[r['id']]=r
n=collections.Counter(); hitlist=[]
for gid in sorted(rows):
    r=rows[gid]; hits=r.get('hits') or []
    if not hits: continue
    h=hits[0]; w=h['stage_writes']; lw=h.get('low_writes')
    proved=(why.get(gid,{}).get('heap')==1 and why.get(gid,{}).get('call')==1)
    grp='proved' if proved else sub.get(gid,'other').split()[0]
    n[(grp,'reached')]+=1
    if w[0]!='ffffffff':
        n[(grp,'writes')]+=1
        hitlist.append((grp,gid[:50],w,h['r4'],h['r5'],corpus.get(gid,{}).get('plan')))
for k in sorted(n): print(k,n[k])
for x in hitlist: print(x)
