# alive.py NNN.. : for each call listed by sites2.py for these programs, is there any way to it? dead = no caller, no address taken, no table in the data, all the way up; ran = a caller that ran; data = only through a table in the data
import sys,re,os,glob,bisect;sys.path.insert(0,'/tmp/eu')
from paths import *
from drop import cov,hit
def load(n):
    d=glob.glob('/tmp/eu/g/%s-*'%n)[0];k=key(d);c=CC(d,k=k);b=os.path.basename(d)
    N=cov('N',b);E=cov('P',b)
    F=sorted(set(q[0] for q in c.C.values())|set(c.to)|set(c.P)|set(c.Wd))
    def fn(a):
        i=bisect.bisect_right(F,a)-1;return F[i] if i>=0 else None
    memo={}
    def up(f):
        if f in memo: return memo[f]
        seen={f};st=[f];res=set()
        while st:
            x=st.pop()
            if hit(N,x): res.add('ranN');continue
            if hit(E,x): res.add('ranP');continue
            if c.Wd.get(x): res.add('data')
            for a in c.to.get(x,[]):
                q=c.C.get(a);o=q[0] if q else fn(a)
                if o is not None and o not in seen: seen.add(o);st.append(o)
            for y in c.P.get(x,[]):
                if y[1] is not None and y[1] not in seen: seen.add(y[1]);st.append(y[1])
        memo[f]=res;return res
    return up
if __name__=='__main__':
    want=sys.argv[1:];cur=None;up=None
    for l in open('/tmp/eu/sit/all.txt'):
        l=l.rstrip()
        if l.startswith('## '):
            cur=l[3:6]
            if want and cur not in want: up=None;continue
            up=load(cur);print(l);continue
        if up is None: continue
        m=re.match(r'\s+(\d) (\S):(\w+)?\((\w+)\)',l)
        if not m: print(l);continue
        r=up(int(m.group(4),16));print('%-5s%s'%('dead' if not r else '+'.join(sorted(r)),l))
