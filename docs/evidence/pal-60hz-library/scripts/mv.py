# mv.py NNN : every load of a 50 Hz mode number (or of a word that holds one), what register it goes to and where it goes next (call argument or a stored field)
import sys,os,glob,re;sys.path.insert(0,'/tmp/eu')
from cmp2 import *
from sh import dis
IM={0x3a,0x7a,0x72,0x76,0x2a,0x32,0x36,0x26,0x24,0x22}
LT={0x2007a,0x6007a,0x60076,0x20072,0x2003a,0x6003a,0x60072,0x7a,0x72,0x76,0x2007e,0x6007e,0x20076,0x3a}
def scan(n,ims=(0x3a,0x7a,0x72,0x76),verbose=True):
    p=P(find(n));im=p.im;out=[]
    for a in p.fs:
        T=p.T[a]
        for i,t in enumerate(T):
            x=t[2];c=im.h(x)
            if c>>12==0xe and sx(c&255,8) in ims: r=c>>8&15
            elif t[0][:2]=='dL' and t[1] in LT: r=int(t[0][2:])
            elif t[0][:2]=='dW' and t[1] in (0x7a,0x72,0x76,0x3a): r=int(t[0][2:])
            else: continue
            v=sx(c&255,8) if c>>12==0xe else t[1]
            # next use: within the following 10 instructions
            use=''
            prev=im.h(x-2) if im.has(x-2) else 0
            if r==4 and ((prev&0xf0ff)==0x400b or prev>>12==0xb): use='argument of the call at %x'%(x-2)
            else:
                for k in range(1,14):
                    y=x+2*k
                    if not im.has(y): break
                    d=im.h(y);rn=d>>8&15;rm=d>>4&15
                    if d>>12==1 and rm==r: use='stored at +%d of r%d (%x)'%((d&15)*4,rn,y);break
                    if d>>12==2 and rm==r and (d&15)<3: use='stored at @r%d (%x)'%(rn,y);break
                    if r==4 and ((d&0xf0ff)==0x400b or d>>12==0xb): use='argument of the call at %x'%y;break
                    if d>>12==3 and (rm==r or rn==r) and (d&15) in(0,2,3,6,7): use='compared';break
                    if d>>12==0xe and rn==r or d>>12==0xd and rn==r: use='overwritten';break
                    if (d&0xf0ff)==0x402b or d==0xb: 
                        use=use or 'return';break
            if use and use not in('compared','overwritten','return'): out.append((x,a,v,use))
    return p,out
if __name__=='__main__':
    for n in sys.argv[1:]:
        p,o=scan(n);print('##',n,p.f.split('/')[-2],len(o))
        for x,a,v,u in o: print('  %x (in %x) %x %s'%(x,a,v,u))
