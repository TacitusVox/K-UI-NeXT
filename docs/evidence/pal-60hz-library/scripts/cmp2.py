# cmp2.py EUFILE-or-NNN OTHERFILE-or-name [-a] : compare two builds of one game function by function, ignoring addresses; prints changed constants and changed code
import sys,os,glob,re,struct,subprocess,hashlib,gzip,difflib,collections;sys.path.insert(0,'/tmp/eu')
from mkcf import progfile,bootname
from sh import Img,sx
def find(x):
    if os.path.isfile(x): return x
    g=glob.glob('/tmp/eu/g/%s-*'%x) or glob.glob('/tmp/eu/j/%s*'%x) or glob.glob('/tmp/eu/j/*%s*'%x)
    return progfile(sorted(g)[0])
def cf(f):
    k=hashlib.sha256(open(f,'rb').read()).hexdigest()[:16]
    for p in ('/tmp/eu/cf/%s.txt.gz'%k,'/tmp/eu/cfj/%s.txt.gz'%k):
        if os.path.exists(p): return gzip.open(p,'rt').read()
    r=subprocess.run(['/root/w/an/cfg',f,'8c010000','8c010000'],capture_output=True,cwd='/tmp',timeout=900).stdout
    gzip.open('/tmp/eu/cfj/%s.txt.gz'%k,'wb',compresslevel=3).write(r);return r.decode()
class P:
    def __init__(s,f):
        s.f=f;s.im=Img(open(f,'rb').read());s.F={}
        for l in cf(f).splitlines():
            if l[0]=='F': p=l.split();s.F[int(p[1],16)]=(int(p[2],16),int(p[3],16))
        s.fs=sorted(s.F);s.T={}
        ends=s.fs+[s.im.base+s.im.n]
        for i,a in enumerate(s.fs):
            lo,hi=s.F[a];hi=min(hi,ends[i+1]) if lo<=a else hi
            s.T[a]=s.tok(a,hi)
    def isa(s,v): v=(v&0x1fffffff)|0x80000000;return 0x8c008000<=v<0x8d000000
    def tok(s,a,hi):
        im=s.im;o=[];x=a
        while x<hi and im.has(x):
            c=im.h(x);k=c>>12
            if c==9: x+=2;continue
            if k==0xd:
                q=(x&~3)+4+(c&255)*4;v=im.w(q) if im.has(q) else 0
                t=('dA%d'%(c>>8&15),None) if s.isa(v) else ('dL%d'%(c>>8&15),v)
            elif k==9:
                q=x+4+(c&255)*2;t=('dW%d'%(c>>8&15),im.sw(q) if im.has(q) else 0)
            elif (c>>8)==0xc7:
                q=(x&~3)+4+(c&255)*4;v=im.w(q) if im.has(q) else 0
                t=('mova',None if s.isa(v) else v)
            elif (c>>8) in(0x89,0x8b,0x8d,0x8f): t=('b%x'%(c>>8&15),None)
            elif k==0xa: t=('bra',None)
            elif k==0xb: t=('bsr',None)
            elif k==0xe: t=('i%d'%(c>>8&15),sx(c&255,8))
            elif k==7: t=('add%d'%(c>>8&15),sx(c&255,8))
            elif (c>>8)==0x88: t=('cmpeq',sx(c&255,8))
            else: t=('%04x'%c,None)
            o.append((t[0],t[1],x));x+=2
        return o
def fv(v):
    if v is None: return 'addr'
    u=v&0xffffffff;f=struct.unpack('<f',struct.pack('<I',u))[0]
    return '%d'%v if -70000<v<70000 else ('%x(%.6g)'%(u,f) if 1e-6<abs(f)<1e7 else '%x'%u)
def main(a,b,full=False,maxd=14):
    A,Bp=P(a),P(b)
    ha=[hash(tuple((t[0],t[1]) for t in A.T[x])) for x in A.fs];hb=[hash(tuple((t[0],t[1]) for t in Bp.T[x])) for x in Bp.fs]
    sa=[hash(tuple(t[0] for t in A.T[x])) for x in A.fs];sb=[hash(tuple(t[0] for t in Bp.T[x])) for x in Bp.fs]
    print('functions',len(A.fs),len(Bp.fs))
    used=set();pairs=[];left=[]
    pos=collections.defaultdict(list)
    for j,h in enumerate(hb): pos[h].append(j)
    # align by shape in order
    sm=difflib.SequenceMatcher(None,sa,sb,autojunk=False);same=0;con=[];bl=[]
    for tag,i1,i2,j1,j2 in sm.get_opcodes():
        if tag=='equal':
            for i,j in zip(range(i1,i2),range(j1,j2)):
                if ha[i]==hb[j]: same+=1
                else: con.append((i,j))
        else: bl.append((i1,i2,j1,j2))
    print('same',same,'same code, other constants',len(con),'blocks that differ',len(bl))
    for i,j in con:
        x,y=A.fs[i],Bp.fs[j];d=[(p,q) for p,q in zip(A.T[x],Bp.T[y]) if p[1]!=q[1]]
        print('C %x %x: %s'%(x,y,' '.join('%x:%s %s<-%s'%(p[2],p[0],fv(p[1]),fv(q[1])) for p,q in d[:maxd])))
    allb=collections.Counter(hb);alla=collections.Counter(ha)
    for i1,i2,j1,j2 in bl:
        I=[i for i in range(i1,i2) if not allb[ha[i]]];J=[j for j in range(j1,j2) if not alla[hb[j]]]
        # pair by similarity
        for i in I:
            best=None;ta=[t[0] for t in A.T[A.fs[i]]]
            for j in J:
                tb=[t[0] for t in Bp.T[Bp.fs[j]]]
                if not ta or not tb or not 0.4<len(ta)/len(tb)<2.5: continue
                r=difflib.SequenceMatcher(None,ta,tb,autojunk=False)
                if r.quick_ratio()<0.55: continue
                q=r.ratio()
                if best is None or q>best[0]: best=(q,j)
            x=A.fs[i]
            if best and best[0]>0.55:
                j=best[1];J.remove(j);y=Bp.fs[j]
                u,v=A.T[x],Bp.T[y];o=[]
                m=difflib.SequenceMatcher(None,[(t[0],t[1]) for t in u],[(t[0],t[1]) for t in v],autojunk=False)
                for tag,a1,a2,b1,b2 in m.get_opcodes():
                    if tag!='equal': o.append('%x:{%s}<-{%s}'%(u[a1][2] if a1<len(u) else 0,' '.join(t[0]+('='+fv(t[1]) if t[1] is not None else '') for t in u[a1:a2][:8]),' '.join(t[0]+('='+fv(t[1]) if t[1] is not None else '') for t in v[b1:b2][:8])))
                print('D %x %x %.2f %d/%d: %s'%(x,y,best[0],len(u),len(v),' '.join(o[:maxd])))
            else: print('N %x only here, %d'%(x,len(ta)))
        for j in J: print('O %x only there, %d'%(Bp.fs[j],len(Bp.T[Bp.fs[j]])))
if __name__=='__main__': main(find(sys.argv[1]),find(sys.argv[2]))
