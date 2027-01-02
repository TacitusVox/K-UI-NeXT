# mk.py OUT SRC LBA off:hex ... : a copy of an extracted disc with bytes of one file (at LBA) changed; other tracks are links
import sys,os,shutil
o,s,l=sys.argv[1],sys.argv[2],int(sys.argv[3]);os.makedirs(o,exist_ok=True)
L=open(s+'/disc.gdi').read().split('\n');T=[x.split() for x in L[1:] if len(x.split())>=6]
t=[x for x in T if int(x[1])<=l][-1];assert t[3]=='2352'
for x in T:
    p=o+'/'+x[4]
    if os.path.lexists(p): os.remove(p)
    if x is t: shutil.copyfile(s+'/'+x[4],p)
    else: os.symlink(os.path.abspath(s+'/'+x[4]),p)
shutil.copyfile(s+'/disc.gdi',o+'/disc.gdi')
with open(o+'/'+t[4],'r+b') as f:
    for a in sys.argv[4:]:
        k,h=a.split(':');k=int(k,0);b=bytes.fromhex(h)
        for i,c in enumerate(b):
            q=(l+(k+i)//2048-int(t[1]))*2352+16+(k+i)%2048;f.seek(q);w=f.read(1);f.seek(q);f.write(bytes([c]));print(hex(k+i),w.hex(),'->','%02x'%c)
