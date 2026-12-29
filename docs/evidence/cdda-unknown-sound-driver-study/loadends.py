#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""loadends.py : every file load of Guilty Gear X with a fixed destination: name, size, place, and where its last whole sector
ends. The pairs (where the name lies, where it is loaded) were read at the two loaders' callers. (B2_CORPUS as in prog.py)"""
import os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from prog import P, inventory
p=P('ggx'); size=inventory('ggx')
def end(dst,n): return dst+((n+2047)//2048)*2048
fixed=[(0x8c0a1fec,0x0c373800),(0x8c0a2014,0x0c300000),(0x8c0a203c,0x0c32f000),(0x8c0a246c,0x0ce40800),(0x8c0a2984,0x0ce40800),(0x8c0a2aec,0x0ce39000),(0x8c0a2bec,0x0ce40800),(0x8c0a3968,0x0ce40800),(0x8c0a3fd0,0x0ce39000),(0x8c0a40d8,0x0ce40800),(0x8c0a60ec,0x0c373800),(0x8c0a7820,0x0c373800),(0x8c0a782c,0x0c83e000),(0x8c0a7838,0x0ce39000),(0x8c0a8618,0x0c373800),(0x8c0a8624,0x0c83e000),(0x8c0aa85e,0x8c129ae4),(0x8c0aa910,0x8c129ae4),(0x8c0aad80,0x0c373800),(0x8c0ab658,0x0ce39000),(0x8c0ab664,0x0c373800),(0x8c0ab670,0x0cc00000)]
for n,dst in fixed:
    s=p.cstr(n); b=size.get((s or '').upper()); print('%-14s -> %08x  %s'%(s,dst,'%8d ends %08x'%(b,end(dst,b)) if b else 'NOT IN THE INVENTORY'))
def table(base,dst,maxn=80,what=''):
    L=[]
    for i in range(maxn):
        v=p.r32(base+4*i)
        if not (0x8c010000<=v<p.end): break
        s=p.cstr(v); b=size.get((s or '').upper())
        if not b: 
            if s is None or not s.upper().endswith('.BIN'): break
            continue
        L.append((b,s))
    m=max(L) if L else None
    print('table %08x %s: %d names, largest %s -> %08x ends %08x'%(base,what,len(L),m,dst,end(dst,m[0])) if m else 'table %08x empty'%base)
table(0x8c0b7854,0x0ceec800,what='character select, left'); table(0x8c0b7854,0x0ceff000,what='character select, right')
table(0x8c0b1e1c,0x0c373800,what='player 1'); table(0x8c0b1e1c,0x0c83e000,what='player 2'); table(0x8c0b1e9c,0x0cd08800,what='stage')
b=[(size['BGM%02d.BIN'%n],n) for n in range(34) if 'BGM%02d.BIN'%n in size]
for n,t in sorted(b): print('tune BGM%02d.BIN  %8d bytes: to 0ce39000 ends %08x; to 0c190020 ends %08x'%(t,n,end(0x0ce39000,n),end(0x0c190020,n)))
