# dry.py RUN ... : from the server's trace (SRV): when the sound had run dry (nothing left in the sound buffer), and how the supply went on
import re,sys
for r in sys.argv[1:]:
    L=open('/tmp/re2sim/runs/%s/log'%r).read().splitlines();rows=[]
    for l in L:
        m=re.match(r'RE ([\d.]+) t(\w+) SRV',l)
        if m:
            w=[int(x,16) for x in re.findall(r'\[\w+\]=(\w+)',l)];rows.append((float(m[1]),w))
    play=[x for x in rows if (x[1][0]>>8&255)==3]
    if not play: print(r,'no play');continue
    dry=[];cur=None
    for t,w in play:
        if w[3]==0:
            if cur is None: cur=[t,t]
            cur[1]=t
        elif cur: dry.append(cur);cur=None
    if cur: dry.append(cur)
    tot=sum(b-a for a,b in dry)
    print(r,'played from %.2f to %.2f'%(play[0][0],play[-1][0]),'dry %d times, %.2f s in all'%(len(dry),tot),' '.join('%.2f:%dms'%(a,(b-a)*1000) for a,b in dry if b-a>.03))
