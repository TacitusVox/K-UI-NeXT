# routes.py : for every title that needs a change: the K-UI reader that starts it today (CD music reader where K-UI lists the disc, else the New reader that route.py found)
import sys,json,collections;sys.path[:0]=['/tmp/eu','/tmp']
import x4
R=json.load(open('/tmp/eu/route.json'))
def read(n):
    on,tk,lg,d=x4.R.get(n,(False,None,None,None))
    a=R.get(n,('?',None,0))
    if a[2]>12<<20: return 'big' # K-UI starts programs up to 12 MiB
    if d: return 'cd:'+d
    if on: return 'cd:everyday'
    return a[0]
if __name__=='__main__':
    C=collections.defaultdict(list)
    for n,r,i,mv,rate,N,P in x4.rows:
        if r[0] in 'ARFUQ' or n in('137','258','257','263'):
            C[(r[0],read(n))].append(n+' '+r[2][:22])
    for k in sorted(C): print(k,len(C[k]),'; '.join(C[k]))
