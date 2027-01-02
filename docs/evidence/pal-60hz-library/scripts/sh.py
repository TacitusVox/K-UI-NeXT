# small SH-4 helpers: image loading, literals, calls, constants before a call
import struct,re,subprocess,os,glob,gzip
B=0x8c010000
class Img:
    def __init__(s,b,base=B):
        s.b=b;s.base=base;s.n=len(b);s.H=struct.unpack('<%dH'%(s.n//2),b[:s.n//2*2])
    def has(s,a): a=(a&0x1fffffff)|0x80000000;return s.base<=a<s.base+s.n-4
    def h(s,a): return s.H[(((a&0x1fffffff)|0x80000000)-s.base)>>1]
    def w(s,a): return struct.unpack_from('<I',s.b,((a&0x1fffffff)|0x80000000)-s.base)[0]
    def sw(s,a): return struct.unpack_from('<h',s.b,((a&0x1fffffff)|0x80000000)-s.base)[0]
def sx(v,n): return v-(1<<n) if v>>(n-1)&1 else v
def const_before(im,a,reg,back=40):
    """value of reg at address a (before executing a), scanning straight back; follows mov Rm,Rn; returns (kind,value,addr)"""
    x=a-2;r=reg;k=0
    while k<back and im.has(x):
        c=im.h(x);n=c>>8&15;m=c>>4&15;o=c>>12
        if o==0xe and n==r: return ('i',sx(c&255,8),x)
        if o==0xd and n==r: return ('l',im.w((x&~3)+4+(c&255)*4),x)
        if o==0x9 and n==r: return ('w',im.sw(x+4+(c&255)*2),x)
        if o==6 and (c&15)==3 and n==r: r=m
        elif o==6 and n==r: return ('m',c,x)        # loaded from memory
        elif o==5 and n==r: return ('m',c,x)
        elif o==7 and n==r: return ('a',c,x)
        elif o in(2,3) and n==r and (c&0xf00f) in(0x2009,0x200a,0x200b,0x300c,0x3008,0x200d): return ('op',c,x)
        elif o==4 and n==r and (c&255) in(0,1,4,5,8,9,0x18,0x19,0x28,0x29,0x24,0x25): return ('op',c,x)
        elif o==0 and n==r and (c&0xff) in(0x29,0x02,0x0a,0x1a): return ('op',c,x)
        elif r==0 and ((c&0xff00) in(0xc400,0xc500,0xc600,0xc700) or (c&0xff00) in(0x8400,0x8500) or (c&0xff00) in (0xc900,0xcb00,0xca00)): return ('m',c,x)
        elif o==0 and n==r and (c&15) in(12,13,14): return ('m',c,x)
        # call in between clobbers r0-r7
        if (c&0xf0ff)==0x400b or o==0xb or (c&0xf0ff)==0x0003:
            if r<8: return ('call',c,x)
        if c==0x000b or o==0xa or (c&0xf0ff)==0x402b: return ('edge',c,x)
        x-=2;k+=1
    return ('?',0,x)
def target(im,ret):
    """callee of the call whose return address is ret"""
    x=ret-4
    if not im.has(x): return None
    c=im.h(x)
    if c>>12==0xb: return x+4+2*sx(c&0xfff,12)
    if (c&0xf0ff)==0x400b:
        k=const_before(im,x,c>>8&15)
        return k[1] if k[0]=='l' else 'r%d:%s'%(c>>8&15,k[0])
    if (c&0xf0ff)==0x0003:
        k=const_before(im,x,c>>8&15)
        return x+4+(k[1] if k[0] in 'lwi' else 0) if k[0] in('l','w') else 'bsrf'
    return None
def dis(im,a,n):
    a=(a&0x1fffffff)|0x80000000
    f='/dev/shm/x%d.bin'%os.getpid();open(f,'wb').write(im.b[a-im.base:a-im.base+2*n])
    o=subprocess.run(['sh4-linux-gnu-objdump','-D','-b','binary','-m','sh4','-EL','--adjust-vma=0x%x'%a,f],capture_output=True,text=True).stdout
    os.unlink(f);out=[]
    for l in o.splitlines():
        m=re.match(r'^(8c[0-9a-f]+):\t([0-9a-f ]+)\t(.*)',l)
        if not m: continue
        x=int(m[1],16);c=im.h(x);e=''
        if c>>12==0xd and im.has((x&~3)+4+(c&255)*4):
            v=im.w((x&~3)+4+(c&255)*4);e=' ;=%x'%v
            if im.has(v):
                q=v-im.base;s_=re.match(rb'[\x20-\x7e]{4,}',im.b[q:q+40]);e+=' '+repr(s_.group()) if s_ else ''
        if c>>12==9 and im.has(x+4+(c&255)*2): e=' ;=%x'%(im.sw(x+4+(c&255)*2)&0xffff)
        out.append('%x: %s%s'%(x,m[3].split('!')[0].strip(),e))
    return out
