import sys
for r in sys.argv[1:]:
    L=[l.split(',') for l in open('/tmp/re2sim/runs/%s/ksim.csv'%r) if ',done,' in l]
    a=L[-1];b,s,l,sl=map(int,a[4:8]);print('%-4s reads %d blocks %d losses %d: a loss per %.1f blocks; fast %.2f%% slow %.2f%%; stolen %.2f s'%(r,len(L),b,l,b/l,100*(l-sl)/(b-s+l-sl),100*sl/(s+sl),float(a[8])/1e6))
