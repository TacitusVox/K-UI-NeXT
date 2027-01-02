import sys,os,glob,gzip,re,collections,pickle;sys.path.insert(0,'/tmp/eu')
from cfgp import *;from mkcf import key,progfile,bootname
from fns import chain
class CC(CF):
    def __init__(s,d,path=None,k=None,base=B):
        s.d=d;s.name=os.path.basename(d);s.path=path or progfile(d);b=open(s.path,'rb').read();s.im=Img(b,base)
        o=gzip.open('/tmp/eu/cf/%s.txt.gz'%(k or key(d)),'rt').read()
        s.F={};s.C={};s.to=collections.defaultdict(list);s.L=collections.defaultdict(list);s.S=collections.defaultdict(list);s.P=collections.defaultdict(list);s.Wd=collections.defaultdict(list);s.sitesof=collections.defaultdict(list)
        for l in o.splitlines():
            p=l.split();k=p[0]
            if k=='F': s.F[int(p[1],16)]=(int(p[2],16),int(p[3],16))
            elif k=='C':
                a=int(p[1],16);t=int(p[4],16) if p[4][0]!='?' else None
                s.C[a]=(int(p[2],16),p[3],t,p[4],[pv(x) for x in p[5:9]]);s.sitesof[int(p[2],16)].append(a)
                if t is not None: s.to[t].append(a)
            elif k=='L': s.L[int(p[3],16)].append((int(p[1],16),int(p[2],16),int(p[4])))
            elif k=='S': s.S[int(p[3],16)].append((int(p[1],16),int(p[2],16),int(p[4]),pv(p[5])))
            elif k=='P': s.P[int(p[3],16)].append((int(p[1],16),int(p[2],16)))
            elif k=='W': s.Wd[int(p[2],16)].append(int(p[1],16))
        s.fs=sorted(s.F)
def nn(a): return (a&0x1fffffff)|0x80000000
def allc(v,f=lambda x:True): return bool(v) and all(x[0]=='c' and f(x[1]) for x in v)
REGW=('SPG_LOAD','SPG_CONTROL','VO_STARTY','FB_R_SIZE','SCALER_CTL')
def chains(c,confs=('N','P','V','J')):
    seen=set();out=[]
    for cf in confs:
        p='/tmp/eu/r/%s/%s/t.txt.gz'%(cf,c.name)
        if not os.path.exists(p): continue
        for t,r,a,b,ch in chain(p):
            if r not in REGW or b==0: continue
            if r in('FB_R_SIZE','SCALER_CTL') and False: continue
            sites=tuple(x-4 for x in ch[1:] if c.im.has(x-4))
            if (r,sites) in seen: continue
            seen.add((r,sites));out.append((cf,t,r,a,b,ch[0],sites))
    return out
def leafs(c,chs):
    """for each chain: first call from below whose r4..r6 are constants like (mode, buffer format, count)"""
    out=[]
    for cf,t,r,a,b,w,sites in chs:
        low=[]
        for i,x in enumerate(sites):
            q=c.C.get(x)
            if not q: low.append(None);continue
            own,kind,tg,ts,v=q
            hot=tg is not None and len(c.to[tg])>25
            if not hot and allc(v[0],lambda z:z<0x200) and allc(v[1],lambda z:z<0x200) and allc(v[2],lambda z:z<16) and not(allc(v[0],lambda z:z>=0x5c and z!=0x72 and z!=0x7a and z!=0x78 and z!=0x70 and z!=0x69 and z!=0x6a)):
                out.append((cf,t,r,x,own,tg,v,tuple(low)));break
            low.append(own)
        else: out.append((cf,t,r,None,None,None,None,tuple(low)))
    return out
if __name__=='__main__':
    for d in sorted(glob.glob('/tmp/eu/g/*')):
        n=os.path.basename(d)
        if len(sys.argv)>1 and not any(n.startswith(q) for q in sys.argv[1:]): continue
        k=key(d)
        if not k or not os.path.exists('/tmp/eu/cf/%s.txt.gz'%k): continue
        try: c=CC(d,k=k)
        except EOFError: continue
        L=leafs(c,chains(c));A={}
        for l in L:
            if l[3]: A.setdefault((l[5],l[3]),[]).append(l)
        print('##',n,len(c.F),'chains',len(L),'leaf',len(A))
        for (tg,x),l in A.items():
            print('   api %x leaf %x in %x  %s | %s %s'%(tg or 0,x,l[0][4],' '.join(sv(v) for v in l[0][6][:3]),','.join(sorted({q[0]+':'+q[2] for q in l})),''))
        for tg in {x[0] for x in A}:
            for s in c.to[tg]: print('      site %x in %x: %s'%(s,c.C[s][0],' '.join(sv(v) for v in c.C[s][4][:3])))
            print('      ptr %s %s'%(['%x'%x[0] for x in c.P[tg]],['%x'%x for x in c.Wd[tg]]))
