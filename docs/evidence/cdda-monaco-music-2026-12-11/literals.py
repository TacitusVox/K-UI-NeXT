#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Monaco music study: list every PC-relative load (mov.l @(disp,PC),Rn and
mov.w @(disp,PC),Rn) in a startup program whose literal names a timer, the
interrupt priority registers, the SCI or DMA channel 1, and every
`ldc Rn,VBR`. Prints addresses and register names only, no program bytes.
usage: python3 -I literals.py PROGRAM [BASE=8c010000]"""
import sys,struct
path=sys.argv[1]; base=int(sys.argv[2],16) if len(sys.argv)>2 else 0x8c010000
d=open(path,'rb').read()
NAMES={0xffd80000:'TOCR',0xffd80004:'TSTR',0xffd80008:'TCOR0',0xffd8000c:'TCNT0',0xffd80010:'TCR0',
       0xffd80014:'TCOR1',0xffd80018:'TCNT1',0xffd8001c:'TCR1',0xffd80020:'TCOR2',0xffd80024:'TCNT2',
       0xffd80028:'TCR2',0xffd8002c:'TCPR2',0xffd00000:'ICR',0xffd00004:'IPRA',0xffd00008:'IPRB',
       0xffd0000c:'IPRC',0xffe00000:'SCSMR1',0xffe00008:'SCSCR1',0xffe0001c:'SCSPTR1',
       0xffa00010:'SAR1',0xffa0001c:'CHCR1',0xffa00040:'DMAOR'}
def name(v):
    if v in NAMES: return NAMES[v]
    if 0xffd80000<=v<0xffd80030: return 'TMU+%02x'%(v-0xffd80000)
    return None
hits=[]
for off in range(0,len(d)-1,2):
    op=struct.unpack_from('<H',d,off)[0]; pc=base+off
    if (op&0xf0ff)==0x402e: hits.append((pc,'ldc r%d,vbr'%((op>>8)&15)))
    if (op&0xf000)==0xd000:
        t=((pc+4)&~3)+(op&0xff)*4-base
        if 0<=t<=len(d)-4:
            v=struct.unpack_from('<I',d,t)[0]; n=name(v)
            if n: hits.append((pc,'mov.l #%08x (%s),r%d'%(v,n,(op>>8)&15)))
    if (op&0xf000)==0x9000:
        t=pc+4+(op&0xff)*2-base
        if 0<=t<=len(d)-2:
            v=struct.unpack_from('<h',d,t)[0]&0xffffffff; n=name(v)
            if n: hits.append((pc,'mov.w #%08x (%s),r%d'%(v,n,(op>>8)&15)))
for pc,s in hits: print('%08x %s'%(pc,s))
