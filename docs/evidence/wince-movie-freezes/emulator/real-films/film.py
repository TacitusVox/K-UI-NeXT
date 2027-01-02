# film.py GDI NAME... : picture size, rate, count and length of Sofdec films on an extracted disc
import sys
src=open('/tmp/disc/toc.py').read().split("if __name__")[0];exec(src)
import re
v=sec(45016);a,s=struct.unpack_from('<I',v,158)[0],struct.unpack_from('<I',v,166)[0];L=list(walk(a,s))
R={1:23.976,2:24,3:25,4:29.97,5:30,6:50,7:59.94,8:60}
for p,l,z,f in L:
    if f or not p.upper().endswith('.SFD') or (len(sys.argv)>2 and not any(x.upper() in p.upper() for x in sys.argv[2:])): continue
    b=rd(l,z);v=bytearray();au=0;n=z//2048;pts=[]
    for i in range(n):
        q=b[i*2048:i*2048+2048]
        if q[:4]!=b'\0\0\1\xba': continue
        o=12
        while o+6<=2048 and q[o:o+3]==b'\0\0\1' and q[o+3]!=0xb9:
            sid=q[o+3];ln=q[o+4]<<8|q[o+5];k=o+6;e=k+ln
            if sid&0xf0==0xe0:
                while q[k]==0xff: k+=1
                if q[k]>>6==1: k+=2
                if q[k]>>4==2: k+=5
                elif q[k]>>4==3: k+=10
                else: k+=1
                v+=q[k:e]
            elif sid&0xe0==0xc0: au+=ln
            o=e
    i=v.find(b'\0\0\1\xb3');h=v[i+4:i+12];w=h[0]<<4|h[1]>>4;ht=(h[1]&15)<<8|h[2];rt=h[3]&15;br=(h[4]<<16|h[5]<<8|h[6])>>6
    pics=len(re.findall(rb'\x00\x00\x01\x00',v));r=R.get(rt,0);t=[ (v[m.start()+5]>>3)&7 for m in re.finditer(rb'\x00\x00\x01\x00',v)]
    print('%-24s %dx%d %.2f/s header %d kbit, %d pictures = %.1f s, video %.0f kbit/s, whole %.0f kbit/s, I/P/B %d/%d/%d'%(p,w,ht,r,br*400//1000,pics,pics/r,len(v)*8/1000/(pics/r),z*8/1000/(pics/r),t.count(1),t.count(2),t.count(3)))
