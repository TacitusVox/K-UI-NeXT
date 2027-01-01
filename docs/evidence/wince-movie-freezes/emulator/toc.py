# toc.py BIN : modules of a Windows CE image (B000FF or raw at 8c010000)
import struct,sys
d=open(sys.argv[1],'rb').read()
if d[:7]==b'B000FF\n':
    s,l=struct.unpack_from('<II',d,7);im=bytearray(l);p=15
    while p<len(d):
        a,n,c=struct.unpack_from('<III',d,p);p+=12
        if not a: break
        im[a-s:a-s+n]=d[p:p+n];p+=n
    base=s;im=bytes(im)
else: base=0x8c010000;im=d[0x800:] if d[0x840:0x844]==b"ECEC" else d
def w(a): return struct.unpack_from('<I',im,a-base)[0]
def st(a):
    o=a-base;return im[o:im.index(b'\0',o)].decode('latin1')
i=im.find(b'ECEC');hdr=struct.unpack_from('<I',im,i+4)[0]
print('base %x len %x ECEC at %x hdr %x'%(base,len(im),base+i,hdr))
f=struct.unpack_from('<17I',im,hdr-base);n=f[4]
print('nummods',n,[hex(x) for x in f])
for k in range(n):
    o=hdr+0x54+32*k
    at,t0,t1,sz,nm,e32,o32,load=struct.unpack_from('<8I',im,o-base)
    vb=struct.unpack_from('<I',im,e32-base+8)[0];nobj=struct.unpack_from('<H',im,e32-base)[0];vs=struct.unpack_from('<I',im,e32-base+0x14)[0]
    secs=[struct.unpack_from('<6I',im,o32-base+24*j) for j in range(nobj)]
    print('%-14s e32 %x vbase %x '%(st(nm),e32,vb)+' '.join('[rva %x vs %x ps %x data %x real %x fl %x]'%(s[1],s[0],s[2],s[3],s[4],s[5]) for s in secs))
