# paths.py: for a function and a set of call addresses in it, list the ways to reach them: conditions, first argument, globals written
import sys;sys.path.insert(0,'/tmp/eu')
from res import *
def one(v):
    return next(iter(v)) if v and len(v)==1 else None
def sym(v):
    x=one(v)
    if x is None: return '?' if not v or len(v)==0 else '{'+','.join(sorted(sym(frozenset([y])) for y in v))+'}'
    return {'c':lambda:'%x'%x[1],'m':lambda:'[%x]'%nn(x[1]) if x[1]<0xf0000000 and (x[1]&0x1fffffff)>=0xc000000 else '[%x]'%x[1],'a':lambda:'arg%d'%x[1],'r':lambda:'%x()'%x[1] if isinstance(x[1],int) and x[1] else 'call()','?':lambda:'?','sp':lambda:'sp%d'%x[1],'g':lambda:'gbr+%x'%x[1],'t':lambda:'table(%x)'%x[1],'e':lambda:x[1]}[x[0]]()
class PF(FL.Flow):
    def __init__(s,im,start,end): s.im=im;s.start=start;s.end=end;s.stores=[];s.cmps={};s.gst=[];s.rets=[];s.sw={};s.calls={};s.mem={}
    def memget(s,a,sz): return s.mem.get((nn(a),sz))
def enum(c,f,sites,limit=4000,until=None):
    im=c.im;lo,hi=c.F.get(f,(f,f+0x800));lo=min(lo,f);hi=max(hi,max(sites)+4)
    P=PF(im,lo,hi)
    # which addresses can reach a site (by plain successor edges)
    succ={}
    def sc(pc):
        ci=im.h(pc);o=ci>>12;n=ci>>8&15
        if o==0xb or (ci&0xf0ff) in(0x400b,0x0003): return [pc+4]
        if o==0xa: return [pc+4+2*sx(ci&0xfff,12)]
        if (ci&0xf0ff) in(0x402b,0x0023): return None
        if ci in(0xb,0x2b): return []
        if o==8 and n in(9,0xb): return [pc+2,pc+4+2*sx(ci&255,8)]
        if o==8 and n in(0xd,0xf): return [pc+4,pc+4+2*sx(ci&255,8)]
        return [pc+2]
    todo=[f];sw=[]
    while todo:
        pc=todo.pop()
        if pc in succ or not(lo<=pc<hi) or not im.has(pc+2): continue
        t=sc(pc)
        if t is None: succ[pc]=[];sw.append(pc);continue
        succ[pc]=t;todo+=t
    pred=collections.defaultdict(list)
    for a,t in succ.items():
        for b in t: pred[b].append(a)
    can=set();todo=list(sites)+sw
    while todo:
        x=todo.pop()
        if x in can: continue
        can.add(x);todo+=pred[x]
    out=[];n=[0]
    e=[frozenset([('a',i)]) for i in range(16)];e[15]=frozenset([('sp',0)]);e.append(FL.TOP)
    st=[(f,tuple(e),(),(),(),frozenset(),())]   # pc, regs, slots, conditions, globals, visited branch edges
    while st and n[0]<limit*60:
        n[0]+=1
        pc,rg,sl,cond,gl,vis,mm=st.pop()
        rg=list(rg);sld=dict(sl);P.mem=dict(mm)
        while True:
            n[0]+=1
            if pc not in can or not(lo<=pc<hi): break
            ci=im.h(pc);o=ci>>12;nr=ci>>8&15
            P.stores=[];P.cmps={};P.gst=[]
            def run(x):
                P.stores=[];P.cmps={};cc=im.h(x);T=None
                P.ex(x,rg,sld)
                # T bit
                d=cc&15;oo=cc>>12;a=cc>>8&15;b=cc>>4&15
                if oo==8 and a==8: T=('==',rg0(rg,0),'%x'%(sx(cc&255,8)&0xffffffff))
                elif oo==3 and d in(0,2,3,6,7): T=({0:'==',2:'>=u',3:'>=',6:'>u',7:'>'}[d],sym(rg[a]),sym(rg[b]))
                elif oo==2 and d==8: T=('==',sym(rg[a]),'0') if a==b else ('&==0',sym(rg[a]),sym(rg[b]))
                elif oo==4 and (cc&255) in(0x11,0x15): T=('>=' if cc&255==0x11 else '>',sym(rg[a]),'0')
                elif oo==0xc and a==8: T=('&==0',sym(rg[0]),'%x'%(cc&255))
                elif oo==4 and (cc&255)==0x10: T=('==0',sym(rg[a]),'')
                elif oo==4 and (cc&255) in(1,0x21): T=('bit0',sym(rg[a]),'')
                elif cc==8: T=('T','0','')
                elif cc==0x18: T=('T','1','')
                if T: rg[16]=frozenset([('e',T)])
                g2=list(gl_)
                for p_,ad,sz,v in P.stores:
                    k=one(v)
                    g2.append((nn(ad),sym(v)))
                    P.mem[(nn(ad),sz)]=v
                return tuple(g2)
            gl_=gl
            mem={}
            if o==0xb or (ci&0xf0ff) in(0x400b,0x0003):
                if o==0xb: t=pc+4+2*sx(ci&0xfff,12)
                else:
                    k=FL.konst(rg[nr]);t=None
                    if k is not None: t=nn(k if (ci&0xf0ff)==0x400b else pc+4+k)
                gl=run(pc+2)
                if pc in sites:
                    out.append((pc,cond,tuple(rg[4:8]),gl))
                    if until!='all': break
                for r in range(8): rg[r]=FL.TOP
                rg[0]=frozenset([('r',t or 0,pc)]);rg[16]=FL.TOP
                pc+=4;continue
            if o==0xa:
                gl=run(pc+2)
                if pc in sites: out.append((pc,cond,tuple(rg[4:8]),gl));break
                pc=pc+4+2*sx(ci&0xfff,12);continue
            if (ci&0xf0ff) in(0x402b,0x0023):
                k=FL.konst(rg[nr])
                if k is not None:
                    gl=run(pc+2);t=nn(k if (ci&0xf0ff)==0x402b else pc+4+k)
                    if pc in sites: out.append((pc,cond,tuple(rg[4:8]),gl));break
                    if lo<=t<hi: pc=t;continue
                    break
                r=P.switch(pc,rg,sld);gl=run(pc+2)
                for i,(t,_,_) in enumerate(dict((x[0],x) for x in r).values()):
                    st.append((t,tuple(rg),tuple(sld.items()),cond+(('switch %x'%pc,'->%x'%t),),gl,vis,tuple(P.mem.items())))
                break
            if ci in(0xb,0x2b): break
            if o==8 and nr in(9,0xb,0xd,0xf):
                t=pc+4+2*sx(ci&255,8);T=one(rg[16]);T=T[1] if T and T[0]=='e' else ('T?','%x'%pc,'')
                if nr>=0xd: gl=run(pc+2);fall=pc+4
                else: fall=pc+2
                tt,ff=(t,fall) if nr in(9,0xd) else (fall,t)
                # constant condition
                for dst,tv in((tt,True),(ff,False)):
                    if (pc,tv) in vis: continue
                    if T[0]=='T' and (T[1]=='1')!=tv: continue
                    if T[0]=='==' and re.fullmatch('[0-9a-f]+',T[1]) and re.fullmatch('[0-9a-f]+',T[2]) and (int(T[1],16)==int(T[2],16))!=tv: continue
                    st.append((dst,tuple(rg),tuple(sld.items()),cond+((T,tv),),gl,vis|{(pc,tv)},tuple(P.mem.items())))
                break
            gl=run(pc);pc+=2
    return out
