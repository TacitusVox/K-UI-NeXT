# cvtab.py [-w] : Code Veronica's table of clear times (kept in steps, 50 a second): 6 rows of 15 limits. Gives the halfword edits that make them steps of 60 a second (x 6/5), checks them against the Japanese program, and with -w adds them to chg.txt
import struct,sys,re;sys.path.insert(0,'/tmp/eu')
from fltset import prog
j=open(prog('J_027'),'rb').read();JO=0x8c13af90-0x8c010000-4;J=struct.unpack_from('<96i',j,JO)
def edits(k):
    e=open(prog(k),'rb').read();p=struct.pack('<7i',18500,18500,19000,19000,19500,19500,20000);i=e.find(p)
    assert i>=0 and e.find(p,i+1)<0
    o=i-17*4;E=struct.unpack_from('<96i',e,o);r=[];same=0
    for q,(v,w) in enumerate(zip(E,J)):
        assert (v==0)==(w==0) and v%5==0,(k,q,v,w)
        n=v*6//5;same+=n==w
        for h in (0,2):
            x=(v>>(8*h))&0xffff;y=(n>>(8*h))&0xffff
            if x!=y: r.append('%x:%04x:%04x'%(0x8c010000+o+4*q+h,x,y))
    return 0x8c010000+o,same,E,r
if __name__=='__main__':
    D={}
    for k in ('205','206','208','210','212'):
        o,same,E,r=edits(k);D[k]=r;print(k,'table at %x, %d of 96 words then equal the Japanese ones, %d halfwords'%(o,same,len(r)),r[:3])
    print('last row, seconds: Europe',[E[80+x]//50 for x in range(1,16)],'Japan',[J[80+x]//60 for x in range(1,16)])
    print('first row, minutes: Europe',[round(E[x]/3000,1) for x in range(1,16)])
    if '-w' in sys.argv:
        t=open('/tmp/eu/chg.txt').read().split('\n')
        for n,l in enumerate(t):
            k=l[:3]
            if k in D and k!='205' and '| num |' in l:
                have=set(l.split('|')[2].split());add=[x for x in D[k] if x not in have];t[n]=l.rstrip()+' '+' '.join(add);print(k,'added',len(add))
        open('/tmp/eu/chg.txt','w').write('\n'.join(t))
