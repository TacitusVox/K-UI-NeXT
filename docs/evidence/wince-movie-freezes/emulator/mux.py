# mux.py SRC.SFD VIDEO.m1v FPSNUM FPSDEN W H OUT.SFD [LIMIT bytes] : a Sofdec film with SRC's sound and another picture stream
import sys,struct
src,vid,num,den,W,H,out=sys.argv[1:8];num,den,W,H=int(num),int(den),int(W),int(H);lim=int(sys.argv[8]) if len(sys.argv)>8 else 1<<40
d=open(src,'rb').read();v=open(vid,'rb').read()
def ts(b): return ((b[0]>>1&7)<<30)|b[1]<<22|(b[2]>>1)<<15|b[3]<<7|b[4]>>1
def put(t,tag): return bytes([tag<<4|(t>>30&7)<<1|1,t>>22&255,(t>>15&127)<<1|1,t>>7&255,(t&127)<<1|1])
# sound packs, as they are
au=[]
for i in range(3,len(d)//2048):
    s=d[i*2048:i*2048+2048]
    if s[:4]==b'\0\0\1\xba' and s[12:16]==b'\0\0\1\xc0':
        k=18
        while s[k]==0xff: k+=1
        if s[k]>>6==1: k+=2
        au.append((ts(s[k:k+5]) if s[k]>>4 in(2,3) else None,s[12:]))
# pictures: start of each access unit (sequence or group header before it belongs to it), temporal reference, type
pos=[];i=0;start=None
while True:
    i=v.find(b'\0\0\1',i)
    if i<0 or i+6>len(v): break
    c=v[i+3]
    if c in(0xb3,0xb8) and start is None: start=i
    if c==0xb8: gop=True
    if c==0:
        tr=v[i+4]<<2|v[i+5]>>6;ty=v[i+5]>>3&7;pos.append((i if start is None else start,tr,ty,c==0 and 'gop' in globals() and gop));gop=False;start=None
    i+=3
# display number: base of the group + temporal reference
num0=0;disp=[];base=0;cnt=0
for p,tr,ty,g in pos:
    if g: base=cnt
    disp.append(base+tr);cnt+=1
tick=lambda n: n*90000*den//num
n=len(pos);dur=tick(n)
aus=[x[0] for x in pos]
packs=[];P=2018
mux=(len(v)/P*2048+sum(1 for a in au if (a[0] or 0)<dur)*2048)/(dur/90000)*1.005
step=2048*90000/mux;rate=int(mux/50)+1
def pack(t,body): return b'\0\0\1\xba'+put(int(t),2)+bytes([0x80|rate>>15,rate>>7&255,(rate&127)<<1|1])+body
h=bytearray(d[:3*2048])
q=h.find(b'.M1V',2*2048)
assert q>0
w=q-8+24
assert h[w]==0xe0,h[w:w+8].hex()
print('header',h[w:w+8].hex(),end=' -> ')
h[w+4]=W//16;h[w+6]=H;h[w+7]={(30000,1001):4,(25,1):3,(24,1):2,(24000,1001):1,(30,1):5}[(num,den)]
print(h[w:w+8].hex())
o=[bytes(h[0:2048]),bytes(h[2048:4096]),bytes(h[4096:6144])];t=3*step
import bisect
vp=0;ai=0;lastpts=0
while vp<len(v):
    if len(o)*2048>=lim: break
    # the sound pack that is due first
    if ai<len(au) and (au[ai][0] if au[ai][0] is not None else lastpts)<=t+1500:
        lastpts=au[ai][0] if au[ai][0] is not None else lastpts
        o.append(pack(t,au[ai][1]));ai+=1;t+=step;continue
    chunk=v[vp:vp+P]
    a=bisect.bisect_left(aus,vp);e=bisect.bisect_left(aus,vp+P)
    if a<e:
        dts=tick(a);pts=tick(disp[a]+1)
        hd=b'\x60\x2e'+(put(pts,3)+put(dts,1) if pts!=dts else b'') if pts!=dts else b'\xff'*5+b'\x60\x2e'+put(pts,2)
    else: hd=b'\xff'*9+b'\x60\x2e\x0f'
    assert len(hd)==12
    body=b'\0\0\1\xe0'
    if len(chunk)<P: chunk=chunk+b'\0'*(P-len(chunk))
    o.append(pack(t,body+struct.pack('>H',12+P)+hd+chunk));vp+=P;t+=step
if len(o)*2048<lim: o.append(b'\0\0\1\xb9'+b'\xff'*2044)
open(out,'wb').write(b''.join(o))
print(out,len(o)*2048,'bytes',n,'pictures',dur/90000,'s','%.2f Mbit/s'%(mux*8/1e6),'sound packs',ai,'last video lead',(t-tick(bisect.bisect_left(aus,vp)))/90)
