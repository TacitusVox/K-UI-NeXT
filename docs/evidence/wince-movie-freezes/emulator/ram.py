# ram.py DUMP : a memory picture of the emulated console; user words by the process's page tables (RE2's kernel)
import struct
class Ram:
    def __init__(s,f,kd=0x8c139800,slot=6): s.d=open(f,'rb').read();s.kd=kd;s.slot=slot
    def k(s,a): return struct.unpack_from('<I',s.d,a&0xffffff)[0]
    def phys(s,va,slot=None):
        slot=s.slot if slot is None else slot
        if va>=0x80000000: return va&0xffffff
        if va<0x2000000: va|=slot<<25
        t=s.k(s.kd+0xa0+4*(va>>25));t=s.k(t+4*((va>>16)&511))
        if t<0x8c000000: return None
        e=s.k(t+12+4*((va>>12)&15))
        return ((e&0x1ffff000)|(va&4095))&0xffffff if e&1 else None
    def u(s,va,slot=None):
        p=s.phys(va&~3,slot);return None if p is None else struct.unpack_from('<I',s.d,p)[0]
    def h(s,va,slot=None):
        w=s.u(va,slot);return None if w is None else (w>>16 if va&2 else w&0xffff)
