# fn.py ADDR... : disassembles the function at/around each address with literals resolved
import sys,struct,re,subprocess
d=open('/tmp/g/x/re2a/BIO2DC.EXE','rb').read();B=0x11000-0x400
secs=[(0x11000,0x131200,0x400),(0x143000,0x2000,0x131600),(0x145000,0x2000,0x133600),(0x147000,0x2000,0x135600),(0x149000,0x1a00,0x137600),(0x14b000,0x2200,0x139000),(0x14e000,0x4d800,0x13b200)]
def off(a):
    for v,n,o in secs:
        if v<=a<v+n: return o+a-v
def w(a):
    o=off(a); return struct.unpack_from('<I',d,o)[0] if o is not None else None
def h(a):
    o=off(a); return struct.unpack_from('<H',d,o)[0]
lines={}
for l in open('/tmp/re2.dis'):
    m=re.match(r'\s*([0-9a-f]+):\t[0-9a-f ]+\t(.*)',l)
    if m: lines[int(m[1],16)]=m[2].strip()
# .pdata gives function starts
pd=sorted(struct.unpack_from('<I',d,0x188a00+8*i)[0] for i in range(0x91f0//8)); 
import bisect
if __name__=='__main__':
  for s in sys.argv[1:]:
    a=int(s,16);i=bisect.bisect_right(pd,a)-1;st=pd[i];en=pd[i+1]
    print('== %x..%x'%(st,en))
    x=st
    while x<min(en,st+0x500):
        t=lines.get(x,'?');c=h(x);n=''
        if c>>12==0xd: q=((x&~3)+4+(c&255)*4);n='  ; =%x'%(w(q) or 0)
        if c>>12==0x9: q=x+4+(c&255)*2;n='  ; =%x'%h(q)
        print('%x: %s%s'%(x,t.split('!')[0],n));x+=2
