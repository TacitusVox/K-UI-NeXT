# SPDX-License-Identifier: GPL-3.0-only
# The game's own steering step (8C0D5380..8C0D5416, integer code) run on tests/sh4_mini.py
import sys,struct  # usage: steering.py SECOND_BATTLE_1ST_READ.BIN REPOSITORY
sys.path.insert(0,sys.argv[2]+'/tests')
import sh4_mini
P=sys.argv[1]
code=open(P,'rb').read(); B=0x8c010000
f=lambda a:struct.unpack_from('<f',code,a-B)[0]
up,up2,lo,hi=f(0x8c0cfd94),f(0x8c0cfd98),f(0x8c0cfd9c),f(0x8c0cfda0)
print('curve: +%g a stick unit to 59, +%g after, limits %g..%g'%(up,up2,lo,hi))
T=[0]*256; v=0.0
for i in range(128):
    T[128+i]=int(v); T[128-i]=-int(v); v+=up2 if i>59 else up; v=max(lo,min(hi,v))
T[0]=-int(v)
print('wheel target at stick 32, 64, 96, 127:',[T[128+i] for i in (32,64,96,127)])
def steps(rate,a0,stick,brake=0):
    b=bytearray(code)
    if rate: struct.pack_into('<HH',b,0x8c0d5394-B,0xe700|rate,0xe700|min(127,2*rate))
    struct.pack_into('<256i',b,0x8c2c0a88-B,*T); m=sh4_mini.Machine(); m.map(B,b); m.map(0x8c500000,bytes(0x1000))
    rec=0x8c500100; m.write(rec,a0&0xffff,2); out=[]
    for n in range(400):
        m.r[12]=stick&0xffffffff; m.r[1]=stick&0xffffffff; m.r[9]=rec; m.r[11]=0; m.r[14]=brake; m.r[15]=0x8c500f00; m.pc=0x8c0d5380
        k=0
        while m.pc not in (0x8c0d5414,0x8c0d5416):
            m.step(); k+=1; assert k<100
        if m.pc==0x8c0d5414: m.write(rec,m.r[1]&0xffff,2)
        x=m.read(rec,2); x-=65536 if x&32768 else 0; out.append(x)
        if x==T[128+stick]: return n+1,out
    print("not reached",rate,a0,stick,out[:50]); raise SystemExit
for rate in (0,32,48,64):
    for name,a0,s in (('centre to full',0,127),('centre to half stick',0,64),('full left to full right',-T[255],127),('full back to half stick',T[255],64)):
        for br in (0,1):
            r=steps(rate,a0,s,br); print('rate',rate or '16 (as shipped)','brake' if br else '     ',name,r[0],'steps = %.2f s'%(r[0]/60),r[1][:3])
