# SPDX-License-Identifier: GPL-3.0-only
# Shutokou Battle (J, trial, 6107134): its two copies of the system start-up, read in place. Prints addresses,
# counts and a few opcodes only. usage: python3 -I twin_start.py PROGRAM
import struct,sys
b=open(sys.argv[1],'rb').read();B=0x8c010000
h16=lambda a:struct.unpack_from('<H',b,a-B)[0]
h32=lambda a:struct.unpack_from('<I',b,a-B)[0]
assert len(b)==1089504
A,C,SPAN=0x8c0101a0,0x8c010340,0x146   # each copy: entry to its RTS's delay slot
def lit(a,op): return ((a+4)&~3)+4*(op&255)
diff=[]
for i in range(0,SPAN,2):
    x,y=h16(A+i),h16(C+i)
    if x==y: continue
    diff.append(i)
print('copies at %08x and %08x, %#x bytes each: %d halfwords differ'%(A,C,SPAN,len(diff)))
for i in diff: print('  +%03x: %04x %04x'%(i,h16(A+i),h16(C+i)))
same_lit=0;other=0
for i in range(0,SPAN,2):
    op=h16(A+i)
    if op&0xf000==0xd000:
        la,lb=lit(A+i,op),lit(C+i,h16(C+i))
        if h32(la)==h32(lb): same_lit+=1
        else: other+=1; print('  long load +%03x: literal %08x holds %08x; %08x holds %08x'%(i,la,h32(la),lb,h32(lb)))
print('long loads whose literals hold the same word: %d; different: %d'%(same_lit,other))
def words(v): return [B+o for o in range(0,len(b)-3,4) if struct.unpack_from('<I',b,o)[0] in (v,v|0x20000000)]
for name,v in (('copy A',A),('copy B',C)): print('words naming %s (%08x): %s'%(name,v,[hex(x) for x in words(v)]))
D=0x8c0106a0
print('words naming the selector %08x: %s'%(D,[hex(x) for x in words(D)]))
WD=set(words(D));calls=[]
for a in range(B,B+len(b)-2,2):
    op=h16(a)
    if op&0xf000==0xb000:
        d=op&0xfff;d=d-0x1000 if d&0x800 else d
        if a+4+2*d==D: calls.append(a)
    if op&0xf000==0xd000 and lit(a,op) in WD: calls.append(a)
print('BSR or loads reaching the selector: %s'%[hex(x) for x in calls])
for a in calls: print('  %08x: '%a+' '.join('%04x'%h16(a+2*k) for k in (-1,0,1)))
print('selector: R4 kept in R12 (%04x at %08x); copy A loaded at %08x (%04x), copy B at %08x (%04x)'%(
    h16(D+6),D+6,0x8c0106ca,h16(0x8c0106ca),0x8c0106f2,h16(0x8c0106f2)))
print('selector: R12 tested at %08x (%04x %04x); copy B only where R12 == 1 (%04x %04x at %08x)'%(
    0x8c0106c2,h16(0x8c0106c2),h16(0x8c0106c4),h16(0x8c0106ec),h16(0x8c0106ee),0x8c0106ec))
for s,c in ((0x8c010278,0x8c0101e8),(0x8c010418,0x8c010388)): print('heap slot %08x holds %08x; JSR at %08x: %04x %04x'%(s,h32(s),c,h16(c),h16(c+2)))
