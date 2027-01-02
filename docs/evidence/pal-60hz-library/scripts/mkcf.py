# run the recursive analysis once for each distinct first program; keep the text
import sys,os,glob,hashlib,gzip,subprocess;sys.path.insert(0,'/tmp/eu')
from concurrent.futures import ThreadPoolExecutor
def bootname(d): return open(d+'/IP.BIN','rb').read()[0x60:0x70].decode('latin1').strip()
def progfile(d):
    n=bootname(d)
    for f in os.listdir(d):
        if f.upper()==n.upper(): return d+'/'+f
def key(d):
    f=progfile(d);return hashlib.sha256(open(f,'rb').read()).hexdigest()[:16] if f else None
def do(d):
    f=progfile(d);k=key(d)
    if not f: return os.path.basename(d),None
    o='/tmp/eu/cf/%s.txt.gz'%k
    if not os.path.exists(o):
        cov=None;c='/tmp/eu/r/N/%s/cov.gz'%os.path.basename(d)
        t='/dev/shm/cov_%s'%k
        if os.path.exists(c): open(t,'wb').write(gzip.open(c).read())
        r=subprocess.run(['/root/w/an/cfg',f,'8c010000','8c010000']+(['-c',t] if os.path.exists(c) else []),capture_output=True,cwd='/tmp',timeout=600).stdout
        gzip.open(o,'wb',compresslevel=3).write(r)
        if os.path.exists(t): os.unlink(t)
    return os.path.basename(d),k
if __name__=='__main__':
    os.makedirs('/tmp/eu/cf',exist_ok=True)
    seen=set();ds=[]
    for d in sorted(glob.glob('/tmp/eu/g/*')):
        k=key(d)
        if k and k not in seen: seen.add(k);ds.append(d)
    with ThreadPoolExecutor(2) as ex:
        for i,(n,k) in enumerate(ex.map(do,ds)):
            if k is None: print('none',n)
    print('done',len(ds))
