# toc.py GDI : the disc's file list from its own directory; checks against a saved inventory if given. Raw 2352 sectors.
import sys,struct,os,json,hashlib
g=sys.argv[1];d=os.path.dirname(g);T=[]
for l in open(g).read().split('\n')[1:]:
    w=l.split()
    if len(w)>=6: T.append((int(w[1]),int(w[3]),os.path.join(d,w[4].strip('"')),w[2]))
def sec(lba,n=1):
    for s,z,f,t in reversed(T):
        if lba>=s:
            with open(f,'rb') as h:
                h.seek((lba-s)*z);b=h.read(z*n)
            return b''.join(b[i*z+(16 if z==2352 else 0):i*z+(16 if z==2352 else 0)+2048] for i in range(n))
def rd(lba,size): return sec(lba,(size+2047)//2048)[:size]
def walk(lba,size,p=''):
    b=rd(lba,size);o=0
    while o<size:
        l=b[o]
        if not l: o=(o//2048+1)*2048;continue
        r=b[o:o+l];n=r[33:33+r[32]];a,s=struct.unpack_from('<I',r,2)[0],struct.unpack_from('<I',r,10)[0]
        if n not in(b'\0',b'\1'):
            n=n.decode('latin1').split(';')[0];d2=r[25]&2;yield p+n,a,s,d2
            if d2: yield from walk(a,s,p+n+'/')
        o+=l
if __name__=='__main__':
    ip=sec(45000);print(ip[:0x100].decode('latin1').replace('\0',' ')[:256])
    v=sec(45016);a,s=struct.unpack_from('<I',v,158)[0],struct.unpack_from('<I',v,166)[0]
    L=list(walk(a,s))
    if len(sys.argv)>2 and sys.argv[2].endswith('.json'):
        j=json.load(open(sys.argv[2]))['inventory'];A={(x.strip('/').upper(),l,z) for x,l,z,f in L};B={(e['path'].strip('/').upper(),e['lba'],e['bytes']) for e in j}
        print('files',len(A),len(B),'same',A==B,sorted(A^B)[:6])
    for x in L:
        if len(sys.argv)>2 and sys.argv[-1].upper() in x[0].upper(): print(*x,hashlib.sha256(rd(x[1],x[2])).hexdigest()[:12] if x[2]<8<<20 else '')
