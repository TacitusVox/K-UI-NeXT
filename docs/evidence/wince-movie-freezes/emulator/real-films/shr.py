# shr.py RUN... : processor time by thread in each second of film, and pictures shown in that second
import sys,re,collections
for r in sys.argv[1:]:
    L=open('/tmp/re2sim/runs/%s/log'%r,errors='replace').read()
    pic=[float(m[1]) for m in re.finditer(r'RE ([\d.]+) t\w+ PIC ',L)]
    S=collections.defaultdict(dict);idle={}
    for l in open('/tmp/re2sim/runs/%s/ksim.csv'%r):
        w=l.split(',')
        if len(w)>4 and w[1]=='share': t=float(w[0])/1e6;S[t][int(w[2])]=int(w[3]);idle[t]=float(w[4])/1e6
    tot=collections.Counter();n=0
    for t in sorted(S):
        if pic and pic[0]+1<t<pic[-1]: tot.update(S[t]);n+=1
    P=sum(1 for p in pic if pic[0]+1<p<pic[-1]);N=sum(tot.values()) or 1
    print(r,'seconds',n,'pictures/s %.1f'%(P/max(n,1)),' '.join('%x:%.1f%%'%(k,100*v/N) for k,v in tot.most_common(9)))
