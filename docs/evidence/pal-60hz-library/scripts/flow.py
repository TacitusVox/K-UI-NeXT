# flow.py : per-function data flow over SH-4 code. Values: frozenset of ('c',const) ('m',addr,size) ('a',reg) ('r',callee) ('?',pc); TOP when too many.
import sys;sys.path.insert(0,'/tmp/eu')
from sh import *
TOP=frozenset([('?',0)])
MAX=12
def J(a,b):
    if a==b: return a
    u=a|b
    return u if len(u)<=MAX else TOP
def konst(v):
    if len(v)==1:
        x=next(iter(v))
        if x[0]=='c': return x[1]
    return None
def app(v,f):
    o=set()
    for x in v:
        if x[0]=='c': o.add(('c',f(x[1])&0xffffffff))
        else: o.add(('?',0))
    return frozenset(o) if o else TOP
class Flow:
    def __init__(s,im,start,end,entry=None):
        s.im=im;s.start=start;s.end=end;s.st={}
        e=[frozenset([('a',i)]) for i in range(16)]+[TOP]   # 16 = T bit
        if entry: 
            for r,v in entry.items(): e[r]=v
        s.calls={};s.slots={}
        work=[(start,tuple(e),())]
        s.seen={}
        it=0
        while work and it<60000:
            it+=1
            pc,rg,sl=work.pop()
            if not(start<=pc<end): continue
            o=s.seen.get(pc)
            if o:
                nr=tuple(J(a,b) for a,b in zip(o[0],rg));da=dict(o[1]);db=dict(sl)
                ns=tuple(sorted((k,J(da[k],db[k])) for k in da if k in db))
                if nr==o[0] and ns==o[1]: continue
                rg,sl=nr,ns
            s.seen[pc]=(rg,sl)
            work+=s.step(pc,list(rg),dict(sl))
    def memget(s,a,sz): return None
    def val(s,a,sz):
        """a read from a constant address: value known only for literal pools; report the address"""
        return frozenset([('m',a,sz)])
    def ex(s,pc,rg,sl):
        im=s.im;c=im.h(pc);o=c>>12;n=c>>8&15;m=c>>4&15;d=c&15
        def rd(a,sz):
            k=konst(a)
            if k is not None:
                h=s.memget(k&0xffffffff,sz)
                return h if h is not None else frozenset([('m',k&0xffffffff,sz)])
            x=next(iter(a)) if len(a)==1 else None
            if x and x[0]=='sp': return sl.get((x[1],sz),frozenset([('?',pc)]))
            return frozenset([('?',pc)])
        def wr(a,sz,v):
            x=next(iter(a)) if len(a)==1 else None
            if x and x[0]=='sp': sl[(x[1],sz)]=v
            k=konst(a)
            if k is not None: s.stores.append((pc,k&0xffffffff,sz,v))
        def add(a,i):
            o_=set()
            for x in a:
                if x[0]=='c': o_.add(('c',(x[1]+i)&0xffffffff))
                elif x[0]=='sp': o_.add(('sp',x[1]+i))
                else: o_.add(('?',pc))
            return frozenset(o_)
        if o==0xe: rg[n]=frozenset([('c',sx(c&255,8)&0xffffffff)])
        elif o==0xd:
            a=(pc&~3)+4+(c&255)*4;rg[n]=frozenset([('c',im.w(a))]) if im.has(a) else TOP
        elif o==9:
            a=pc+4+(c&255)*2;rg[n]=frozenset([('c',im.sw(a)&0xffffffff)]) if im.has(a) else TOP
        elif o==7: rg[n]=add(rg[n],sx(c&255,8))
        elif o==6:
            if d==3: rg[n]=rg[m]
            elif d<3: rg[n]=rd(rg[m],1<<d)
            elif d<7:
                v=rd(rg[m],1<<(d-4))
                if n!=m: rg[m]=add(rg[m],1<<(d-4))
                rg[n]=v
            elif d==7: rg[n]=app(rg[m],lambda x:~x)
            elif d==0xb: rg[n]=app(rg[m],lambda x:-x)
            elif d in(0xc,0xd,0xe,0xf):
                f={0xc:lambda x:x&255,0xd:lambda x:x&65535,0xe:lambda x:sx(x&255,8),0xf:lambda x:sx(x&65535,16)}[d]
                rg[n]=frozenset(('c',f(x[1])&0xffffffff) if x[0]=='c' else x for x in rg[m])
            elif d==8: rg[n]=app(rg[m],lambda x:(x&0xffff0000)|(x>>8&255)|(x&255)<<8)
            elif d==9: rg[n]=app(rg[m],lambda x:(x>>16|x<<16))
            else: rg[n]=TOP
        elif o==5: rg[n]=rd(add(rg[m],d*4),4)
        elif o==1: wr(add(rg[n],d*4),4,rg[m])
        elif o==2:
            if d<3: wr(rg[n],1<<d,rg[m])
            elif 4<=d<7: rg[n]=add(rg[n],-(1<<(d-4)));wr(rg[n],1<<(d-4),rg[m])
            elif d==8: s.cmp(pc,rg,c)
            elif d in(9,10,11):
                if d==10 and n==m: rg[n]=frozenset([('c',0)])
                else:
                    f={9:lambda a,b:a&b,10:lambda a,b:a^b,11:lambda a,b:a|b}[d];o_=set()
                    for x in rg[n]:
                        for y in rg[m]: o_.add(('c',f(x[1],y[1])&0xffffffff) if x[0]==y[0]=='c' else ('?',pc))
                    rg[n]=frozenset(o_) if len(o_)<=MAX else TOP
            elif d==0xd: rg[n]=TOP
            if d in(0xc,0xe,0xf): pass
        elif o==3:
            if d in(0xc,8):
                o_=set()
                for x in rg[n]:
                    for y in rg[m]:
                        if x[0]==y[0]=='c': o_.add(('c',(x[1]+y[1] if d==0xc else x[1]-y[1])&0xffffffff))
                        elif x[0]=='sp' and y[0]=='c': o_.add(('sp',x[1]+(sx(y[1],32) if d==0xc else -sx(y[1],32))))
                        elif y[0]=='sp' and x[0]=='c' and d==0xc: o_.add(('sp',y[1]+sx(x[1],32)))
                        else: o_.add(('?',pc))
                rg[n]=frozenset(o_) if len(o_)<=MAX else TOP
            elif d in(4,0xa,0xb,0xe,0xf): rg[n]=TOP
            else: s.cmp(pc,rg,c)
        elif o==4:
            q=c&255;F={0:lambda x:x<<1,0x20:lambda x:x<<1,1:lambda x:x>>1,0x21:lambda x:sx(x,32)>>1,8:lambda x:x<<2,0x18:lambda x:x<<8,0x28:lambda x:x<<16,9:lambda x:x>>2,0x19:lambda x:x>>8,0x29:lambda x:x>>16}
            if q in F: rg[n]=app(rg[n],F[q])
            elif q==0x10: rg[n]=add(rg[n],-1)
            elif q in(0x22,0x12,2,3,0x13,0x23,0x33,0x43,0x52,0x62): rg[n]=add(rg[n],-4)
            elif q in(0x26,0x16,6,7,0x17,0x27,0x37,0x47,0x56,0x66): rg[n]=add(rg[n],4)
            elif q in(4,5,0x24,0x25) or d in(0xc,0xd): rg[n]=TOP
        elif o==8:
            if n in(0,1): wr(add(rg[m],d<<n),1<<n,rg[0])
            elif n in(4,5): rg[0]=rd(add(rg[m],d<<(n-4)),1<<(n-4))
            elif n==8: s.cmp(pc,rg,c)
        elif o==0xc:
            if n in(4,5,6): rg[0]=frozenset([('g',(c&255)<<(n-4),1<<(n-4))])
            elif n in(0,1,2): s.gst.append((pc,(c&255)<<n,1<<n,rg[0]))
            elif n==7: rg[0]=frozenset([('c',(pc&~3)+4+(c&255)*4)])
            elif n==9: rg[0]=app(rg[0],lambda x:x&(c&255))
            elif n==0xa: rg[0]=app(rg[0],lambda x:x^(c&255))
            elif n==0xb: rg[0]=app(rg[0],lambda x:x|(c&255))
            elif n==8: s.cmp(pc,rg,c)
        elif o==0:
            if d in(0xc,0xd,0xe):
                a=rg[0];bb=rg[m];k=konst(a);k2=konst(bb);x=next(iter(bb)) if len(bb)==1 else None;y=next(iter(a)) if len(a)==1 else None
                if k is not None and k2 is not None: rg[n]=rd(frozenset([('c',(k+k2)&0xffffffff)]),1<<(d-12))
                elif k is not None and x and x[0]=='sp': rg[n]=rd(frozenset([('sp',x[1]+sx(k,32))]),1<<(d-12))
                elif k2 is not None and y and y[0]=='sp': rg[n]=rd(frozenset([('sp',y[1]+sx(k2,32))]),1<<(d-12))
                elif k2 is not None or k is not None: rg[n]=frozenset([('t',(k2 if k2 is not None else k)&0xffffffff,pc)])   # table read
                else: rg[n]=frozenset([('?',pc)])
            elif d in(4,5,6):
                k=konst(rg[0]);x=next(iter(rg[n])) if len(rg[n])==1 else None;k2=konst(rg[n])
                if k is not None and x and x[0]=='sp': sl[(x[1]+sx(k,32),1<<(d-4))]=rg[m]
                elif k is not None and k2 is not None: s.stores.append((pc,(k+k2)&0xffffffff,1<<(d-4),rg[m]))
            elif (c&0xff)==0x29: rg[n]=frozenset([('c',0),('c',1)])
            elif d in(2,0xa): rg[n]=TOP
    def cmp(s,pc,rg,c): s.cmps[pc]=(rg[c>>8&15] if c>>12!=8 and c>>12!=0xc else rg[0],rg[c>>4&15] if c>>12 in(2,3) else None)
    stores=None;cmps=None
    def step(s,pc,rg,sl):
        im=s.im;c=im.h(pc);o=c>>12;n=c>>8&15
        if s.stores is None: s.stores=[];s.cmps={};s.gst=[]
        def pack(p): return (p,tuple(rg),tuple(sorted(sl.items())))
        def callit(t):
            k=s.calls.get(pc)
            a=tuple(rg[4:8])
            s.calls[pc]=(t if t is not None else (k[0] if k else None),tuple(J(x,y) for x,y in zip(k[1],a)) if k else a)
            for r in range(8): rg[r]=frozenset([('?',pc)])
            rg[0]=frozenset([('r',t if t is not None else 0,pc)])
        if o==0xb or (c&0xf0ff) in(0x400b,0x0003):
            if o==0xb: t=pc+4+2*sx(c&0xfff,12)
            else:
                k=konst(rg[n]);t=None
                if k is not None: t=((k if (c&0xf0ff)==0x400b else pc+4+k)&0x1fffffff)|0x80000000
                elif len(rg[n])==1:
                    x=next(iter(rg[n]));t=x if x[0] in 'mt' else None
            s.ex(pc+2,rg,sl);callit(t);return [pack(pc+4)]
        if o==0xa:
            t=pc+4+2*sx(c&0xfff,12);s.ex(pc+2,rg,sl)
            if not(s.start<=t<s.end):
                rg2=list(rg);callit(t);return []
            return [pack(t)]
        if (c&0xf0ff) in(0x402b,0x0023):
            k=konst(rg[n]);s.ex(pc+2,rg,sl)
            if k is not None:
                t=((k if (c&0xf0ff)==0x402b else pc+4+k)&0x1fffffff)|0x80000000
                if s.start<=t<s.end: return [pack(t)]
                callit(t);return []
            # switch: continue at every following label in reach (approximation: the next 64 instructions that follow an unconditional end)
            return s.switch(pc,rg,sl)
        if c in(0x000b,0x002b): s.ex(pc+2,rg,sl);s.rets.append((pc,rg[0]));return []
        if o==8 and n in(9,0xb,0xd,0xf):
            t=pc+4+2*sx(c&255,8)
            if n>=0xd: s.ex(pc+2,rg,sl);return [pack(pc+4),pack(t)]
            return [pack(pc+2),pack(t)]
        s.ex(pc,rg,sl);return [pack(pc+2)]
    rets=[]
    def switch(s,pc,rg,sl):
        # find the table: last mova before pc
        im=s.im;out=[]
        for x in range(pc-2,pc-40,-2):
            c=im.h(x)
            if c>>8==0xc7:
                tb=(x&~3)+4+(c&255)*4
                # byte/word displacement or address table
                near=[im.h(y) for y in range(x,pc+2,2)]
                ld=[y&0xf00f for y in near if (y&0xf00f) in(0x000c,0x000d,0x000e)]
                if not ld: break
                sz=1<<((ld[0]&15)-12);lim=10**9
                for i in range(64):
                    a=tb+i*sz
                    if a>=lim or not im.has(a): break
                    v=im.w(a) if sz==4 else (im.sw(a) if sz==2 else sx(im.b[a-im.base],8))
                    t=(v&0x1fffffff)|0x80000000 if sz==4 else pc+4+v
                    if sz==1:
                        t=pc+4+(v&255)*1
                        if any((y&0xf0ff)==0x4000 for y in near): t=pc+4+(v&255)*2
                    if not(s.start<=t<s.end) or t&1: break
                    if t>tb: lim=min(lim,t)
                    out.append(t)
                break
        s.sw[pc]=out
        return [(t,tuple(rg),tuple(sorted(sl.items()))) for t in set(out)]
    sw={}
def func(im,start,end,entry=None):
    f=Flow.__new__(Flow);f.rets=[];f.sw={};f.stores=[];f.cmps={};f.gst=[]
    e={15:frozenset([('sp',0)])};e.update(entry or {})
    Flow.__init__(f,im,start,end,e);return f
def show(v):
    o=[]
    for x in sorted(v,key=str):
        o.append({'c':lambda:'%x'%x[1],'m':lambda:'[%x].%d'%(x[1],x[2]),'a':lambda:'arg%d'%x[1],'r':lambda:'ret(%s)'%('%x'%x[1] if isinstance(x[1],int) else show([x[1]])),'?':lambda:'?','sp':lambda:'sp%+d'%x[1],'g':lambda:'gbr+%x.%d'%(x[1],x[2]),'t':lambda:'table %x'%x[1]}[x[0]]())
    return '{'+','.join(o)+'}'
