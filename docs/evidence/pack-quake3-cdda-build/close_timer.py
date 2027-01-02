#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""What Quake III's file close does to timer 0, and what it does with the row's fourth halfword.

usage: close_timer.py Q3_USA.BIN     (the owner's file, read in place, never committed; run with python3 -I)

Runs the disc library's routine that closes a file (8C119C80) alone, on a small integer model of the SH-4, as on the
disc and with the halfword of include/kui/game_memory_fit_catalog.inc. Timer 0 begins as the library's own start
(8C0B6834) leaves it: control 2, reload all ones, running. Prints the writes to hardware registers and to memory outside
the file's own record and the stack (counts and places, no program code), and whether the reader's clock rule
(include/kui/toy_pilot_clock.h) still holds afterwards."""
import struct
import sys

PROGRAM = open(sys.argv[1], 'rb').read()
BASE, M, CLOSE, EDIT = 0x8C010000, 0xFFFFFFFF, 0x8C119C80, (0x109CB6, 0x9394, 0xA0CF)


def go(title, d, word):
    ram=bytearray(0x1000000);ram[0x10000:0x10000+len(d)]=d
    struct.pack_into('<I',ram,0xc000,word)
    H={0xffd80004:5,0xffd80008:M,0xffd80010:2,0xffd00004:0}
    h=0x8c900000
    struct.pack_into('<H',ram,0x900000+76,1)
    hw,mem=[],[]
    def rd(a,n,s=False):
        v=H.get(a,0) if a>=0xff000000 else int.from_bytes(ram[a&0xffffff:(a&0xffffff)+n],'little')
        return v|(M&~((1<<8*n)-1)) if s and v>>(8*n-1) else v
    def wr(a,n,v):
        v&=(1<<8*n)-1
        if a>=0xff000000: H[a]=v;hw.append('%08X=%X'%(a,v))
        else:
            ram[a&0xffffff:(a&0xffffff)+n]=v.to_bytes(n,'little')
            if not 0x8ff000<=a&0xffffff<0x901000: mem.append(a)
    r=[0]*16;r[4]=h;r[15]=0x8c8ffff0;r[14]=0;pr=0xdead;vbr=0x8c00f400;T=0;pc=0x8c119c80
    sx=lambda v,b:v-(1<<b) if v>>(b-1)&1 else v
    def step(pc,slot=False):
        nonlocal pr,T
        op=rd(pc,2);n=op>>8&15;m=op>>4&15;k=op&15;nx=pc+2
        t=op>>12
        if t==0xe:r[n]=sx(op&255,8)&M
        elif t==0xd:r[n]=rd(((pc+4)&~3)+4*(op&255),4)
        elif t==9:r[n]=rd(pc+4+2*(op&255),2,True)
        elif t==7:r[n]=(r[n]+sx(op&255,8))&M
        elif t==5:r[n]=rd(r[m]+4*k,4)
        elif t==1:wr(r[n]+4*k,4,r[m])
        elif t==0xa:
            step(pc+2,True);return pc+4+2*sx(op&4095,12)
        elif t==0xb:raise SystemExit('bsr')
        elif t==0xc and n==8:T=int(r[0]&op&255==0)
        elif t==0xc and n==9:r[0]&=op&255
        elif t==0xc and n==0xb:r[0]|=op&255
        elif t==8 and n==8:T=int(r[0]==sx(op&255,8)&M)
        elif t==8 and n in(9,0xb,0xd,0xf):
            take=(T==1)==(n in(9,0xd));to=pc+4+2*sx(op&255,8)
            if n>=0xd:step(pc+2,True);return to if take else pc+4
            return to if take else nx
        elif t==2:
            if k==0:wr(r[n],1,r[m])
            elif k==1:wr(r[n],2,r[m])
            elif k==2:wr(r[n],4,r[m])
            elif k==6:r[n]-=4;wr(r[n],4,r[m])
            elif k==8:T=int(r[n]&r[m]==0)
            elif k==9:r[n]&=r[m]
            elif k==0xa:r[n]^=r[m]
            elif k==0xb:r[n]|=r[m]
            else:raise Exception(hex(op))
        elif t==6:
            v=r[m]
            if k==0:r[n]=rd(v,1,True)
            elif k==1:r[n]=rd(v,2,True)
            elif k==2:r[n]=rd(v,4)
            elif k==3:r[n]=v
            elif k==6:r[n]=rd(v,4);r[m]=(v+4)&M
            elif k==0xc:r[n]=v&255
            elif k==0xd:r[n]=v&65535
            else:raise Exception(hex(op))
        elif t==3:
            if k==8:r[n]=(r[n]-r[m])&M
            elif k==0xc:r[n]=(r[n]+r[m])&M
            elif k==0:T=int(r[n]==r[m])
            else:raise Exception(hex(op))
        elif t==0:
            if k==0xd:r[n]=rd(r[0]+r[m]&M,2,True)
            elif k==5:wr(r[0]+r[n]&M,2,r[m])
            elif op&255==0x22:r[n]=vbr
            elif op==9:pass
            elif op==0xb:step(pc+2,True);return pr
            else:raise Exception(hex(op))
        elif t==8 and n==5:r[0]=rd(r[m]+2*k,2,True)
        elif t==4:
            l=op&255
            if l==0x22:r[n]-=4;wr(r[n],4,pr)
            elif l==0x26:pr=rd(r[n],4);r[n]+=4
            elif l==0:T=r[n]>>31;r[n]=r[n]<<1&M
            elif l==8:r[n]=r[n]<<2&M
            elif l==0x18:r[n]=r[n]<<8&M
            elif l==0x28:r[n]=r[n]<<16&M
            elif l==0x19:r[n]>>=8
            elif l==0x29:r[n]>>=16
            elif l==0x21:T=r[n]&1;r[n]=sx(r[n],32)>>1&M
            elif k==0xc:
                s=sx(r[m],32)
                r[n]=(r[n]<<(s&31) if s>=0 else sx(r[n],32)>>((-s)&31 or 32))&M
            else:raise Exception(hex(op))
        else:raise Exception('%x %x'%(pc,op))
        return nx
    c=0
    while pc!=0xdead and c<2000:pc=step(pc);c+=1
    assert pc==0xdead and r[15]==0x8c8ffff0 and struct.unpack_from('<H',ram,0x900000+76)[0]==0
    clock=((H[0xffd80010]&0x27)^2|(H[0xffd80004]&1)^1|(~H[0xffd80008]&M))==0
    print('%s, the word at 8C00C000 %08X: returns after %d steps, the record marked closed'%(title,word,c))
    print('  hardware: %s'%(' '.join(hw) or 'nothing written'))
    print('  other memory: %s'%(' '.join('%08X'%a for a in mem) or 'nothing written'))
    print('  timer 0: control %02X, so %d counts a second%s; the reader\'s clock rule %s'%(H[0xffd80010],
        50000000>>(2+2*(H[0xffd80010]&7)),', with an interrupt' if H[0xffd80010]&0x20 else '','holds' if clock else 'FAILS'))
    return clock


edited=bytearray(PROGRAM)
assert struct.unpack_from('<H',edited,EDIT[0])[0]==EDIT[1]
struct.pack_into('<H',edited,EDIT[0],EDIT[2])
# 41474553: what the game's own first instructions fill 8C00C000 up with; 0: as if they had not
for word in (0x41474553,0):
    assert not go('as on the disc',PROGRAM,word) and go('with the halfword',edited,word)
print('PASS')
