# Code Veronica: the numbers to put back, per disc
import subprocess,re,sys
skip=('8c131d26',)
ref206={'8c11e3d0':('e032','e03c'),'8c11e42a':('e032','e03c'),'8c11e648':('e032','e03c'),'8c11e6a2':('e032','e03c'),'8c123df6':('e219','e21e')}
for n in ('205','206','208','210','212'):
    o=subprocess.run(['python3','/tmp/eu/putback.py',n,'J_027'],capture_output=True,text=True).stdout
    E=[];bad=[]
    for l in o.splitlines():
        m=re.match(r'(\S+) in (\S+): (\S+)<-(\S+) 5/6 (.*)',l)
        if not m: continue
        a,f,v,w,r=m.groups()
        if re.match(r'^(4|5|6|7|8|16|20|24)$',v) and not (v=='5' and re.search(r':e005:e006',r)): continue
        if a in skip: continue
        if 'NO EDIT' in r: bad.append(l);continue
        E+=re.findall(r'8c[0-9a-f]{6}:[0-9a-f]{4}:[0-9a-f]{4}',r)
    if n=='206': X=list(ref206)
    else:
        s=subprocess.run(['python3','/tmp/eu/same.py','206',n,*ref206],capture_output=True,text=True).stdout
        X=[];seen=set()
        for l in s.splitlines():
            m=re.match(r'(\S+) (\S+) -> (.*)',l)
            c=[x for x in re.findall(r'(8c[0-9a-f]+)\((\w+), (\d+) alike',m[3]) if x[1]==m[2]]
            # equal twins: take in address order
            c=[x for x in c if int(x[2])>=60];c.sort()
            k=[x[0] for x in c if x[0] not in seen][:1]
            if k: seen.add(k[0]);X.append(k[0])
    for a,(u,v) in zip(X,ref206.values()): E.append('%s:%s:%s'%(a,u,v))
    E=sorted(set(E))
    print(n,len(E),' '.join(E)); 
    for b in bad: print('   ?',b)
