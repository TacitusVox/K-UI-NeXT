# stuck.py TAG CFG NNN : calls that ran in a run and never came back (the chain to where a run without data files stops)
import sys,glob,gzip
sys.path.insert(0,'/tmp/eu')
import drop
from mkcf import progfile
tag,cfg,n=sys.argv[1:4]
p=glob.glob('/tmp/eu/t/%s/%s/%s-*/cov.gz'%(tag,cfg,n)) if tag!='r' else glob.glob('/tmp/eu/r/%s/%s-*/cov*'%(cfg,n))
c=gzip.open(p[0]).read()
b=open(progfile(glob.glob('/tmp/eu/g/%s-*'%n)[0]),'rb').read()
B=0x8c010000;h=lambda a:int.from_bytes(b[a-B:a-B+2],'little')
lim=min(len(b)&~1,0x400000)
out=[]
for o in range(0,lim-4,2):
    a=B+o;w=b[o]|b[o+1]<<8
    if (w&0xf0ff)==0x400b or (w&0xf000)==0xb000 or (w&0xf0ff)==0x0003:
        if drop.hit(c,a) and not drop.hit(c,a+4):
            t=None
            if (w&0xf000)==0xb000:
                d=w&0xfff;d=d-0x1000 if d&0x800 else d;t=a+4+2*d
            else:
                r=(w>>8)&15
                for k in range(1,12):
                    x=h(a-2*k)
                    if (x&0xff00)==(0xd000|r<<8):
                        q=((a-2*k)&~3)+4+4*(x&0xff)
                        if 0<=q-B<len(b)-4: t=int.from_bytes(b[q-B:q-B+4],'little')
                        break
            out.append((a,t))
print(' '.join('%x->%s'%(a,'%x'%t if t else '?') for a,t in out))
