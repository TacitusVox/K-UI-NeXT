#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""F-1 study: count the words naming ADDRESS and the BSR/BRA reaching it.
usage: callers2.py GAMES number ADDRESS..."""
import sys,os,struct
G,p=sys.argv[1],sys.argv[2]
gid=[g for g in os.listdir(G) if g.startswith(p+'-')][0]
ip=open(os.path.join(G,gid,'IP.BIN'),'rb').read(0x70);name=ip[0x60:0x70].decode().strip()
d=open(os.path.join(G,gid,name),'rb').read();n=len(d)
for a in sys.argv[3:]:
    fa=int(a,16)
    words=['%08x'%(0x8c010000+o) for o in range(0,n-3,4) if (struct.unpack_from('<I',d,o)[0]&0x1fffffff)==(fa&0x1fffffff)]
    bsr=[]
    for o in range(0,n-1,2):
        op=struct.unpack_from('<H',d,o)[0]
        if (op&0xe000)==0xa000:
            disp=op&0xfff
            if disp&0x800: disp-=0x1000
            if 0x8c010000+o+4+2*disp==fa: bsr.append('%08x'%(0x8c010000+o))
    print(gid[:36],a,'words',words,'branches',bsr)
