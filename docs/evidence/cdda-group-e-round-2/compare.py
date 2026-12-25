# SPDX-License-Identifier: GPL-3.0-only
# Group E round 2: compare two step 0 JSONL runs (first and repeat launch: result, record digest, log lines).
# usage: python3 -I compare.py BEFORE.jsonl AFTER.jsonl
import json,sys
def load(p):
    r={}
    for l in open(p):
        d=json.loads(l); r[d['id']]=d
    return r
a=load(sys.argv[1]); b=load(sys.argv[2])
def key(d,k): 
    f=d.get(k,{}); return (f.get('result'),f.get('record'),tuple(f.get('lines',[])))
from collections import Counter
print('before', sys.argv[1].split('/')[-1], dict(Counter(d['first']['result'] for d in a.values())))
print('after ', sys.argv[2].split('/')[-1], dict(Counter(d['first']['result'] for d in b.values())))
ch=[i for i in sorted(set(a)|set(b)) if i not in a or i not in b or key(a[i],'first')!=key(b[i],'first') or key(a[i],'repeat')!=key(b[i],'repeat')]
print('changed',len(ch))
for i in ch:
    print(' ',i,':',a.get(i,{}).get('first',{}).get('result'),a.get(i,{}).get('first',{}).get('lines'),'->',b.get(i,{}).get('first',{}).get('result'),b.get(i,{}).get('first',{}).get('lines'))
