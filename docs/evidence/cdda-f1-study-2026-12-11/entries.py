#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""F-1 study: every static way into the allocator's initializer that the program's bytes show, for the given rows.
Counts only: aligned words that hold the initializer's address (the slot is one), PC-relative long loads of
each such word, and PC-relative branches (bsr, bra, bt, bf, bt/s, bf/s) whose target is the initializer's entry.
A data halfword can look like a branch, so a branch count is an upper bound.
usage: entries.py GAMES ROWS_JSON number..."""
import sys,os,struct,json
G,rowsfile=sys.argv[1],sys.argv[2]
rows={r['id'].split('-')[0]:r for r in json.load(open(rowsfile))}
BASE=0x8c010000
def phys(a): return a&0x1fffffff
for p in sys.argv[3:]:
    r=rows[p]; gid=r['id']
    ip=open(os.path.join(G,gid,'IP.BIN'),'rb').read(0x70);name=ip[0x60:0x70].decode().strip()
    d=open(os.path.join(G,gid,name),'rb').read();n=len(d)
    init=int(r['initializer'],16); slot=int(r['slot'],16)
    words=[BASE+at for at in range(0,n-3,4) if phys(struct.unpack_from('<I',d,at)[0])==phys(init)]
    loads=[]
    for at in range(0,n-1,2):
        op=struct.unpack_from('<H',d,at)[0]
        if (op&0xf000)==0xd000 and ((BASE+at+4)&~3)+4*(op&255) in words: loads.append(BASE+at)
    far=[];near=[]
    for at in range(0,n-1,2):
        op=struct.unpack_from('<H',d,at)[0]; pc=BASE+at
        if (op&0xe000)==0xa000:                       # bra, bsr
            disp=op&0xfff; disp-=0x1000 if disp&0x800 else 0
            if pc+4+2*disp==init: far.append(pc)
        elif (op&0xf900)==0x8900:                     # bt, bf, bt/s, bf/s
            disp=op&0xff; disp-=0x100 if disp&0x80 else 0
            if pc+4+2*disp==init: near.append(pc)
    print('%-30s initializer %08x | words holding its address %d (the slot %s) | long loads of them %d (the row\'s load %s) | '
          'bra or bsr to its entry %d | bt or bf to its entry %d'%(gid[:30],init,len(words),
          'only' if words==[slot] else 'and others',len(loads),'only' if loads==[int(r['load'],16)] else 'and others',
          len(far),len(near)))
