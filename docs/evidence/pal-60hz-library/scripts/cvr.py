# cvr.py TAG CFG NNN ADDR.. : whether addresses ran in a try.py run (TAG) ; "r" as TAG = the normal run
import sys,glob,gzip,os
B=0x8c010000
tag,cfg,n=sys.argv[1:4]
p=glob.glob('/tmp/eu/t/%s/%s/%s-*/cov.gz'%(tag,cfg,n)) if tag!='r' else glob.glob('/tmp/eu/r/%s/%s-*/cov*'%(cfg,n))
b=gzip.open(p[0]).read()
print(p[0],len(b))
from importlib import import_module
sys.path.insert(0,'/tmp/eu')
import drop
for a in sys.argv[4:]:
    x=int(a,16)
    print(a,drop.hit(b,x) if True else '')
