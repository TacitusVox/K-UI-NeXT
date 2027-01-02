import sys,os,subprocess,bisect,collections,glob,re,gzip,struct;sys.path.insert(0,'/tmp/eu')
from sh import *
def pv(s):
    """value set from the tool's text: None = unknown, else frozenset of (tag, value, size)"""
    if s=='-': return None
    o=[]
    for x in s.split(','):
        m=re.match(r'^(m)([0-9a-f]+)\.(\d)$',x)
        if m: o.append(('m',int(m[2],16),int(m[3])));continue
        if x[0]=='A': o.append(('a',int(x[1:]),0));continue
        if x[0]=='r': o.append(('r',int(x[1:],16),0));continue
        if x[0]=='s': o.append(('s',int(x[1:]),0));continue
        if x[0]=='t': o.append(('t',int(x[1:],16),0));continue
        if x[0]=='g': o.append(('g',int(x[1:],16),0));continue
        o.append(('c',int(x,16),0))
    return frozenset(o)
def sv(v):
    if v is None: return '-'
    return '|'.join({'c':'%x'%x[1],'m':'[%x]'%x[1],'a':'arg%d'%x[1],'r':'ret(%x)'%x[1],'s':'sp%+d'%x[1],'t':'tab(%x)'%x[1],'g':'gbr+%x'%x[1]}[x[0]] for x in sorted(v))
def consts(v): return sorted(x[1] for x in v if x[0]=='c') if v else []
class CF:
    def __init__(s,path,base=B,cov=None,entries=()):
        s.path=path;b=open(path,'rb').read();s.im=Img(b,base)
        a=['/root/w/an/cfg',path,'%x'%base]+['%x'%e for e in (entries or [base])]
        if cov: a+=['-c',cov]
        o=subprocess.run(a,capture_output=True,text=True,cwd='/tmp').stdout
        s.F={};s.C={};s.to=collections.defaultdict(list);s.L=collections.defaultdict(list);s.S=collections.defaultdict(list);s.P=collections.defaultdict(list);s.Wd=collections.defaultdict(list);s.acc={}
        for l in o.splitlines():
            p=l.split();k=p[0]
            if k=='F': s.F[int(p[1],16)]=(int(p[2],16),int(p[3],16))
            elif k=='C':
                a=int(p[1],16);t=int(p[4],16) if p[4][0]!='?' else None
                s.C[a]=(int(p[2],16),p[3],t,p[4:],[pv(x) for x in p[5:9]])
                if t is not None: s.to[t].append(a)
            elif k=='L': s.L[int(p[3],16)].append((int(p[1],16),int(p[2],16),int(p[4])))
            elif k=='S': s.S[int(p[3],16)].append((int(p[1],16),int(p[2],16),int(p[4]),pv(p[5])))
            elif k=='P': s.P[int(p[3],16)].append((int(p[1],16),int(p[2],16)))
            elif k=='W': s.Wd[int(p[2],16)].append(int(p[1],16))
        s.fs=sorted(s.F)
    def owner(s,a):
        """function that holds address a (by reached range; nearest start below when several)"""
        c=s.C.get(a)
        if c: return c[0]
        i=bisect.bisect_right(s.fs,a)-1;k=0
        while i>=0 and k<40:
            f=s.fs[i];lo,hi=s.F[f]
            if lo<=a<hi: return f
            i-=1;k+=1
        return None
