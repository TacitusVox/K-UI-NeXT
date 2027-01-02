# cvd.py TAG1 TAG2 CFG NNN : the code ranges that ran in one try.py run and not in the other
import sys,glob,gzip
sys.path.insert(0,'/tmp/eu')
import drop
t1,t2,cfg,n=sys.argv[1:5]
def ld(t): return gzip.open(glob.glob('/tmp/eu/t/%s/%s/%s-*/cov.gz'%(t,cfg,n))[0]).read()
a,b=ld(t1),ld(t2)
def rng(x,y):
    out=[];cur=None
    for ad in range(0x8c010000,0x8d000000,2):
        # quick skip over equal 4K blocks
        h=drop.hit(x,ad) and not drop.hit(y,ad)
        if h:
            if cur and ad-cur[1]<=16: cur[1]=ad
            else:
                cur=[ad,ad];out.append(cur)
    return out
import inspect
if len(sys.argv)>5: print(inspect.getsource(drop.hit))
for nm,x,y in((t1,a,b),(t2,b,a)):
    r=rng(x,y);print('only in',nm,len(r),'ranges:',' '.join('%x-%x'%tuple(c) for c in r[:60]))
