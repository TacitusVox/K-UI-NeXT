# rate.py RUN... : new pictures in each 300 television frames (telemetry.csv)
import sys
for r in sys.argv[1:]:
    L=[x.split(',') for x in open('/tmp/re2sim/runs/%s/telemetry.csv'%r).read().split('\n')[1:] if x.count(',')>5]
    d={int(x[0]):int(x[1]) for x in L};k=sorted(d);o=[]
    for a in range(0,k[-1],300):
        if a+300 in d: o.append('%d:%d'%(a+300,d[a+300]-d.get(a,0)))
    print(r,' '.join(o))
