# th.py RAM : processes, threads (state, priority, where they stand, return addresses on their stacks) of a Windows CE game's memory picture
import struct,sys
d=open(sys.argv[1],'rb').read();kd=int(sys.argv[2],16) if len(sys.argv)>2 else 0x8c139800
def k(a): return struct.unpack_from('<I',d,a&0xffffff)[0]
def phys(va,slot):
    if va>=0x80000000: return va&0xffffff
    if va<0x2000000: va|=slot<<25
    t=k(kd+0xa0+4*(va>>25))
    if t<0x8c000000: return None
    t=k(t+4*((va>>16)&511))
    if t<0x8c000000: return None
    e=k(t+12+4*((va>>12)&15));return ((e&0x1ffff000)|(va&4095))&0xffffff if e&1 else None
def u(va,slot):
    p=phys(va&~3,slot);return None if p is None else struct.unpack_from('<I',d,p)[0]
def h(va,slot):
    w=u(va,slot);return None if w is None else (w>>16 if va&2 else w&0xffff)
def wstr(a,slot):
    o=''
    for i in range(64):
        c=h(a+2*i,slot)
        if not c: break
        o+=chr(c) if 32<=c<127 else '?'
    return o
arr=k(k(kd+0x90)) if 0 else None
# the process array: entries of 0x9c bytes, dwVMBase=(slot+1)<<25 at +12; find it from the current process
cur=k(kd+0x90);print('kd',hex(kd),'current thread',hex(k(kd+8)),'process',hex(cur),'ms',k(kd+0x88))
base=k(cur+12)>>25;array=cur-0x9c*(base-1)
for s in range(32):
    p=array+0x9c*s
    if k(p+12)!=(s+1)<<25: continue
    name=''
    for o in range(0x18,0x9c,4):
        v=k(p+o)
        if 0x8c000000<=v<0x8d000000 or 0<v<0x2000000:
            n=wstr(v,s+1)
            if len(n)>3 and '.' in n: name=n;break
    print('process',s,hex(p),name,'words',' '.join('%x'%k(p+4*i) for i in range(12)))
    t=k(p+16);n=0
    while 0x8c000000<=t<0x8d000000 and n<40:
        n+=1;st=k(t+0xac)
        print('  thread %x w0 %x prio? %x pc %x sp %x'%(t,k(t),k(t+4),k(t+0xb0),st),'regs',' '.join('%x'%k(t+4*i) for i in range(2,12)))
        # return addresses on the stack: an address just after a jsr/bsr with its slot
        out=[]
        for i in range(300):
            v=u(st+4*i,s+1)
            if v is None: break
            if v&1 or v<0x10000: continue
            if v>=0x2000000 and not 0x8c000000<=v<0x8d000000: continue
            c=h(v-4,s+1)
            if c is None: continue
            if (c&0xf0ff)==0x400b or (c&0xf000)==0xb000 or (c&0xf0ff)==0x0003: out.append('%x'%v)
            if len(out)>=14: break
        print('     stack',' '.join(out))
        t=k(t+8)
