# ratio.py EU OTHER : of all constants that differ between two builds, those in a 5:6 relation (a 50 Hz retune leaves many)
import sys;sys.path.insert(0,'/tmp/eu')
from cmp2 import *
def num(v):
    if v is None: return None
    u=v&0xffffffff
    if -70000<v<70000 and v!=0: return ('i',v)
    f=struct.unpack('<f',struct.pack('<I',u))[0]
    if 1e-7<abs(f)<1e8: return ('f',f)
    if v: return ('i',v)
def rel(p,q):
    a,b=num(p),num(q)
    if not a or not b or a[0]!=b[0]: return None
    x,y=a[1],b[1]
    if x*y<=0: return None
    if a[0]=='i':
        if abs(y)<5: return None
        for n,k in ((5,6),(6,5)):
            if abs(x-y*n/k)<=0.75: return '%d/%d'%(n,k)
    else:
        for n,k in ((5,6),(6,5)):
            if abs(x/(y*n/k)-1)<0.012: return '%d/%d'%(n,k)
def pairs(A,Bp):
    """aligned functions"""
    sa=[hash(tuple(t[0] for t in A.T[x])) for x in A.fs];sb=[hash(tuple(t[0] for t in Bp.T[x])) for x in Bp.fs]
    ha=[hash(tuple((t[0],t[1]) for t in A.T[x])) for x in A.fs];hb=[hash(tuple((t[0],t[1]) for t in Bp.T[x])) for x in Bp.fs]
    allb=collections.Counter(hb);alla=collections.Counter(ha)
    sm=difflib.SequenceMatcher(None,sa,sb,autojunk=False)
    for tag,i1,i2,j1,j2 in sm.get_opcodes():
        if tag=='equal':
            for i,j in zip(range(i1,i2),range(j1,j2)): yield A.fs[i],Bp.fs[j],ha[i]==hb[j]
        else:
            I=[i for i in range(i1,i2)];J=[j for j in range(j1,j2)]
            for i in I:
                ta=[t[0] for t in A.T[A.fs[i]]];best=None
                for j in J:
                    if hb[j]==ha[i]: best=(2,j);break
                    tb=[t[0] for t in Bp.T[Bp.fs[j]]]
                    if not ta or not tb or not 0.4<len(ta)/len(tb)<2.5: continue
                    r=difflib.SequenceMatcher(None,ta,tb,autojunk=False)
                    if r.quick_ratio()<0.55: continue
                    q=r.ratio()
                    if q>0.55 and (best is None or q>best[0]): best=(q,j)
                if best: J.remove(best[1]);yield A.fs[i],Bp.fs[best[1]],best[0]==2
                else: yield A.fs[i],None,False
            for j in J: yield None,Bp.fs[j],False
if __name__=='__main__':
    a,b=find(sys.argv[1]),find(sys.argv[2]);A,Bp=P(a),P(b);n=0;same=0;oth=0;R=collections.Counter()
    only=0;diff=[]
    for x,y,eq in pairs(A,Bp):
        if eq: same+=1;continue
        if x is None or y is None: only+=1;continue
        u,v=A.T[x],Bp.T[y];o=[]
        m=difflib.SequenceMatcher(None,[t[0] for t in u],[t[0] for t in v],autojunk=False);ch=0
        for tag,a1,a2,b1,b2 in m.get_opcodes():
            if tag=='equal':
                for p,q in zip(u[a1:a2],v[b1:b2]):
                    if p[1]!=q[1]:
                        r=rel(p[1],q[1]) if p[1] is not None and q[1] is not None else None
                        if r: o.append('%x:%s<-%s(%s)'%(p[2],fv(p[1]),fv(q[1]),r));R[r]+=1
                        else: oth+=1
        if o: print('%x %x  %s'%(x,y,' '.join(o[:12]))); n+=1
    print('same functions',same,'of',len(A.fs),'one-sided',only,'functions with 5:6 constants',n,dict(R),'other changed constants',oth)
