# rts.py NNN ADDR.. : test-only changes that make the listed functions return at once (rts; nop)
import sys,glob
sys.path.insert(0,'/tmp/eu')
from mkcf import progfile
n=sys.argv[1];b=open(progfile(glob.glob('/tmp/eu/g/%s-*'%n)[0]),'rb').read()
o=[]
for a in sys.argv[2:]:
    a=int(a,16);h=[int.from_bytes(b[a-0x8c010000+k:a-0x8c010000+k+2],'little') for k in(0,2)]
    o+=['%x:%04x:000b'%(a,h[0]),'%x:%04x:0009'%(a+2,h[1])]
print(' '.join(o))
