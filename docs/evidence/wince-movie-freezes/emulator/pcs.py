# pcs.py RUN from to : where the processor was, by function of the program (or the library's address)
import sys,collections,bisect
exec(open('/tmp/fn.py').read().split("if __name__")[0])
r,a,b=sys.argv[1],float(sys.argv[2]),float(sys.argv[3]);c=collections.Counter()
for l in open('/tmp/re2sim/runs/%s/pcs.csv'%r):
    t,p,n=l.split(',');t=float(t)/1e6;p=int(p,16)
    if a<=t<=b:
        if 0x11000<=p<0x143000: k='%x'%pd[bisect.bisect_right(pd,p)-1]
        else: k='@%x'%(p&~0xff)
        c[k]+=int(n)
s=sum(c.values());print('samples',s);print(' '.join('%s:%.1f%%'%(k,100*v/s) for k,v in c.most_common(45)))
