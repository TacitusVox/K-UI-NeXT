#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""F-1 study: the model's check on itself. For every program whose start-up
call K-UI proves (the sizing study's why.json), compare the model's first
entry to the initializer (R4, R5, PR) with K-UI's proved pool and call.
usage: summ.py REPO BASE_JSONL"""
import json,sys,os,collections
EV=os.path.join(sys.argv[1],'docs/evidence/cdda-ef-sizing-2026-12-09/')
why=json.load(open(EV+'why.json'))
rows={}
for l in open(sys.argv[2]):
    r=json.loads(l); rows[r['id']]=r
P=0x1fffffff
cnt=collections.Counter(); bad=[]; unproved=[]
for gid,w in sorted(why.items()):
    r=rows.get(gid)
    if r is None: cnt['no row yet']+=1; continue
    hits=r.get('hits') or []
    proved=[s for s in w.get('sites',[]) if s.get('expr')==1]
    if w.get('call')==1 and proved:
        if not hits:
            cnt['proved, model did not reach: '+str(r.get('end') or r.get('error','')[:40] or ('inits %d'%len(r.get('inits',[]))))]+=1
            bad.append((gid,'noreach',r.get('end'),r.get('pc'),r.get('steps')))
            continue
        h=hits[0]
        ok=[s for s in proved if (int(h['r4'],16)&P)==(s['first']&P) and int(h['r5'],16)==s['bytes'] and (int(h['pr'],16)&P)==((s['jsr']+4)&P)]
        if ok:
            cnt['proved, model agrees (r4,r5,pr)']+=1
            if h['m4'] or h['m5']: cnt['  of which the model marks an argument']+=1
        else:
            cnt['proved, model DISAGREES']+=1
            bad.append((gid,'disagree',h['r4'],h['r5'],h['pr'],[( '%08x'%s['first'],'%x'%s['bytes'],'%08x'%(s['jsr']+4)) for s in proved]))
    else:
        unproved.append(gid)
for k,v in sorted(cnt.items()): print('%4d %s'%(v,k))
for b in bad: print(b)
print('unproved by K-UI with a row:',len(unproved))