def rg0(rg,i): return sym(rg[i])
def csay(T,tv):
    if isinstance(T,str): return T+str(tv)
    op,a,b=T
    neg={'==':'!=','>=':'<','>':'<=','>=u':'<u','>u':'<=u','&==0':'&!=0','==0':'!=0','bit0':'not bit0','T?':'not T?','T':'not T'}
    if op=='&==0': return ('%s&%s==0' if tv else '%s&%s!=0')%(a,b)
    return '%s%s%s'%(a,op if tv else neg[op],b)
def table(c,f,sites,want=None,limit=4000):
    """distinct (conditions, argument, globals) with conditions common to all removed"""
    o=enum(c,f,sites,limit);rows=collections.OrderedDict()
    if not o: return []
    al=[set(x[1]) for x in o];common=set.intersection(*al) if al else set()
    for pc,cond,args,gl in o:
        co=tuple(csay(*x) for x in cond if x not in common)
        g=tuple(dict((a,v) for a,v in gl).items())
        rows.setdefault((pc,sym(args[0]),co,g),0);rows[(pc,sym(args[0]),co,g)]+=1
    return list(rows)
def report(c,f,sites,maxr=24,out=print,limit=4000):
    """for each call and mode: what is true on every way to it, and the globals written on every way"""
    o=enum(c,f,sites,limit)
    if not o: out('   %x: no way found to %s'%(f,' '.join('%x'%x for x in sites)));return
    al=[set(x[1]) for x in o];common=set.intersection(*al);allg=[set((a,v) for a,v in dict(x[3]).items()) for x in o];cg=set.intersection(*allg)
    G=collections.OrderedDict()
    for pc,cond,args,gl in o: G.setdefault((pc,sym(args[0])),[]).append((cond,args,dict(gl)))
    k=0
    for (pc,m),ws in sorted(G.items()):
        k+=1
        if k>maxr: out('   ... %d more'%(len(G)-maxr));break
        nec=set.intersection(*[set(w[0]) for w in ws])-common;order=[x for x in ws[0][0] if x in nec]
        gs=set.intersection(*[set(w[2].items()) for w in ws])-cg
        # alternatives: when there are few ways, show them
        d=OrderedSet([' & '.join(csay(*x) for x in w[0] if x not in common) for w in ws])
        t=' & '.join(dict.fromkeys(csay(*x) for x in order)) or 'always'
        if 1<len(d)<=3: t=' OR '.join('(%s)'%(x or 'always') for x in d)
        out('   %x mode {%s} %s: %s%s%s'%(pc,m,' '.join(sym(z) for z in ws[0][1][1:3]),t[:600],' [%d ways]'%len(d) if len(d)>3 else '','  | sets '+' '.join('[%x]=%s'%x for x in sorted(gs)) if gs else ''))
def OrderedSet(x): return list(dict.fromkeys(x))
if __name__=='__main__':
    d=glob.glob('/tmp/eu/g/%s-*'%sys.argv[1])[0];c=CC(d);f=int(sys.argv[2],16);sites=[int(x,16) for x in sys.argv[3:]]
    print('##',c.name);report(c,f,sites)
