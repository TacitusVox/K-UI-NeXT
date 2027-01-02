# flips.py : in every Windows CE program of the library, how the program waits for the screen: GetFlipStatus loops and Flip flags
import zipfile,io,struct,sys,glob,hashlib
def secs(d):
    if d[:2]!=b'MZ': return None
    pe=struct.unpack_from('<I',d,0x3c)[0]
    if pe+24>len(d) or d[pe:pe+4]!=b'PE\0\0': return None
    mach,n=struct.unpack_from('<HH',d,pe+4);o=struct.unpack_from('<H',d,pe+20)[0];b=struct.unpack_from('<I',d,pe+24+28)[0]
    s=[]
    for i in range(n):
        v,a,r,w=struct.unpack_from('<IIII',d,pe+24+o+40*i+8);f=struct.unpack_from('<I',d,pe+24+o+40*i+36)[0]
        s.append((a+b,min(v,r) if v else r,w,f))
    return mach,b,s
def sx8(v): return v-256 if v&128 else v
def sx12(v): return v-4096 if v&2048 else v
def scan(d,secs_):
    spins=[];flips=[]
    for va,l,w,f in secs_:
        if not f&0x20000000 and not f&0x20: continue
        n=l//2;c=struct.unpack_from('<%dH'%n,d,w) if w+n*2<=len(d) else ()
        n=len(c)
        for i in range(n):
            # virtual call through +72: mov #72,r0 ... mov.l @(r0,rX),rY ... jsr @rY
            if c[i]==0xe048:
                for j in range(i+1,min(i+10,n)):
                    if c[j]&0xf00f==0x000e:            # mov.l @(r0,Rm),Rn
                        y=c[j]>>8&15
                        for k in range(j+1,min(j+8,n)):
                            if c[k]==0x400b|y<<8:       # jsr @Ry
                                args=[c[q] for q in range(max(0,i-6),min(k+2,n))]
                                a5=[x&255 for x in args if x&0xff00==0xe500]
                                # a backward branch after the call
                                back=None
                                for q in range(k+2,min(k+14,n)):
                                    if c[q]>>8 in(0x8b,0x89,0x8f,0x8d):
                                        t=q+2+sx8(c[q]&255)
                                        if k-40<=t<=j: back=(c[q]>>8,t);break
                                    if c[q]>>12==0xa:
                                        t=q+2+sx12(c[q]&4095)
                                        if k-40<=t<=j: back=(0xa,t);break
                                spins.append((va+2*k,a5,back is not None and '%x->%x'%(back[0],va+2*back[1])))
                                break
                        break
            # Flip: mov.l @(44,rX),rY ; jsr @rY with r5=0 and r6=flags
            if c[i]&0xf00f==0x500b:
                y=c[i]>>8&15
                for k in range(i+1,min(i+10,n)):
                    if c[k]==0x400b|y<<8:
                        args=[c[q] for q in range(max(0,i-10),min(k+2,n))]
                        a6=[x&255 for x in args if x&0xff00==0xe600];a5=[x&255 for x in args if x&0xff00==0xe500]
                        flips.append((va+2*k,a5,a6));break
    return spins,flips
def games(paths):
    for p in paths:
        z=zipfile.ZipFile(p)
        for n in z.namelist():
            if n.startswith('games/') and n.endswith('.zip'):
                try: yield n[6:-4],zipfile.ZipFile(io.BytesIO(z.read(n)))
                except Exception as e: print('??',n,e)
if __name__=='__main__':
    seen={}
    for g,z in games(sorted(sys.argv[1:])):
        nl=z.namelist()
        if not any('WINCEOS' in x.upper() for x in nl): continue
        for x in nl:
            if x.endswith('/') or x.lower().endswith(('.json','.txt')): continue
            d=z.read(x)
            if d[:2]!=b'MZ': continue
            s=secs(d)
            if not s: continue
            h=hashlib.sha1(d).hexdigest()[:8]
            if h in seen: print('%-46s %-24s same as %s'%(g[:46],x[-24:],seen[h]));continue
            sp,fl=scan(d,s[2]);seen[h]=g[:30]+'/'+x
            sp=[a for a in sp if 2 in a[1] or 1 in a[1]] ; fl=[a for a in fl if 0 in a[1] and a[2]]
            print('%-46s %-24s spins:%s  flips:%s'%(g[:46],x[-24:],' '.join('%x(%s)%s'%(a,','.join(map(str,b)),'LOOP' if c else '') for a,b,c in sp[:8]),' '.join('%x[%s]'%(a,','.join(map(str,c))) for a,b,c in fl[:8])))
