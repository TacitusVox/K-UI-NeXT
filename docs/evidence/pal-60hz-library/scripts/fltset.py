# fltset.py [NNN..] : compares all decimal numbers of a European program with those of its Japanese or American partner as two bags, without lining up functions.
# For the numbers only one side has: how many pairs stand in a 5:6 relation (either way, also squared), against the same count for three made-up relations (chance level).
import sys,re,glob,os,struct,collections,pickle;sys.path.insert(0,'/tmp/eu')
import numpy as np
from mkcf import progfile
PA={}
for f in ('/tmp/eu/ratio2.txt','/tmp/eu/ratio_all.sh'):
    for l in open(f):
        m=re.match(r'^(\d{3}) ([JU]_\d+\S*)\s*$',l)
        if m: PA.setdefault(m[1],m[2])
def prog(x):
    g=sorted(glob.glob('/tmp/eu/g/%s-*'%x) or glob.glob('/tmp/eu/j/%s*'%x))
    return progfile(g[0]) if g else None
def bag(f):
    b=open(f,'rb').read();a=np.frombuffer(b[:len(b)//4*4],'<f4');u=np.frombuffer(b[:len(b)//4*4],'<u4')
    m=np.isfinite(a);x=np.abs(np.where(m,a,0));ok=(x>1e-5)&(x<1e6)
    # leave out words that are two instructions of code: keep numbers whose low 12 bits look like a rounded decimal, or any word with few significant digits
    v=x[ok];k=np.array([float('%.4g'%t) for t in v]);near=np.abs(k/v-1)<2e-7
    return collections.Counter(k[near].tolist())
def rel(A,B,r):
    n=0;B=B.copy();ex=collections.Counter()
    for v,c in A.items():
        for s in (r,1/r):
            t=v*s
            for q in (float('%.4g'%t),float('%.5g'%t)):
                if abs(q/t-1)<3e-4 and B.get(q,0)>0:
                    k=min(c,B[q]);n+=k;B[q]-=k;c-=k;ex[(v,q)]+=k;break
            if c<=0: break
    return n,ex
if __name__=='__main__':
    W=sys.argv[1:] or sorted(PA);out=[]
    for n in W:
        e,j=prog(n),prog(PA[n]) if n in PA else None
        if not e or not j: print(n,'no pair');continue
        A,B=bag(e),bag(j);a,b=A-B,B-A;na,nb=sum(A.values()),sum(B.values());sh=sum((A&B).values())
        s,ex=rel(a,b,1.2);s2,_=rel(a,b,1.44);c=[rel(a,b,x)[0] for x in (1.13,1.27,1.35)]
        out.append((s/(1+max(c)),n,na,nb,sh,sum(a.values()),sum(b.values()),s,s2,c,ex))
    for z,n,na,nb,sh,x,y,s,s2,c,ex in sorted(out,reverse=True):
        print('%s %-26s numbers %5d / %5d shared %3.0f%% only here %4d only there %4d | 5:6 %3d squared %3d chance %s | %s'%(n,PA[n][:26],na,nb,100*sh/max(1,min(na,nb)),x,y,s,s2,c,' '.join('%g<%g%s'%(p,q,'x%d'%k if k>1 else '') for (p,q),k in ex.most_common(7))))
