#!/usr/bin/env python3
"""usage: refs.py <1ST_READ.BIN> <hexvalue>... : PC-relative mov.l loads of each literal, and bsr to it."""
import struct, sys
BASE=0x8C010000
data=open(sys.argv[1],'rb').read()
code=struct.unpack('<%dH'%(len(data)//2),data[:len(data)//2*2])
for t in sys.argv[2:]:
    target=int(t,16); out=[]
    for i,op in enumerate(code):
        pc=BASE+i*2
        if op&0xF000==0xD000:
            at=(pc&~3)+4+(op&0xFF)*4-BASE
            if 0<=at<=len(data)-4 and struct.unpack_from('<I',data,at)[0]==target: out.append('%08X mov.l r%d'%(pc,(op>>8)&15))
        if op&0xF000==0xB000:
            d=op&0xFFF
            if d&0x800: d-=0x1000
            if pc+4+d*2==target: out.append('%08X bsr'%pc)
    print('%08X: %s'%(target,', '.join(out) or 'none'))
