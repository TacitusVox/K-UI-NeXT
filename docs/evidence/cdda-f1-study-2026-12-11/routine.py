#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""F-1 study: compare a program's instructions at ADDRESS with the reader's
26-instruction heap-restart routine template (include/kui/native_heap_restart.h).
Prints how many of the 26 positions differ, and which.
usage: routine.py GAMES number ADDRESS..."""
import sys,os,struct
OPS=[0x4f22,0x7ffc,0xd300,0x430b,0x0009,0xd200,0xd300,0x6522,0xd200,0x2539,0xd300,0xd100,0x6032,
     0xe3e0,0x251b,0x202b,0x2039,0x6403,0x3508,0x7420,0x2f02,0x75e0,0x7f04,0xd300,0x432b,0x4f26]
G,gid=sys.argv[1],sys.argv[2]
d0=[g for g in os.listdir(G) if g.startswith(gid+'-')][0]
ip=open(os.path.join(G,d0,'IP.BIN'),'rb').read(0x70);name=ip[0x60:0x70].decode().strip()
d=open(os.path.join(G,d0,name),'rb').read()
for a in sys.argv[3:]:
    at=int(a,16)-0x8c010000
    got=struct.unpack_from('<26H',d,at)
    diff=[]
    for i,(g,w) in enumerate(zip(got,OPS)):
        load=(w&0xf000)==0xd000
        if (g&0xff00 if load else g)!=(w&0xff00 if load else w): diff.append(i)
    print(d0[:40],a,'differs from the template at',len(diff),'of 26 positions:',diff)
