# Study tool (B2): where a program loads the two firmware literals the exit check counts (the system-call vector
# 0x8c0000e0 and the boot entry 0x8c008300, any address alias), and where the loader prologue stands.
# Prints offsets and the platform constants only. usage: python3 -I census.py PROGRAM [PAIR_OFFSET]
import sys, struct
d=open(sys.argv[1],'rb').read(); load=0x8c010000
pair=int(sys.argv[2]) if len(sys.argv)>2 else None
def u16(a): return struct.unpack_from('<H',d,a)[0]
def u32(a): return struct.unpack_from('<I',d,a)[0]
pro=[a for a in range(0,len(d)-8,2) if u16(a)==0x2fe6 and u16(a+2)==0x2fd6 and u16(a+4)==0x4f22 and u16(a+6)==0x7ff4]
cmp_=[a for a in range(0,len(d)-6,2) if u16(a)==0x2fe6 and u16(a+2)==0x4f22 and u16(a+4)==0x7ff4]
print('loader prologues (2fe6 2fd6 4f22 7ff4) at',pro,' compact prologues (2fe6 4f22 7ff4) at',cmp_)
for a in range(0,len(d)-2,2):
    op=u16(a)
    if (op&0xf000)!=0xd000: continue
    lit=((a+4)&~3)+4*(op&255)
    if lit+4>len(d): continue
    v=u32(lit); ph=v&0x1fffffff
    if ph in (0x0c0000e0,0x0c008300) and (v>>29) in (0,4,5):
        rel=''
        if pair is not None: rel+=' pair%+d'%(a-pair)
        for q in pro+cmp_:
            if -8<=a-q<0xb0: rel+=' loader@%d%+d'%(q,a-q)
        print('load at %d r%d of %08x (literal at %d, 4-aligned position %s)%s'%(a,(op>>8)&15,v,lit,'yes' if a%4==0 else 'no',rel))
