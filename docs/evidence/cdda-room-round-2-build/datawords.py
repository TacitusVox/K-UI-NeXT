#!/usr/bin/env python3
# Words in the worker's non-code allocated sections that point into the named objects (any P1/P2 alias)
import struct,subprocess,sys
elf=sys.argv[1]; names=sys.argv[2:]
nm=subprocess.check_output(["sh-elf-nm","-S",elf],text=True)
objs={}
for l in nm.splitlines():
    p=l.split()
    if len(p)==4 and p[3] in names: objs[p[3]]=(int(p[0],16)&0x1fffffff,int(p[1],16))
print("objects:",{k:(hex(a),n) for k,(a,n) in objs.items()})
data=open(elf,"rb").read()
secs=subprocess.check_output(["sh-elf-readelf","-W","-S",elf],text=True)
hits=0
for line in secs.splitlines():
    if "]" not in line or "Nr" in line or not line.strip().startswith("["): continue
    p=line.split("]",1)[1].split()
    name,typ,addr,off,size=p[0],p[1],int(p[2],16),int(p[3],16),int(p[4],16)
    if typ!="PROGBITS" or addr==0: continue
    for i in range(0,size-3,4 if name!=".text" else 2):
        v=struct.unpack_from("<I",data,off+i)[0]&0x1fffffff
        for k,(a,n) in objs.items():
            if a<=v<a+n:
                hits+=1; print(f"{name} {addr+i:08x} -> {k}+{v-a:#x}")
print("hits",hits)
