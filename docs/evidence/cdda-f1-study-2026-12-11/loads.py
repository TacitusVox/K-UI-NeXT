#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""F-1 study: every PC-relative long load whose literal is at ADDRESS.
usage: loads.py GAMES number ADDRESS..."""
import sys,os,struct
G,p=sys.argv[1],sys.argv[2]
gid=[g for g in os.listdir(G) if g.startswith(p+'-')][0]
ip=open(os.path.join(G,gid,'IP.BIN'),'rb').read(0x70);name=ip[0x60:0x70].decode().strip()
d=open(os.path.join(G,gid,name),'rb').read();n=len(d)
for a in sys.argv[3:]:
    lit=int(a,16); out=[]
    for pc in range(max(0x8c010000,lit-1024),lit,2):
        op=struct.unpack_from('<H',d,pc-0x8c010000)[0]
        if (op&0xf000)==0xd000 and ((pc+4)&~3)+4*(op&255)==lit: out.append(('%08x'%pc,(op>>8)&15))
    print(gid[:30],a,out)
