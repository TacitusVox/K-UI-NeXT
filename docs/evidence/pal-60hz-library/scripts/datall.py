# datall.py NNN|A:B [LO HI] : every whole number and decimal changed in place (datdif/datint), with the ratio here/there between LO and HI (default 0.7 1.45), nearest code or table address
import sys;sys.path.insert(0,'/tmp/eu')
import datdif,datint
from fltset import PA
n=datint.pairs([sys.argv[1]])[0];lo,hi=(float(sys.argv[2]),float(sys.argv[3])) if len(sys.argv)>3 else (.7,1.45)
N,cov,w,h=datint.run(n,4000)
for c in w+h:
    r=c[2]/c[3]
    if lo<=r<=hi: print('%x %x %d < %d (%.3f)'%(0x8c010000+2*c[0],0x8c010000+2*c[1],c[2],c[3],r))
datdif.prog=datint.prog2
for c in datdif.changed(n,4000)[2]:
    if datdif.dec(c[2]) and datdif.dec(c[3]) and c[2]*c[3]>0 and lo<=c[2]/c[3]<=hi: print('%x %x %g < %g (%.3f) decimal'%(0x8c010000+4*c[0],0x8c010000+4*c[1],c[2],c[3],c[2]/c[3]))
