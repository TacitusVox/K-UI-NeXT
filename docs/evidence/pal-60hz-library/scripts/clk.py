# clk.py NNN.. : how a program tells time. Finds the functions that read the processor's timer counters, climbs through library functions, and prints the program's own functions that use them with the time-like numbers they load
import sys,glob,struct,pickle,collections,os,bisect;sys.path.insert(0,'/tmp/eu')
from cg import CG
from mkcf import progfile
from drop import cov,hit
R=pickle.load(open('/tmp/eu/mark50.pkl','rb'));df=collections.Counter()
for g,fn in R: df.update({h for h,a,v in fn})
RD=dict(R)
T={0xffd80008:'TCOR0',0xffd8000c:'TCNT0',0xffd80014:'TCOR1',0xffd80018:'TCNT1',0xffd80020:'TCOR2',0xffd80024:'TCNT2',0xffd80000:'TOCR',0xffd80004:'TSTR',0xffd80010:'TCR0',0xffd8001c:'TCR1',0xffd80028:'TCR2',0xa0710000:'RTC'}
TT=[(1/60,'1/60'),(1/50,'1/50'),(1/30,'1/30'),(1/25,'1/25'),(60,'60'),(50,'50'),(30,'30'),(25,'25'),(1e-6,'1e-6'),(1e-3,'1e-3'),(1e6,'1e6'),(1e3,'1e3'),(1000/60,'16.67'),(20,'20'),(1000/30,'33.3'),(40,'40'),(.1,'0.1'),(.05,'0.05'),(.2,'0.2'),(.25,'0.25'),(.5,'0.5'),(1,'1'),(59.94,'59.94'),(29.97,'29.97'),(1.2,'1.2'),(5/6,'5/6')]
def names(v):
    o=[]
    for k,val,x in v:
        if val is None: continue
        if k[0]=='i' or k in('dW','cm'):
            if val in(60,50,30,25,1000,16,17,20,33,40,100): o.append('%d'%val)
        else:
            if abs(val) in(1000000,16666,16667,20000,16683,33333,40000,3600,3000,50000,60000,59940,100000): o.append('%d'%val)
            f=struct.unpack('<f',struct.pack('<I',val&0xffffffff))[0]
            if f==f:
                for y,n in TT:
                    if y and abs(f/y-1)<3e-4: o.append(n+'f')
    return o
def one(n,deep=5):
    d=glob.glob('/tmp/eu/g/%s-*'%n)[0];g=os.path.basename(d);c=CG(progfile(d));L=RD.get(g,[])
    if not L: print(g[:40],'| not in the table');return
    A=sorted((a,h,v) for h,a,v in L);st=[x[0] for x in A];info={a:(h,v) for a,h,v in A}
    def fn(x):
        i=bisect.bisect_right(st,x)-1;return st[i] if i>=0 else None
    N=cov('N',g)
    lev={}
    for v,nm in T.items():
        for x,_ in c.L.get(v,[]): lev.setdefault(fn(x),(0,nm))
    for i,h in enumerate(c.im.H):           # direct literal loads the analyser may not list
        if h>>12==0xd:
            p=c.im.base+2*i;q=(p&~3)+4+4*(h&255)
            if c.im.has(q):
                w=c.im.w(q)
                if w in T: lev.setdefault(fn(p),(0,T[w]))
    todo=[f for f in lev if f];own={}
    while todo:
        f=todo.pop(0);l,nm=lev[f]
        if f in info and df[info[f][0]]<14 and l>0: own[f]=(l,nm);continue
        if l>=deep: continue
        for s in c.calls.get(f,[]):
            p=fn(s)
            if p and p not in lev: lev[p]=(l+1,nm);todo.append(p)
        # reached by pointer
    print(g[:44],'| timer readers:',' '.join('%x(%s)'%(f,nm) for f,(l,nm) in lev.items() if l==0 and f)[:140])
    for f,(l,nm) in sorted(own.items()):
        print('   %s %x via %s, %d calls to it | %s'%('N' if hit(N,f) else '-',f,nm,len(c.calls.get(f,[])),' '.join(names(info[f][1]))[:110]))
if __name__=='__main__':
    for n in sys.argv[1:]:
        try: one(n)
        except Exception as e: print(n,'error',e)
