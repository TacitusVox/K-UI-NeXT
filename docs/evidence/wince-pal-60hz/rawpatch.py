# rawpatch.py SRC.gdi OUTDIR EXE-FILE va:hex.. : copy of a raw disc (links) with its data track changed and the IP fields for a US console
import sys,os,struct
sys.path.insert(0,'/root/w/t')
from pe import Pe
src,out,exe=sys.argv[1:4];sd=os.path.dirname(src);os.makedirs(out,exist_ok=True)
L=[l.split() for l in open(src).read().splitlines()[1:] if l.strip()]
E=open(exe,'rb').read() if exe!='-' else b'';p=Pe(exe) if exe!='-' else None
import shutil
n=0
for l in L:
    f=l[4].strip('"');d=out+'/'+f
    if os.path.lexists(d): os.remove(d)
    if l[2]=='4' and int(l[1])>=45000:
        b=bytearray(open(sd+'/'+f,'rb').read());B0=bytes(b);ss=int(l[3]);h=16 if ss==2352 else 0
        if int(l[1])==45000: b[h+0x30:h+0x38]=b'JUE     ';b[h+0x40:h+0x4a]=b'T0000TEST '
        for a in sys.argv[4:]:
            va,x=a.split(':');x=bytes.fromhex(x);o=p.off(int(va,16));s=E[o//2048*2048:o//2048*2048+2048];c=0
            i=-1
            while True:
                i=B0.find(s[:512],i+1)
                if i<0:break
                if (i-h)%ss==0 and B0[i:i+2048]==s: q=i+o%2048;print(f,'sector',(i-h)//ss+int(l[1]),b[q:q+len(x)].hex(),'->',x.hex());b[q:q+len(x)]=x;n+=1
        open(d,'wb').write(b)
    else: os.symlink(sd+'/'+f,d)
shutil.copy(src,out);print('changed',n)
