import os,sys,subprocess,json,importlib.util
sys.path.insert(0,os.path.join(os.path.dirname(os.path.abspath(__file__)),'..','cdda-b2-study-2026-12-05'))
import corpus
c=corpus.load(); R=sys.argv[1]; diff=[]; n=0
out=open(R+'/reach.txt','w')
for i,g in sorted(c.items()):
    if not os.path.exists(g['path']): out.write(f'{i} missing\n'); continue
    a=subprocess.run([R+'/r2_base',g['path']],capture_output=True,text=True).stdout
    b=subprocess.run([R+'/r2_new',g['path']],capture_output=True,text=True).stdout
    n+=1; same=a==b
    out.write(f'{i} {"same" if same else "DIFF"}\n')
    if not same: diff.append((i,a.strip(),b.strip()))
print('programs',n,'differ',len(diff))
for i,a,b in diff: print(i); print(' before',a); print(' after ',b)
