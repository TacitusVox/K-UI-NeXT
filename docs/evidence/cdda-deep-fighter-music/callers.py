import sys,struct
d=open(sys.argv[1],'rb').read();B=0x8c010000
w=lambda a:struct.unpack_from('<H',d,a-B)[0]; l=lambda a:struct.unpack_from('<I',d,a-B)[0]
def func(a):  # previous rts +4
    for b in range(a,max(B,a-6000),-2):
        if w(b)==0x000b: return b+4
    return 0
def callers(v):
    out=[]
    for o in range(0,len(d)-3,4):
        if struct.unpack_from('<I',d,o)[0]!=v: continue
        s=B+o; ls=[(a,w(a)>>8&15) for a in range(max(B,s-1024),s,2) if w(a)>>12==0xd and (a&~3)+4+4*(w(a)&255)==s]
        if not ls: out.append(('data',s)); continue
        for a,r in ls:
            for b in range(a+2,min(a+400,s),2):
                if w(b) in (0x400b|r<<8,0x402b|r<<8):
                    out.append(('call',b)); 
                    break
                if w(b)>>12==0xd and w(b)>>8&15==r: break
    for a in range(max(B,v-4100),min(B+len(d)-2,v+4100),2):
        x=w(a)
        if x>>12 in(0xa,0xb):
            k=x&0xfff; k-=0x1000 if k&0x800 else 0
            if a+4+2*k==v: out.append(('bsr' if x>>12==0xb else 'bra',a))
    return out
if __name__=='__main__':
    for v in sys.argv[2:]:
        v=int(v,16); print('%08x'%v,' '.join('%s:%08x(in %08x)'%(k,a or 0,(func(a) or 0) if k!='data' else 0) for k,a in callers(v)))
