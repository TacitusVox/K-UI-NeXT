# sites.py [NNN..] : every way to the function that sets the picture which did NOT run on the US console in the emulator, climbing up to DEPTH levels.
# N = ran in the US run, P = ran only in the European run, - = ran in neither. Each line: depth, flag:site(function it stands in) -> function called, first argument.
import sys,re,os,glob,bisect;sys.path.insert(0,'/tmp/eu')
from paths import *
from drop import cov,hit
from m2 import chains
DEPTH=5
def run(d,out):
    n=os.path.basename(d);k=key(d)
    if not k or not os.path.exists('/tmp/eu/cf/%s.txt.gz'%k): return
    c=CC(d,k=k);N=cov('N',n);E=cov('P',n);R=Res(c)
    h=lambda x:'N' if hit(N,x) else 'P' if hit(E,x) else '-'
    chs=chains(c);low={}
    for cf,t,r,a,b,w,sites in chs:
        for i,x in enumerate(sites):
            q=c.C.get(x)
            if not q or not q[2]: continue
            if len(c.to[q[2]])<=25: low.setdefault(q[2],set()).add(r);break
    out('## %s  low %s'%(n[:48],' '.join('%x'%x for x in low)))
    F=sorted(set(q[0] for q in c.C.values())|set(c.to)|set(c.P)|set(c.Wd))
    def fn(a):
        i=bisect.bisect_right(F,a)-1;return F[i] if i>=0 else None
    seen=set(low);lev=[(f,0) for f in low]
    while lev:
        f,dp=lev.pop(0)
        if dp>=DEPTH: continue
        cl=c.to.get(f,[])
        if len(cl)>40: out('   %d %x has %d callers, not climbed'%(dp,f,len(cl)));continue
        L=[]
        for a in cl:
            q=c.C.get(a);o=q[0] if q else fn(a);L.append((h(a),a,o,sv(q[4][0]) if q else '?',fmt(R.go(q[4][0])) if q else '?'))
            if o not in seen: seen.add(o);lev.append((o,dp+1))
        for x in c.P.get(f,[]):
            if any(abs(x[0]-y)<12 for y in cl): continue
            L.append((h(x[0]),x[0],x[1],'address taken',''))
            if x[1] not in seen: seen.add(x[1]);lev.append((x[1],dp+1))
        for x in c.Wd.get(f,[])[:4]: L.append(('d',x,None,'in data',''))
        for g,a,o,s,v in L:
            if g=='N': continue
            out('   %d %s:%x(%s) -> %x  %s%s'%(dp,g,a,'%x'%o if o else '',f,s,' {%s}'%v if v and v!=s else ''))
if __name__=='__main__':
    for d in sorted(glob.glob('/tmp/eu/g/*')):
        n=os.path.basename(d)
        if len(sys.argv)>1 and n[:3] not in sys.argv[1:]: continue
        try: run(d,print)
        except Exception as e: print('##',n,'failed',repr(e)[:120])
