#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Monaco music study: who reaches an address in a startup program.
For each ADDRESS, lists every literal-pool word that holds it (at any
2-byte offset), each `mov.l @(disp,PC),Rn` that loads such a word, and each
bsr/bra whose target is the address. Also prints the program's initial
32-bit word at each ADDRESS when it lies inside the file (else "bss").
Prints addresses only, no program bytes beyond those words.
usage: python3 -I refs.py PROGRAM ADDRESS... [--base 8c010000]"""
import sys,struct
args=sys.argv[1:]; base=0x8c010000
if '--base' in args:
    i=args.index('--base'); base=int(args[i+1],16); del args[i:i+2]
d=open(args[0],'rb').read(); want=[int(a,16) for a in args[1:]]
pools={}
for o in range(0,len(d)-3,2):
    v=struct.unpack_from('<I',d,o)[0]
    if v in want: pools.setdefault(v,[]).append(base+o)
loads={};branches={}
for o in range(0,len(d)-1,2):
    op=struct.unpack_from('<H',d,o)[0]; pc=base+o
    if (op&0xf000)==0xd000:
        t=((pc+4)&~3)+(op&0xff)*4
        for v,ps in pools.items():
            if t in ps: loads.setdefault(v,[]).append(pc)
    if (op&0xf000) in (0xa000,0xb000):
        disp=op&0xfff
        if disp&0x800: disp-=0x1000
        t=pc+4+disp*2
        if t in want: branches.setdefault(t,[]).append(('bsr' if op&0x1000 else 'bra',pc))
for v in want:
    o=v-base
    init='%08x'%struct.unpack_from('<I',d,o)[0] if 0<=o<=len(d)-4 else 'bss'
    print('%08x initial word %s' % (v,init))
    print('  literal words at: %s' % ' '.join('%08x'%p for p in pools.get(v,[])) or '  literal words at: none')
    print('  loaded by mov.l at: %s' % (' '.join('%08x'%p for p in loads.get(v,[])) or 'none'))
    print('  branched to by: %s' % (' '.join('%s@%08x'%b for b in branches.get(v,[])) or 'none'))
