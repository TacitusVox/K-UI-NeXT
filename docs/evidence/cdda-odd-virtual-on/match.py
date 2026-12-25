#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""match.py BEGIN END [BEGIN END ..] : finds each US (183) routine in the Japanese program (239) by its instructions, the
PC-relative fields masked, and compares every literal: equal, both in the program (moved), or DIFFERENT. Addresses only."""
import sys,os
sys.dont_write_bytecode=True
sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
from vo import *
u,j=P(183),P(239)
def norm(o):
    k=o>>12
    if k in(0xD,9):return o&0xFF00
    if k in(0xA,0xB):return o&0xF000
    if o>>8 in(0xC7,0x89,0x8B,0x8D,0x8F):return o&0xFF00
    return o
import array
J=array.array('H',j.b[:len(j.b)&~1])
N=array.array('H',(norm(x) for x in J)).tobytes()
def code(p,a,z):
    """halfwords not in a literal pool"""
    pool=set()
    for x in range(a,z,2):
        if x in pool:continue
        o=p.w(x)
        if o>>12==0xD:
            q=((x+4)&~3)+4*(o&255);pool|={q,q+2}
        elif o>>12==9:pool.add(x+4+2*(o&255))
        elif o>>8==0xC7:
            q=((x+4)&~3)+4*(o&255);pool|={q,q+2}
    return [x for x in range(a,z,2) if x not in pool]
def run(a,z):
    c=code(u,a,z)
    # longest leading run
    n=1
    while n<len(c) and c[n]==c[n-1]+2:n+=1
    pat=b''.join(norm(u.w(x)).to_bytes(2,'little') for x in c[:n])
    hits=[];i=N.find(pat)
    while i>=0:
        if not i&1:hits.append(B+i)
        i=N.find(pat,i+1)
    good=[]
    for h in hits:
        d=h-a;diff=[x for x in c if not B<=x+d<j.E-1 or norm(u.w(x))!=norm(j.w(x+d))]
        good.append((len(diff),h,diff))
    good.sort()
    print('US %08X-%08X (%d instructions): '%(a,z,len(c))+(', '.join('J %08X with %d different'%(h,n) for n,h,_ in good[:3]) or 'NOT FOUND'))
    if not good:return
    d=good[0][1]-a
    for x in c:
        o=u.w(x)
        if o>>12==0xD:
            f=lambda p,x:p.l(((x+4)&~3)+4*(p.w(x)&255))
            p1,p2=f(u,x),f(j,x+d) if (x+d) and j.w(x+d)>>12==0xD else None
            if p2 is None:print('   %08X no literal in J'%x)
            elif p1==p2:
                if p1>>16 in range(0x8C1A,0x8D00) or p1>>28==0xA:print('   %08X same address %08X'%(x,p1))
            elif B<=p1<u.E and B<=p2<j.E:pass
            else:print('   %08X DIFFERENT word'%x)
        elif o>>12==9:
            f=lambda p,x:p.w(x+4+2*(p.w(x)&255))
            if f(u,x)!=f(j,x+d):print('   %08X DIFFERENT halfword'%x)
if __name__=='__main__':
    a=[int(x,16) for x in sys.argv[1:]]
    for i in range(0,len(a),2):run(a[i],a[i+1])
