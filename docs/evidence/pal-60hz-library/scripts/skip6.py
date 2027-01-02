# skip6.py NNN : find the library's vertical-blank call and write the halfword changes that leave out one blank in six
import sys,glob,struct;sys.path.insert(0,'/tmp/eu')
from mkcf import progfile
B=0x8c010000
def load(n):
    d=(glob.glob('/tmp/eu/g/%s-*'%n) or glob.glob('/tmp/eu/j/%s*'%n))[0];b=open(progfile(d),'rb').read()
    return d,b,struct.unpack('<%dH'%(len(b)//2),b[:len(b)//2*2])
def w(b,a): return struct.unpack_from('<I',b,a-B)[0]
def find(b,H):
    """places where code reads the normal interrupt status and tests bit 3 (vertical blank in) before a call"""
    out=[]
    for i in range(len(H)-14):
        h=H[i]
        if h>>12==0xd:
            pc=B+2*i;l=(pc&~3)+4+4*(h&255)
            if l-B+4<=len(b) and w(b,l)==0xa05f6900:
                out.append((pc,h>>8&15))
    return out
def s12(h): d=h&0xfff; return d-4096 if d&2048 else d
def sites(b,H):
    r=[]
    for pc,rn in find(b,H):
        i=(pc-B)//2
        # status register read: mov.l @rn,rm
        for k in range(i+1,min(i+8,len(H))):
            h=H[k]
            if h&0xf00f==0x6002 and (h>>4&15)==rn:
                rm=h>>8&15;r.append((pc,rn,rm,B+2*k));break
    return r
def enc12(op,pc,t):
    d=(t-(pc+4))//2
    assert -2048<=d<2048,(hex(pc),hex(t));return op<<12|(d&0xfff)
def stub(n,every=6):
    """changes [(addr,old,new)] for the handler form: read status, test bit 3, bt +, bsr V, nop"""
    d,b,H=load(n);res=[]
    for pc,rn,rm,k in sites(b,H):
        i=(k-B)//2
        for j in range(i+1,i+8):
            if H[j]>>12==0xb and H[j+1]==9 and H[j-1]>>8==0x89:          # bsr V; nop after bt
                call=B+2*j;V=call+4+2*s12(H[j]);out=B+2*(j-1)+4+2*(H[j-1]&255)
                # register that holds 8 at the test: tst Rx,Ry
                t=H[j-2];a_,b_=t>>8&15,t>>4&15
                r8=a_ if a_!=rm else b_
                # make sure it is loaded with 8 just before
                ok=any(H[q]==(0xe008|r8<<8) for q in range(i,j))
                if not ok:
                    # status copy is the other operand
                    r8=b_ if r8==a_ else a_;ok=any(H[q]==(0xe008|r8<<8) for q in range(i,j))
                if not ok: continue
                res.append((call,V,out,rn,r8))
    if len(res)!=1: raise SystemExit('%s: %d places'%(n,len(res)))
    call,V,out,rn,r8=res[0]
    c=(call-B)//2;best=None
    for s in range(max(0,c-1900),min(len(H)-14,c+1900)):
        a=B+2*s
        if a&3: continue
        dead=s>=2 and (H[s-2]>>12==0xa or H[s-2]==0x000b or H[s-2]&0xf0ff in(0x402b,0x0023))
        if all(H[s+q]==0x0900 for q in range(14)) or dead and all(H[s+q]==9 for q in range(14)):
            if best is None or abs(s-c)<abs(best-c): best=s
    if best is None: raise SystemExit('%s: no padding near %x'%(n,call))
    S=B+2*best;cnt=S+24;go=S+18
    code=[0xc700|(cnt-((S&~3)+4))//4, 0x6102, 0x4110, 0x8f00|((go-(S+6+4))//2), 0x2012, 0xe100|every, 0x2012, enc12(0xa,S+14,out), 0x2002|rn<<8|r8<<4, enc12(0xa,go,V), 9, 9, every, 0]
    ch=[(call,H[c],enc12(0xb,call,S))]+[(S+2*q,H[best+q],x) for q,x in enumerate(code) if H[best+q]!=x]
    return ch,(call,V,out,rn,r8,S)
def pad(H,c,n,span=1900):
    best=None
    for s in range(max(2,c-span),min(len(H)-n,c+span)):
        if (B+2*s)&3: continue
        dead=H[s-2]>>12==0xa or H[s-2]==0x000b or H[s-2]&0xf0ff in(0x402b,0x0023)
        z=dead and all(H[s+q]==0 for q in range(n))
        if all(H[s+q]==0x0900 for q in range(n)) or z or dead and all(H[s+q]==9 for q in range(n)):
            if best is None or abs(s-c)<abs(best-c): best=s
    return best
def stubh(n,V,every=6,lits=None):
    '''the library keeps its vertical-blank function as an address: every place in the program that holds it gets the address of a counting stub'''
    d,b,H=load(n);p=struct.pack('<I',V);L=[]
    k=b.find(p)
    while k>=0:
        if k%4==0: L.append(B+k)
        k=b.find(p,k+1)
    if lits: L=lits
    best=pad(H,(V-B)//2,12)
    if best is None: raise SystemExit('no padding near %x'%V)
    S=B+2*best;cnt=S+20;go=S+16
    code=[0xc700|(cnt-((S&~3)+4))//4,0x6102,0x4110,0x8f00|((go-(S+6+4))//2),0x2012,0xe100|every,0x000b,0x2012,enc12(0xa,go,V),9,every,0]
    ch=[]
    for l in L:
        ch+=[(l,w(b,l)&0xffff,S&0xffff)]+([(l+2,w(b,l)>>16,S>>16)] if w(b,l)>>16!=S>>16 else [])
    ch+=[(S+2*q,H[best+q],x) for q,x in enumerate(code) if H[best+q]!=x]
    return ch,(V,S,L)
def txt(ch): return ' '.join('%x:%04x:%04x'%c for c in ch)
if __name__=='__main__':
    a=sys.argv[1:]
    if a[0]=='stub':
        for n in a[1:]:
            ch,info=stub(n);print(txt(ch));print('# %s call %x V %x after %x r%d r%d stub %x'%((n,)+info),file=sys.stderr)
    elif a[0]=='stubh':
        ch,info=stubh(a[1],int(a[2],16));print(txt(ch));print('# V %x stub %x held at'%info[:2],' '.join('%x'%x for x in info[2]),file=sys.stderr)
    else:
        for n in a:
            d,b,H=load(n);print('##',n,d.split('/')[-1])
            for pc,rn,rm,k in sites(b,H):
                i=(k-B)//2
                print('  %x a05f6900 in r%d, status in r%d at %x :'%(pc,rn,rm,k),' '.join('%04x'%x for x in H[i:i+18]))
