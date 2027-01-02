import sys;sys.path.insert(0,'/tmp/eu')
from m2 import *
import flow as FL
class Res:
    def __init__(s,c): s.c=c;s.rc={}
    def rets(s,f):
        if f in s.rc: return s.rc[f]
        s.rc[f]=set()
        lo,hi=s.c.F.get(f,(f,f+0x400));o=set()
        try:
            fl=FL.func(s.c.im,min(lo,f),max(hi,f+4))
            # entry may not be the lowest address
            for pc,v in fl.rets:
                for x in v: o.add(x[:3] if len(x)>2 else x+(0,))
        except Exception as e: o.add(('?',0,0))
        s.rc[f]=o;return o
    def go(s,v,d=0,seen=None):
        """expand to a set of constants and leftovers"""
        seen=seen or set();out=set()
        if v is None: return {('?',0,0)}
        for x in v:
            x=tuple(x)+(0,)*(3-len(x))
            if x[0]=='c': out.add(('c',x[1]&0xffffffff,0));continue
            if d>5 or x in seen: out.add(x);continue
            sn=seen|{x}
            if x[0]=='r' and isinstance(x[1],int) and x[1] in s.c.F: out|=s.go(s.rets(x[1]),d+1,sn)
            elif x[0]=='m':
                a=nn(x[1]);st=s.c.S.get(a,[])
                if s.c.im.has(a) and x[2] in(1,2,4):
                    q=a-s.c.im.base;iv=int.from_bytes(s.c.im.b[q:q+x[2]],'little');out.add(('i' if st else 'c',iv,0))
                for w in st: out|=s.go(w[3],d+1,sn)
                if not st and not s.c.im.has(a): out.add(x)
            else: out.add(x)
        return out
    def up(s,f,i,d=0,seen=()):
        """argument i (4..7) of f at all its callers, following pass-through; list of (site, owner, value)"""
        out=[]
        for a in s.c.to.get(f,[]):
            q=s.c.C[a];v=q[4][i-4]
            if v and len(v)==1 and next(iter(v))[0]=='a' and d<5 and q[0] not in seen:
                j=next(iter(v))[1]
                if 4<=j<=7: out+=s.up(q[0],j,d+1,seen+(f,)) or [(a,q[0],v)];continue
            out.append((a,q[0],v))
        return out
def fmt(o): return ' '.join(sorted({'c':lambda x:'%x'%x[1],'i':lambda x:'init:%x'%x[1],'m':lambda x:'[%x]'%x[1],'a':lambda x:'arg%d'%x[1],'r':lambda x:'ret(%s)'%('%x'%x[1] if isinstance(x[1],int) else x[1]),'?':lambda x:'?','s':lambda x:'sp%d'%x[1],'sp':lambda x:'sp%d'%x[1],'t':lambda x:'tab(%x)'%x[1],'g':lambda x:'gbr%x'%x[1]}[x[0]](x) for x in o))
OKM={0x34,0x36,0x24,0x26,0x5,0xa,0xe,0xf,0x14,0x08,0x10,0x18,0x28,0x30,0x38,0x20,0x31,0x39,0x3a,0x32,0x2a,0x7a,0x72,0x78,0x70,0x12,0x1a,0x29,0x21,0x22,0x6a,0x62,0x52,0x5a,0,9,0x13,0x1a,1,2,4}
def setter(c,chs,R):
    """walk each chain from below; the first call whose first argument resolves to mode-like constants"""
    hot=lambda t:t is not None and len(c.to[t])>25
    res=collections.OrderedDict()
    for cf,t,r,a,b,w,sites in chs:
        for i,x in enumerate(sites):
            q=c.C.get(x)
            if not q or hot(q[2]): continue
            v=R.go(q[4][0]);k=[y for y in v if y[0]in 'ci']
            ks=[y[1] for y in v if y[0]=='c']
            m=[y for y in ks if (y&0xff) in OKM and y<0x200000]
            if ks and len(m)>=max(1,len(ks)-1) and any(y&0xff in(0x5,0xa,0xe,0xf,0x14,0x34,0x36,0x38,0x3a,0x7a,0x72,0x30,0x32,0x2a,0x28,0x9,0x13,0x1a,0x31,0x39,0x10,0x12,0x18) for y in m) and i>=1:
                res.setdefault((q[2],x),[q[0],v,set()])[2].add(cf+':'+r);break
        else: res.setdefault((None,None),[None,set(),set()])[2].add(cf+':'+r)
    return res
if __name__=='__main__':
    for d in sorted(glob.glob('/tmp/eu/g/*')):
        n=os.path.basename(d)
        if len(sys.argv)>1 and not any(n.startswith(q) for q in sys.argv[1:]): continue
        k=key(d)
        if not k or not os.path.exists('/tmp/eu/cf/%s.txt.gz'%k): continue
        try: c=CC(d,k=k)
        except EOFError: continue
        R=Res(c);S=setter(c,chains(c),R);print('##',n)
        T=set()
        for (tg,x),(own,v,reg) in S.items():
            if x is None: print('   no constant mode on the path:',','.join(sorted(reg)));continue
            print('   on the path: %x in %x calls %s  mode {%s}  %s'%(x,own,'%x'%tg if tg else '?',fmt(v),','.join(sorted(reg))));T.add(tg)
        for tg in T:
            if tg:
                for a in c.to[tg]: q=c.C[a];print('      call %x in %x: mode {%s} -> {%s}  %s'%(a,q[0],sv(q[4][0]),fmt(R.go(q[4][0])),' '.join(sv(z) for z in q[4][1:3])))
