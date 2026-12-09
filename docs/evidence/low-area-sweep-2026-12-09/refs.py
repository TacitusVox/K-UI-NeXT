# SPDX-License-Identifier: GPL-3.0-only
import sys, struct
BASE=0x8C010000
d=open(sys.argv[1],'rb').read()
for t in [int(x,16) for x in sys.argv[2:]]:
    words=[BASE+i for i in range(0,len(d)-3,4) if struct.unpack_from('<I',d,i)[0] in (t, t|0x20000000)]
    lits=[]
    for w in words:
        for i in range(0,len(d)-1,2):
            op=d[i]|d[i+1]<<8
            if op>>12==0xD and (((BASE+i+4)&~3)+(op&0xFF)*4)==w: lits.append('%08X'%(BASE+i))
    bsr=[]
    for i in range(0,len(d)-1,2):
        op=d[i]|d[i+1]<<8
        if op>>12 in (0xB,0xA):
            dd=op&0xFFF; dd=dd-0x1000 if dd&0x800 else dd
            if BASE+i+4+dd*2==t: bsr.append('%s%08X'%('bsr ' if op>>12==0xB else 'bra ',BASE+i))
    print('%08X'%t,'words',['%08X'%w for w in words],'loaded at',lits,'branches',bsr)
