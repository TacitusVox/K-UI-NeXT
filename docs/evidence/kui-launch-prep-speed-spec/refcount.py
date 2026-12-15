# SPDX-License-Identifier: GPL-3.0-only
# usage: python3 -I refcount.py EXECUTABLE [BYTES]  (V8: BYTES 3400128, the zero-tail prefix)
# Counts only (no program bytes kept): reference classes and some anchor postings sizes in one executable.
import sys, struct, collections
p=open(sys.argv[1],'rb').read(); n=len(p)
if len(sys.argv)>2: n=int(sys.argv[2]); p=p[:n]
base=0x8c010000
h=struct.unpack('<%dH'%(n//2),p[:n//2*2])
br=bcc=mova=movl=movw=0; ptr=0; ptr_any=0
tgt_in=0
cnt=collections.Counter(h)
for i,op in enumerate(h):
    at=2*i
    t=op>>12
    if (op&0xe000)==0xa000: br+=1
    elif (op&0xff00) in (0x8900,0x8b00,0x8d00,0x8f00): bcc+=1
    elif (op&0xff00)==0xc700: mova+=1
    if t==0xd: movl+=1
    elif t==0x9: movw+=1
w=struct.unpack('<%dI'%(n//4),p[:n//4*4])
pb=base&0x1fffffff
for v in w:
    ph=v&0x1fffffff
    if pb<=ph<pb+n:
        ptr_any+=1
        if (v&0xe0000000) in (0,0x80000000,0xa0000000): ptr+=1
print('n',n,'halfwords',n//2,'bra/bsr',br,'bcc',bcc,'mova',mova,'movl',movl,'movw',movw,'ptrwords(ram area)',ptr,'ptrwords(any area)',ptr_any)
for v in (0x2fe6,0x4f22,0x420b,0x430b,0x0009,0x9028,0x6242,0x20e9,0x2f86,0x7ff0,0x2fd6,0x6122,0x741f,0x432b,0x0002):
    print('  %04x %d'%(v,cnt[v]))
d=sum(1 for op in h if (op&0xff00)==0xd300); print('  d3xx',d, ' x0b(f0ff=400b)',sum(1 for op in h if (op&0xf0ff)==0x400b))
