# SPDX-License-Identifier: GPL-3.0-only
# usage: python3 -I pictures.py ZIP : every picture in every .CHB and what the game asks its pool for it
import sys,zipfile,struct,collections
z=zipfile.ZipFile(sys.argv[1]); worst=[]
for n in z.namelist():
    if not n.endswith('.CHB'): continue
    b=z.read(n); ver,cnt=struct.unpack_from('<HI',b,0); o=6; kinds=collections.Counter(); big=(0,)
    ok=True
    for i in range(cnt):
        if o+24>len(b): ok=False;break
        nm=b[o:o+12].split(b'\0')[0].decode('latin1'); fl=struct.unpack_from('<H',b,o+12)[0]; p=o+14
        if fl&0x80: p+=12
        fmt,w,h=struct.unpack_from('<IHH',b,p); p+=8
        if fl&0x10: size=struct.unpack_from('<I',b,p)[0]; p+=4; k='packed'
        else: size=w*h*(4 if fmt==0 else 2); k='plain'
        kinds[(k,w,h,fmt,hex(fl))]+=1; big=max(big,(size,k,w,h,nm,i)); o=p+size
    print(n[10:],'v%d'%ver,cnt,'end ok' if ok and o==len(b) else 'END %d of %d'%(o,len(b)),'biggest',big)
    worst.append((big,n))
print('worst',sorted(worst,reverse=True)[:6])
