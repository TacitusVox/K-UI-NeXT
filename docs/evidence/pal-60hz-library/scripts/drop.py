# drop.py [NNN..] : for games that go to 60 Hz by themselves on a US console, every 50 Hz picture number in the program, and whether the US run or the European run got there
import sys,os,glob,gzip,zlib;sys.path.insert(0,'/tmp/eu')
from mkcf import progfile,key
import mv,cls
def cov(c,g):
    p='/tmp/eu/r/%s/%s/cov.gz'%(c,g)
    return gzip.open(p).read() if os.path.exists(p) else None
def hit(b,a):
    i=(a&0xffffff)>>1
    return bool(b and b[i>>3]>>(i&7)&1)
def start_state(c,g):
    r=cls.last(c,g);return r['seq'] if r else []
if __name__=='__main__':
    seen={};A=sys.argv[1:]
    for d in sorted(glob.glob('/tmp/eu/g/*')):
        g=os.path.basename(d);n=g[:3]
        if A and n not in A: continue
        f=progfile(d)
        if not f: continue
        k=zlib.crc32(open(f,'rb').read())
        if k in seen: seen[k].append(n);continue
        seen[k]=[n]
        s=start_state('N',g)
        if not s or s[0][1]!='60' and not A: continue
        try: p,o=mv.scan(n)
        except Exception as e: print(n,'scan failed',e);continue
        N=cov('N',g);Pc=cov('P',g)
        L=[]
        for x,a,v,u in o:
            t='N' if hit(N,x) else 'P' if hit(Pc,x) else ('p' if hit(Pc,a) else '-')
            L.append('%s:%x@%x(%s)'%(t,v,x,'call' if 'call' in u else 'st'))
        later=[q for q in L if q[0] in '-pN']
        print(n,g[4:34].ljust(30),'P%d'%sum(q[0]=='P' for q in L),' '.join(later[:14]),'…%d'%len(later) if len(later)>14 else '')
