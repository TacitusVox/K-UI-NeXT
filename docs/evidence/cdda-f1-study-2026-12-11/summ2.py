#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""F-1 study: the model's result for the programs K-UI does not prove, by the
sizing study's subset, with K-UI's three pool refusals worked out from the
model's pool. usage: summ2.py REPO BASE_JSONL [subset...]"""
import json,sys,os,collections
EV=os.path.join(sys.argv[1],'docs/evidence/cdda-ef-sizing-2026-12-09/')
why=json.load(open(EV+'why.json')); sub=json.load(open(EV+'subsets.json'))
rows={}
for l in open(sys.argv[2]):
    r=json.loads(l); rows[r['id']]=r
P=0x1fffffff; LEASE=0x47000
def verdict(h,n):
    b=int(h['r4'],16)&P; s=int(h['r5'],16)
    out=[]
    if b%32 or s%32 or s<64: out.append('align/size')
    if b<0x0c010000+n: out.append('over-program')
    if b+s>0x0d000000 or b<0x0c000000: out.append('outside-ram')
    if s//4<LEASE+32: out.append('quarter')
    if b<0x0cf00000 and b+LEASE+64>0x0ce00000: out.append('meets-stage')
    return out
only=set(sys.argv[3:])
bysub=collections.defaultdict(list)
for gid in sorted(rows):
    if gid in sub: bysub[sub[gid]].append(gid)
for s in sorted(bysub):
    if only and s.split()[0] not in only: continue
    print('##',s,len(bysub[s]))
    for gid in bysub[s]:
        r=rows[gid]; w=why[gid]; hits=r.get('hits') or []
        if not hits:
            print('  %-58s inits %d  NO HIT  end=%s pc=%s steps=%s mb=%s hw=%s'%(gid[:58],len(r.get('inits',[])),r.get('end'),r.get('pc'),r.get('steps'),r.get('marked_branches'),r.get('hw_reads')))
            continue
        h=hits[0]
        v=verdict(h,w.get('n',0))
        later=[(x['r4'],x['r5'],x['pr']) for x in hits[1:]]
        print('  %-58s r4 %s r5 %s pr %s sp %s marks %d%d%d%d mb %d fw %d steps %d %s%s'%(gid[:58],h['r4'],h['r5'],h['pr'],h['sp'],h['m4'],h['m5'],h['mpr'],h['msp'],h['marked_branches'],h['firmware_calls'],h['steps'],','.join(v) or 'passes',('  LATER '+str(later)) if later else ''))
