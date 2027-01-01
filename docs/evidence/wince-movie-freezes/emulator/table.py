import re,subprocess,sys
def f(r):
    t=[float(m[1]) for m in re.finditer(r'RE ([\d.]+) t\w+ PIC ',open('/tmp/re2sim/runs/%s/log'%r).read())]
    g=[b-a for a,b in zip(t,t[1:])]
    d=subprocess.run(['python3','/tmp/re2sim/dry.py',r],capture_output=True,text=True).stdout
    m=re.search(r'dry (\d+) times, ([\d.]+) s',d)
    return len(t),(len(t)-1)/(t[-1]-t[0]),max(g)*1000,m and m[2]
for r in sys.argv[1:]:
    try: n,a,b,c=f(r);print('%-4s pictures %4d rate %5.1f longest hold %6.0f ms sound dry %s s'%(r,n,a,b,c))
    except Exception as e: print(r,e)
