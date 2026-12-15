#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Each object file's .text bytes from two GNU ld link maps, and the difference. usage: mapobj.py BASE.map NEW.map"""
import re,sys,collections
def objs(p):
    d=collections.Counter();sec=None
    lines=open(p,errors='replace').read().splitlines()
    i=0
    while i<len(lines):
        l=lines[i]
        m=re.match(r'^ (\.text\S*)\s*$',l)
        if m and i+1<len(lines):
            n=lines[i+1].split()
            if len(n)>=3 and n[0].startswith('0x'):
                d[n[2].split('/')[-1]]+=int(n[1],16)
            i+=2;continue
        m=re.match(r'^ (\.text\S*)\s+(0x[0-9a-f]+)\s+(0x[0-9a-f]+)\s+(\S+)',l)
        if m: d[m.group(4).split('/')[-1]]+=int(m.group(3),16)
        i+=1
    return d
a,b=objs(sys.argv[1]),objs(sys.argv[2])
t=0
for k in sorted(set(a)|set(b),key=lambda k:b[k]-a[k]):
    if b[k]!=a[k]: print('%+6d %s'%(b[k]-a[k],k)); t+=b[k]-a[k]
print('total',t, 'sum a',sum(a.values()),'sum b',sum(b.values()))
