# datint.py [A:B ..] [-v] : as datdif.py, for whole numbers: 16-bit and 32-bit values changed in place (code literals and tables), how many stand in an exact 5:6 relation, and in 4:5 and 6:7 as the chance level
import sys,collections;sys.path.insert(0,'/tmp/eu')
import numpy as np
import datdif,fltset
from fltset import PA,prog
def pairs(a):
    o=[]
    for x in a:
        if ':' in x: p,q=x.split(':');PA[p+'~'+q]=q;o.append(p+'~'+q)
        else: o.append(x)
    return o
_p=fltset.prog
def prog2(x): return _p(x.split('~')[0])
datdif.prog=prog2
def run(n,gap=400):
    U,X=datdif.words(prog2(n));V,Y=datdif.words(prog2(PA[n]));I,J=datdif.anchors(U,V);D=J-I;h=[];w=[];cov=0
    Uh=np.frombuffer(U.tobytes(),'<i2').astype(int);Vh=np.frombuffer(V.tobytes(),'<i2').astype(int)
    for a,b,d,e in zip(I[:-1],I[1:],D[:-1],D[1:]):
        if d!=e or b-a>gap: continue
        cov+=b-a;u,v=U[a:b],V[a+d:b+d];m=np.nonzero(u!=v)[0]
        for q in m:
            if datdif.isaddr(u[q]) or datdif.isaddr(v[q]): continue
            p=int(a+q);x,y=int(np.int32(u[q])),int(np.int32(v[q]))
            if 20<=abs(x)<100000 and 20<=abs(y)<100000: w.append((p*2,(p+d)*2,x,y));continue
            for k in (0,1):
                x,y=int(Uh[2*p+k]),int(Vh[2*(p+d)+k])
                if x!=y and 20<=abs(x) and 20<=abs(y): h.append((2*p+k,2*(p+d)+k,x,y))
    return len(U),cov,w,h
def rl(l,n,d): return [c for c in l if c[2]*d==c[3]*n or c[2]*n==c[3]*d]
if __name__=='__main__':
    a=sys.argv[1:];v='-v' in a;a=pairs([x for x in a if x!='-v']);R=[]
    for n in a or sorted(PA):
        if not prog2(n) or not prog2(PA[n]): continue
        N,cov,w,h=run(n);R.append((len(rl(w,5,6))+len(rl(h,5,6)),n,N,cov,w,h))
    for z,n,N,cov,w,h in sorted(R,key=lambda r:-r[0]):
        ex=collections.Counter((c[2],c[3]) for c in rl(w,5,6)+rl(h,5,6))
        print('%s %-20s laid over %3.0f%% | 32-bit changed %4d, 5:6 %3d (4:5 %d, 6:7 %d) | 16-bit changed %5d, 5:6 %3d (4:5 %d, 6:7 %d) | %s'%(n,PA[n][:20],100*cov/N,len(w),len(rl(w,5,6)),len(rl(w,4,5)),len(rl(w,6,7)),len(h),len(rl(h,5,6)),len(rl(h,4,5)),len(rl(h,6,7)),' '.join('%d<%d%s'%(p,q,'x%d'%k if k>1 else '') for (p,q),k in ex.most_common(8))))
        if v:
            for c in rl(w,5,6)+rl(h,5,6): print('    %x %x: %d < %d'%(0x8c010000+2*c[0],0x8c010000+2*c[1],c[2],c[3]))
