import sys,subprocess,bisect,collections;sys.path.insert(0,'/tmp/eu')
from sh import *
class CG:
    def __init__(s,path,base=B,lo=None,hi=None):
        b=open(path,'rb').read();s.im=Img(b,base);s.calls=collections.defaultdict(list);s.site={};s.L=collections.defaultdict(list);s.S=collections.defaultdict(list);s.P=collections.defaultdict(list);s.ind={}
        o=subprocess.run(['/root/w/an/cg',path,'%x'%base]+(['%x'%lo,'%x'%hi] if lo else []),capture_output=True,text=True).stdout
        x=lambda q:None if q=='-' else int(q,16)
        for l in o.splitlines():
            p=l.split();a=int(p[1],16)
            if p[0] in 'CJ': t=int(p[2],16);s.calls[t].append(a);s.site[a]=(t,[x(q) for q in p[3:7]],p[0])
            elif p[0]=='B': s.site[a]=(int(p[2],16),[x(q) for q in p[3:7]],'B')
            elif p[0]=='I': s.ind[a]=(p[2],[x(q) for q in p[3:7]])
            elif p[0]=='L': s.L[int(p[2],16)].append((a,int(p[3])))
            elif p[0]=='S': s.S[int(p[2],16)].append((a,int(p[3]),x(p[4])))
            elif p[0]=='P': s.P[int(p[2],16)].append(a)
        s.starts=sorted(t for t in s.calls if s.im.has(t) and not t&1)
    def words(s,v):
        """aligned words equal to v (any mirror)"""
        out=[]
        for m in(0x8c000000,0x0c000000,0xac000000):
            q=struct.pack('<I',(v&0xffffff)|m);i=s.im.b.find(q)
            while i>=0:
                if i%4==0: out.append(s.im.base+i)
                i=s.im.b.find(q,i+1)
        return out
    def start(s,a):
        """start of the function around a: nearest call target at or before a, or the address after an rts whose next code is a prologue"""
        i=bisect.bisect_right(s.starts,a)-1
        t=s.starts[i] if i>=0 else s.im.base
        # look for a later prologue after an rts that is not a known call target (function reached only by pointer)
        x=a
        while x>t+2:
            c=s.im.h(x)
            if c in(0x2fe6,0x4f22,0x2f86,0x2f96,0x2fa6,0x2fb6,0x2fc6,0x2fd6) :
                y=x
                while y-2>=t and (s.im.h(y-2)&0xff0f) in(0x2f06,) : y-=2
                z=y-2
                # preceded by padding / literal / rts slot
                if z-2>t and (s.im.h(z-2)==0x000b or s.im.h(z-4)==0x000b or s.im.h(z)==0x0009 and s.im.h(z-4)==0x000b): return y
                x=y
            x-=2
        return t
    def end(s,a):
        i=bisect.bisect_right(s.starts,a);return s.starts[i] if i<len(s.starts) else s.im.base+s.im.n-4
