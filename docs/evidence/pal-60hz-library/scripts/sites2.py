# sites2.py [NNN..] : the calls that can set a 50 Hz picture and did NOT run on the US console in the emulator, with who calls them (up to 3 levels above the decision).
# A call whose first argument can only be a 60 Hz or VGA number is dropped. N = ran in the US run, P = ran only in the European run, - = ran in neither, d = a table in the data.
import sys,re,os,glob,bisect;sys.path.insert(0,'/tmp/eu')
from paths import *
from drop import cov,hit
from m2 import chains
P50={0x3a,0x7a,0x72,0x78,0x32,0x2a,0x1a,0x12,0x22,0x6a,0x62,0x26,0x36,0x14,0xa,0x13,0x52,0x5a,0x24,0x25,0x76}
UP=3;LOW=3;CAP=12
def run(d,out):
    n=os.path.basename(d);k=key(d)
    if not k or not os.path.exists('/tmp/eu/cf/%s.txt.gz'%k): return
    c=CC(d,k=k);N=cov('N',n);E=cov('P',n);R=Res(c)
    h=lambda x:'N' if hit(N,x) else 'P' if hit(E,x) else '-'
    chs=chains(c);low={};T=set(tg for (tg,x) in setter(c,chs,R) if tg)
    for cf,t,r,a,b,w,sites in chs:
        for i,x in enumerate(sites):
            q=c.C.get(x)
            if not q or not q[2]: continue
            if len(c.to[q[2]])<=25: low.setdefault(q[2],set()).add(r);break
    F=sorted(set(q[0] for q in c.C.values())|set(c.to)|set(c.P)|set(c.Wd))
    def fn(a):
        i=bisect.bisect_right(F,a)-1;return F[i] if i>=0 else None
    L=[]
    def climb(start,depth,stop=()):
        seen=set(start);lev=[(f,0) for f in start]
        while lev:
            f,dp=lev.pop(0)
            if dp>=depth: continue
            cl=c.to.get(f,[])
            if len(cl)>CAP:
                nr=[a for a in cl if h(a)!='N'];L.append((dp,'%d callers of '%len(cl),f,' (%d did not run), not climbed: %s'%(len(nr),' '.join('%x'%a for a in nr[:6]))));continue
            for a in cl:
                q=c.C.get(a);o=q[0] if q else fn(a);rs=R.go(q[4][0]) if q else None;s=sv(q[4][0]) if q else '?';v=fmt(rs) if q else '?'
                if f in T:
                    ks=[y for y in rs or [('?',)] if y[0] in 'ci'];un=[y for y in rs or [('?',)] if y[0] not in 'ci']
                    if not un and not any((y[1]&0xff) in P50 and y[1]<0x200000 for y in ks): continue
                g=h(a)
                if g!='N': L.append((dp,g,a,'(%s) -> %x  %s%s'%('%x'%o if o else '',f,s,' {%s}'%v if v!=s else '')))
                if o not in seen and o not in stop: seen.add(o);lev.append((o,dp+1))
            for x in c.P.get(f,[]):
                if any(abs(x[0]-y)<12 for y in cl): continue
                if h(x[0])!='N': L.append((dp,h(x[0]),x[0],'(%x) -> %x  address taken'%(x[1],f)))
                if x[1] not in seen and x[1] not in stop: seen.add(x[1]);lev.append((x[1],dp+1))
            w=c.Wd.get(f,[])
            if w: L.append((dp,'d',w[0],' -> %x in data%s'%(f,' and %d more'%(len(w)-1) if len(w)>1 else '')))
    climb(sorted(T),UP)
    if T: L.append((0,'','','other ways into the library'));climb([f for f in low if f not in T],LOW,T)
    else: climb(list(low),LOW)
    out('## %s  sets %s  low %s'%(n[:48],' '.join('%x'%x for x in T),' '.join('%x'%x for x in low)))
    for dp,g,a,s in L: out('   %d %s:%s%s'%(dp,g,'%x'%a if a else '',s))
if __name__=='__main__':
    for d in sorted(glob.glob('/tmp/eu/g/*')):
        n=os.path.basename(d)
        if len(sys.argv)>1 and n[:3] not in sys.argv[1:]: continue
        try: run(d,print)
        except Exception as e: print('##',n,'failed',repr(e)[:120])
