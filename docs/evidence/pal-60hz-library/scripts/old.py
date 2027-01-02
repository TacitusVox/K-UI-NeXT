# old.py NNN ADDR.. : the halfwords there, as ADDR:OLD
import sys,glob
sys.path.insert(0,'/tmp/eu')
from mkcf import progfile
b=open(progfile(glob.glob('/tmp/eu/g/%s-*'%sys.argv[1])[0]),'rb').read()
print(' '.join('%x:%04x'%(int(a,16),int.from_bytes(b[int(a,16)-0x8c010000:int(a,16)-0x8c010000+2],'little')) for a in sys.argv[2:]))
