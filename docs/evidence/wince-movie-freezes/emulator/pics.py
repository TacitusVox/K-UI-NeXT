# pics.py RUN ... : gaps between pictures shown, per run
import sys,re
for r in sys.argv[1:]:
    t=[float(m[1]) for m in re.finditer(r'RE ([\d.]+) t\w+ PIC ',open('/tmp/re2sim/runs/%s/log'%r).read())]
    if len(t)<2: print(r,"pictures",len(t));continue
    g=[round((b-a)*1000) for a,b in zip(t,t[1:])]
    print(r,'pictures',len(t),'from %.3f to %.3f'%(t[0],t[-1]),'rate %.1f'%((len(t)-1)/(t[-1]-t[0])),'gaps>60ms',sum(x>60 for x in g),'>100',sum(x>100 for x in g),'>200',sum(x>200 for x in g),'max',max(g))
    print('   ',' '.join('%.2f:%d'%(a,x) for a,x in zip(t,g) if x>75))
