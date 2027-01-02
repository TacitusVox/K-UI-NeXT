# mvhz.py NNN... : the CRI movie player's start: address of the function that turns the mode number into 50000 or 59940 (thousandths of a picture a second), the variable it fills, and its callers
import sys,glob,struct,os;sys.path.insert(0,'/tmp/eu')
from mkcf import progfile
B=0x8c010000
def find(n):
    d=glob.glob('/tmp/eu/g/%s-*'%n)[0];b=open(progfile(d),'rb').read();L=len(b)
    H=struct.unpack('<%dH'%(L//2),b[:L//2*2]);W=lambda a:struct.unpack_from('<I',b,a-B)[0]
    out=[]
    i=b.find(b'\x50\xc3\0\0')
    while i>=0:
        if i%4==0:
            a=B+i
            near=[x for x in (a+4,a-4,a+8) if B<=x<B+L-4 and W(x)==0xea24]
            if near:
                # instruction that loads it
                for p in range(max(B,a-1024)&~1,a,2):
                    h=H[(p-B)//2]
                    if h>>12==0xd and ((p&~3)+4+4*(h&255))==a:
                        rn=h>>8&15
                        for q in range(p+2,p+8,2):
                            g=H[(q-B)//2]
                            if g&0xf00f==0x2002 and (g>>4&15)==rn:
                                rm=g>>8&15;v=None
                                for k in range(p,p-80,-2):
                                    f=H[(k-B)//2]
                                    if f>>12==0xd and (f>>8&15)==rm: v=W((k&~3)+4+4*(f&255));break
                                out.append((p,v));break
        i=b.find(b'\x50\xc3\0\0',i+1)
    return out
if __name__=='__main__':
    for n in sys.argv[1:]: print(n,[('%x'%p,'%x'%v if v else None) for p,v in find(n)])
