# SPDX-License-Identifier: GPL-3.0-only
# Link check.S at 0x8c008300 as check.elf first, then run this beside it.
import os,sys,random; sys.path.insert(0,os.path.join(os.path.dirname(os.path.abspath(__file__)),'../../../tests'))
from sh4_mini import Machine
def crc(d):
    c=0
    for b in d:
        c^=b<<8
        for _ in range(8): c=((c<<1)^0x1021 if c&0x8000 else c<<1)&0xffff
    return c
step=[]
for i in range(256):
    c=crc(bytes([i])); step.append((c>>8|c<<8)&0xffff)
pair=[(c>>8)^step[c&255] for c in step]
rnd=random.Random(1); bad=0; m=Machine(); m.load_elf('check.elf')
b=lambda t:b''.join(x.to_bytes(2,'little') for x in t)
m.map(0x8c700000,b(step)); m.map(0x8c700200,b(pair)); area=m.map(0x8c710000,bytes(512)); m.map(0x8c720000,bytes(4096))
n0=0
for k in range(300):
    d=rnd.randbytes(512) if k else bytes(512); area[:]=d
    e0=m.executed; r=m.call(0x8c008300,0x8c710000,128,0x8c700000,0x8c700200,stack=0x8c721000); n=m.executed-e0
    want=crc(d); bad+= r!=((want>>8|want<<8)&0xffff) or bytes(area)!=d
print('300 blocks, wrong:',bad,'instructions a block:',n)
