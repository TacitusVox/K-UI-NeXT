# match.py SRC.EXE DST.EXE va... : where the same code (displacements masked) is in the other program
import struct,sys
def secs(p):
    d=open(p,'rb').read();pe=struct.unpack_from('<I',d,0x3c)[0];n=struct.unpack_from('<H',d,pe+6)[0];o=struct.unpack_from('<H',d,pe+20)[0];b=struct.unpack_from('<I',d,pe+24+28)[0]
    s=[]
    for i in range(n):
        v,a,r,w=struct.unpack_from('<IIII',d,pe+24+o+40*i+8);s.append((a+b,min(v,r) if v else r,w))
    return d,s
def norm(c):
    t=c>>12
    if t in (0xd,0x9): return c&0xff00
    if t in (0xa,0xb): return t<<12
    if t==8 and (c>>8&15) in (9,11,13,15): return c&0xff00
    if c>>8==0xc7: return 0xc700
    return c
A,sa=secs(sys.argv[1]);B,sb=secs(sys.argv[2])
def code(d,s,va,n):
    for v,l,w in s:
        if v<=va<v+l: return [norm(x) for x in struct.unpack_from('<%dH'%n,d,w+va-v)]
tv,tl,tw=sb[0];T=[norm(x) for x in struct.unpack_from('<%dH'%(tl//2),B,tw)]
pos={}
for i,x in enumerate(T): pos.setdefault(x,[]).append(i)
for a in sys.argv[3:]:
    a=int(a,16);best=None
    for n in (40,28,20,14,10,8):
        c=code(A,sa,a,n)
        if not c: break
        rare=min(range(n),key=lambda k:len(pos.get(c[k],[])) )
        hits=[i-rare for i in pos.get(c[rare],[]) if i>=rare and T[i-rare:i-rare+n]==c]
        if hits: best=(n,[hex(tv+2*h) for h in hits[:6]],len(hits));break
    print(hex(a),best)
