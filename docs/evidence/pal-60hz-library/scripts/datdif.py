# datdif.py [NNN..] [-v] : lays the whole program of a European game over its Japanese or American partner word by word (code literals and data tables alike; stretches between two equal anchors at the same distance)
# and lists the decimal numbers that were changed in place: how many, and how many of those in a 5:6 (or squared) relation
import sys,struct,collections;sys.path.insert(0,'/tmp/eu')
import numpy as np
from fltset import PA,prog
def words(f):
    d=open(f,'rb').read();d=d[:len(d)//4*4];return np.frombuffer(d,'<u4'),np.frombuffer(d,'<f4')
def isaddr(u): v=(u&0x1fffffff)|0x80000000;return (v>=0x8c008000)&(v<0x8d000000)
def anchors(U,V,k=3):
    def keys(W):
        a=isaddr(W);w=np.where(a,1,W).astype(np.uint64);h=np.zeros(len(W)-k+1,np.uint64);nz=np.zeros(len(h),int)
        for i in range(k): h=h*np.uint64(1000003)+w[i:len(W)-k+1+i];nz+=((w[i:len(W)-k+1+i]!=0)&(w[i:len(W)-k+1+i]!=1)&(w[i:len(W)-k+1+i]!=0x00090009)&(w[i:len(W)-k+1+i]!=0x09000900))
        h[nz<2]=0;return h
    a,b=keys(U),keys(V);ua,ia,ca=np.unique(a,return_index=True,return_counts=True);ub,ib,cb=np.unique(b,return_index=True,return_counts=True)
    c,x,y=np.intersect1d(ua,ub,return_indices=True);ok=(ca[x]==1)&(cb[y]==1)&(c!=0);I,J=ia[x][ok],ib[y][ok];o=np.argsort(I);return I[o],J[o]
def changed(n,gap=400):
    U,X=words(prog(n));V,Y=words(prog(PA[n]));I,J=anchors(U,V);D=J-I;out=[];cov=0
    for a,b,d,e in zip(I[:-1],I[1:],D[:-1],D[1:]):
        if d!=e or b-a>gap: continue
        cov+=b-a;s=slice(a,b);t=slice(a+d,b+d);u,v=U[s],V[t];m=np.nonzero(u!=v)[0]
        for q in m:
            p=int(a+q)
            if isaddr(u[q]) or isaddr(v[q]): continue
            out.append((p,int(p+d),float(X[p]),float(Y[p+d]),int(u[q]),int(v[q])))
    return len(U),cov,out
def dec(x): return 1e-5<abs(x)<1e6 and abs(float('%.4g'%x)/x-1)<2e-7
if __name__=='__main__':
    a=sys.argv[1:];v='-v' in a;a=[x for x in a if x!='-v'];res=[]
    for n in a or sorted(PA):
        if not prog(n) or not prog(PA[n]): continue
        N,cov,ch=changed(n);F=[c for c in ch if dec(c[2]) and dec(c[3]) and c[2]*c[3]>0]
        r=lambda x,y,k: abs(x/y/k-1)<6e-4
        S=[c for c in F if any(r(c[2],c[3],k) for k in (1.2,1/1.2))];S2=[c for c in F if any(r(c[2],c[3],k) for k in (1.44,1/1.44,1.2**3,1/1.2**3))]
        res.append((len(S)+len(S2),n,N,cov,len(ch),F,S,S2))
    for z,n,N,cov,nc,F,S,S2 in sorted(res,key=lambda r:-r[0]):
        ex=collections.Counter(('%g'%c[2],'%g'%c[3]) for c in S+S2)
        print('%s %-22s laid over %3.0f%% | decimals changed in place %4d | 5:6 %3d squared %3d | %s'%(n,PA[n][:22],100*cov/N,len(F),len(S),len(S2),' '.join('%s<%s%s'%(p,q,'x%d'%k if k>1 else '') for (p,q),k in ex.most_common(10))))
        if v:
            for c in F: print('    %x %x: %g < %g'%(0x8c010000+4*c[0],0x8c010000+4*c[1],c[2],c[3]))
