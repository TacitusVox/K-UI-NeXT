# pict.py : for every program the last 60 Hz picture on a US console and the last picture on a European one (from the sweeps), as shown lines and first line
import pickle,re,os,sys
R=pickle.load(open('/tmp/eu/picall.pkl','rb'))
def lines(st):
    k,fb,sc,y=st
    s=sc&0xffff
    if not s: return None
    n=480*1024/s
    return round(n)
def last(u,want=None):
    u=[x for t,x in u if x[1] and x[0][0] in '56'] if u else []
    if want: u=[x for x in u if x[0].startswith(want)]
    return u[-1] if u else None
out={}
for p,(u,e) in R.items():
    a=p.split('/');r,c,g=a[3],a[4],a[5];n=g.split('-')[0]
    if r!='r': continue
    st=last(u);out.setdefault(n,{})[c]=(st,e)
if __name__=='__main__':
    import collections
    C=collections.Counter()
    for n,d in sorted(out.items()):
        N=d.get('N',(None,None))[0];P=d.get('P',(None,None))[0]
        C[(N[0],'%x'%N[2],'y%x'%N[3]) if N else None,(P[0],'%x'%P[2],'y%x'%P[3]) if P else None]+=1
    for k,v in sorted(C.items(),key=lambda z:-z[1]): print(v,k)
