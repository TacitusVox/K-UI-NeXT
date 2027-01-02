import sys,struct,collections
p=sys.argv[1];d=open(p,'rb').read();n=len(d)//2048
c=collections.Counter();first=[]
def ts(b): return ((b[0]>>1&7)<<30)|b[1]<<22|(b[2]>>1)<<15|b[3]<<7|b[4]>>1
last={}
for i in range(n):
    s=d[i*2048:i*2048+2048]
    if s[:4]!=b'\0\0\1\xba': 
        c['nopack']+=1
        if len(first)<30: first.append((i,'raw',s[:24].hex()));
        continue
    scr=ts(s[4:9]);mux=(s[9]&127)<<15|s[10]<<7|s[11]>>1
    q=12;L=[]
    while q+6<=2048 and s[q:q+3]==b'\0\0\1':
        sid=s[q+3]
        if sid==0xb9: L.append('end');break
        ln=s[q+4]<<8|s[q+5]
        x='%02x:%d'%(sid,ln)
        if sid&0xf0 in(0xc0,0xe0) :
            k=q+6
            while s[k]==0xff: k+=1
            if s[k]>>6==1: x+=' std%02x%02x'%(s[k],s[k+1]);k+=2
            if s[k]>>4==2: x+=' pts%d'%ts(s[k:k+5]);last[sid]=ts(s[k:k+5])
            elif s[k]>>4==3: x+=' pts%d dts%d'%(ts(s[k:k+5]),ts(s[k+5:k+10]));last[sid]=ts(s[k:k+5])
            else: x+=' %02x'%s[k]
        L.append(x);c['%02x'%sid]+=1;q+=6+ln
    if len(first)<int(sys.argv[2]) or i>=n-3: first.append((i,'scr%d mux%d'%(scr,mux),L,'rest%d'%(2048-q)))
print(p,len(d),n,dict(c),{hex(k):round(v/90000,2) for k,v in last.items()})
for x in first: print(x)
