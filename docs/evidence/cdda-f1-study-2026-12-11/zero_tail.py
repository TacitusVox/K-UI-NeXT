#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""F-1 study: for a program whose pool begins inside its own file, how the
file looks from the pool's start to its end: the run of zero bytes before the
pool, and where the bytes that are not zero lie. Prints offsets, counts and
the one closing word. usage: zero_tail.py REPO GAMES BASE_JSONL number..."""
import json,sys,os,struct
EV=os.path.join(sys.argv[1],'docs/evidence/cdda-ef-sizing-2026-12-09/')
G=sys.argv[2].rstrip('/')+'/'
why=json.load(open(EV+'why.json'))
rows={}
for l in open(sys.argv[3]):
    r=json.loads(l); rows[r['id']]=r
P=0x1fffffff
for gid in sys.argv[4:]:
    gid=[g for g in rows if g.startswith(gid+'-')][0]
    r=rows[gid]; h=r['hits'][0]; n=why[gid]['n']
    b=int(h['r4'],16)&P
    d=G+gid
    ip=open(d+'/IP.BIN','rb').read(0x70); name=ip[0x60:0x70].decode().strip()
    data=open(d+'/'+name,'rb').read()
    off=b-0x0c010000
    nzpos=[i for i in range(off,len(data)) if data[i]]
    # how long is the zero run that ends at the pool start (going backwards)?
    k=off
    while k>0 and data[k-1]==0: k-=1
    print('%-40s pool file-offset %x; zeros before pool: %d; nonzero at tail offsets %s (from file end: %s); word %s'%(gid[:40],off,off-k,[hex(i-off) for i in nzpos],[hex(len(data)-i) for i in nzpos],data[nzpos[0]:nzpos[0]+4].hex() if nzpos else ''))
