# size.py : how many bytes K-UI's present table format needs for all changes in chg.txt (one entry per distinct program)
import sys,re,glob,os,subprocess,collections;sys.path.insert(0,'/tmp/eu')
import mkcf,allchg
seen={};tot=collections.Counter()
for n,c,ch in allchg.rows():
    d=glob.glob('/tmp/eu/g/%s-*'%n)[0];k=mkcf.key(d)
    if k in seen: continue
    seen[k]=n;h=0
    for t in ch:
        if t.startswith('stub'):
            r=subprocess.run(['python3','/tmp/eu/skip6.py',t.split('=')[0],n]+t.split('=')[1:],capture_output=True,text=True).stdout.split()
            q=[x for x in r if re.fullmatch('[0-9a-f]{8}:[0-9a-f]{4}:[0-9a-f]{4}',x)]
            if not q: print(n,'no routine');continue
            h+=len(q);tot['routine halfwords']+=len(q);tot['routines']+=1
        else: h+=1;tot['halfwords']+=1
    tot['programs']+=1;tot[c+' programs']+=1;tot[c+' halfwords']+=h
    tot['bytes']+=44+20+8*h
for k,v in sorted(tot.items()): print(k,v)
