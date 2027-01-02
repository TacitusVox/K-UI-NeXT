import glob,gzip,os,sys
sys.path.insert(0,'/tmp/eu')
from mkcf import progfile
bc=bytes(bin(i).count('1') for i in range(256))
out=[]
for d in sorted(glob.glob('/tmp/eu/r/%s/*-*'%(sys.argv[1] if len(sys.argv)>1 else 'N'))):
    g=os.path.basename(d);c=glob.glob(d+'/cov*')
    if not c: continue
    b=(gzip.open(c[0]) if c[0].endswith('gz') else open(c[0],'rb')).read()
    try: f=progfile('/tmp/eu/g/'+g);sz=os.path.getsize(f)
    except Exception as e: continue
    lo=0x10000>>4;hi=(0x10000+sz)>>4
    n=sum(b[lo:hi].translate(bc));out.append((n/(sz/2),g,n,sz))
out.sort(reverse=True)
for x in out[:40]: print('%.3f %s %d of %d'%x)
