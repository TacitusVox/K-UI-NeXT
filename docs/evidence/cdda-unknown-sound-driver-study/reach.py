#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""reach.py NAME TARGET[,TARGET..] START [START..] : which TARGETS can be reached by direct calls from each START (a call or a
jump through a constant, bsr, bra); calls through a pointer from memory are counted and listed, not followed.
START may be A-B: only the code from A up to B of that function is walked. (B2_CORPUS as in prog.py)"""
import os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from prog import P
p=P(sys.argv[1]); T={int(x,16) for x in sys.argv[2].split(',')}
from functools import lru_cache
def inb(a): return p.base<=a<p.end-3
def step(a,val):
    """register effect of a non-branch instruction"""
    w=p.r16(a); hi=w>>12; n=w>>8&15; m=w>>4&15
    if hi==0xd:
        l=(a&~3)+4+(w&255)*4; val[n]=p.r32(l) if l+4<=p.end else None
    elif hi==9:
        l=a+4+(w&255)*2; v=p.r16(l); val[n]=(v-65536 if v&0x8000 else v)
    elif hi==0xe: val[n]=(w&255)-(256 if w&128 else 0)
    elif hi==7:
        v=val.get(n); val[n]=(v+((w&255)-(256 if w&128 else 0)))&0xffffffff if isinstance(v,int) else None
    elif hi==6:
        val[n]=val.get(m) if (w&15)==3 else (_rom(val.get(m)) if (w&15)==2 else None)
    elif hi==5: val[n]=_rom((val.get(m)+4*(w&15))) if isinstance(val.get(m),int) else None
    elif hi in(3,): 
        if (w&15) in (8,12,10,14):
            a1,b1=val.get(n),val.get(m)
            val[n]=((a1+b1)&0xffffffff if (w&15)==12 else (a1-b1)&0xffffffff) if isinstance(a1,int) and isinstance(b1,int) and (w&15) in (8,12) else None
    elif hi==2 and (w&15) in (9,10,11): val[n]=None
    elif hi==0xc: 
        if n==7: val[0]=(a&~3)+4+(w&255)*4
        elif n>=4: val[0]=None
    elif hi==8 and n in(4,5): val[0]=None
    elif hi==0 and (w&15) in (2,10,12,13,14): val[n]=None
    elif hi==4 and (w&0xff) in (8,0x18,0x28,0,0x20,0x10,1,0x21,9,0x19,0x29,4,5,0x24,0x25):
        v=val.get(n)
        val[n]=(v<<{8:2,0x18:8,0x28:16,0:1}.get(w&0xff,0))&0xffffffff if isinstance(v,int) and (w&0xff) in (8,0x18,0x28,0) else None
def _rom(v): return None        # memory is not followed: a pointer in memory can change
@lru_cache(None)
def func(start,stop=0):
    """callees of the function at start (tail jumps are callees); unresolved count"""
    calls={}; unk=[]; seen=set(); work=[(start,{})]
    while work:
        a,val=work.pop(); val=dict(val)
        while True:
            if not inb(a) or (stop and a>=stop) or a in seen: break
            seen.add(a); w=p.r16(a); hi=w>>12; n=w>>8&15
            if w==0x000b or w==0x002b: break
            if hi==4 and w&0xff in (0x0b,0x2b):
                t=val.get(n); step(a+2,val); seen.add(a+2)
                if isinstance(t,int): calls.setdefault(t|0x80000000 if t>>28==0 else t,a)
                else: unk.append(a)
                if w&0xff==0x2b: break
                for r in range(8): val.pop(r,None)
                a+=4; continue
            if hi==0xb:
                d=w&0xfff; d-=4096 if d&2048 else 0; step(a+2,val); seen.add(a+2)
                calls.setdefault(a+4+2*d,a)
                for r in range(8): val.pop(r,None)
                a+=4; continue
            if hi==0xa:
                d=w&0xfff; d-=4096 if d&2048 else 0; step(a+2,val); seen.add(a+2)
                a=a+4+2*d; continue
            if w>>8 in (0x89,0x8b,0x8d,0x8f):
                d=w&255; d-=256 if d&128 else 0
                v2=dict(val)
                if w>>8 in (0x8d,0x8f): step(a+2,v2)
                work.append((a+4+2*d,v2)); a+=2; continue
            if hi==0 and w&0xff in (0x03,0x23): unk.append(a); 
            if hi==0 and w&0xff==0x23: break
            step(a,val); a+=2
    return calls,tuple(unk)
def walk(start,stop=0):
    q=[(start,stop,[start])]; seen={start}; found=[]; unk=0; where=[]
    while q:
        f,st,path=q.pop(0); c,u=func(f,st); unk+=len(u); where+=[(f,x) for x in u]
        for t,site in sorted(c.items()):
            if t in T: found.append((path,site,t)); continue
            if t in seen or not inb(t): continue
            seen.add(t); q.append((t,0,path+[t]))
    return found,len(seen),unk,where
if __name__=='__main__':
    for s in sys.argv[3:]:
        a,_,b=s.partition('-'); f,n,u,w=walk(int(a,16),int(b,16) if b else 0)
        print('%s: %d functions, %d unresolved calls, %s'%(s,n,u,'does not reach a target' if not f else 'REACHES'))
        for path,site,t in f[:6]: print('    %08x at %08x via %s'%(t,site,' > '.join('%08x'%x for x in path)))
        if len(f)>6: print('    ... %d more'%(len(f)-6))
        if u: print('    unresolved:',' '.join('%08x'%x for _,x in w[:14]))
