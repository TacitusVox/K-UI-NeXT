#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Rebuild the 35 distributed CD music readers from TREE's commit, compare whole files.
usage: cdda_readers.py REPO COMMIT OUT   (KOS environ sourced; four worktrees side by side)"""
import re,sys,subprocess as sp,hashlib,threading,queue,os,time
from pathlib import Path
REPO,COMMIT,OUT=Path(sys.argv[1]).resolve(),sys.argv[2],Path(sys.argv[3]).resolve();OUT.mkdir(parents=True)
git=lambda *a,cwd=REPO:sp.check_output(['git',*a],cwd=cwd,text=True).strip()
E=REPO/'docs/evidence'
table=re.findall(r'^\| `(retail-native-cdda[\w-]*\.kui)` \| `(\w{12})` \| \[[^\]]*\]\((evidence/[^)]+)\)',(REPO/'docs/distribution-maintenance.md').read_text(),re.M)
assert len(table)==35
def recipe(d,label):
    for c in (d,E/'cdda-mk-gold-build'):
        for r in sorted((c/'recipes').glob('*')) if (c/'recipes').is_dir() else ():
            if any(h[:12]==label for h in git('log','--format=%H','--',str(r)).split()):return c,r.name
    txt=(E/'cdda-run-fix/reader-builds-run-fix.txt').read_text()
    for l in txt.splitlines():
        if label in l:return E/'cdda-run-fix',l.split()[0]
    raise SystemExit('no recipe for '+label+' in '+str(d))
q=queue.Queue();rows=[];lock=threading.Lock()
for name,label,copy in table:
    blob=(REPO/'resources/distribution/apps/games'/name).read_bytes()
    v=re.search(rb'K-UI V([\w.-]+?)[ \0]',blob).group(1).decode()
    d,n=recipe((REPO/'docs'/copy).parent,label);q.put((name,label,d,n,v,blob))
def work(i):
    while True:
        try:name,label,d,n,v,blob=q.get_nowait()
        except queue.Empty:return
        t=OUT/('tree%d-%s'%(i,v))
        with lock:
            if not t.exists():
                git('worktree','add','-q','--detach',str(t),COMMIT);(t/'.deps').symlink_to(REPO/'.deps')
                h=t/'include/kui/version.h';s=h.read_text();s2,k=re.subn(r'(#define KUI_VERSION )"[^"]+"',r'\1"%s"'%v,s);assert k==1;h.write_text(s2)
        b=OUT/name[:-4];s=time.time()
        with open(OUT/(name+'.log'),'w') as log:
            r=sp.run(['bash',str(d/'build.sh'),n,str(b),label],env=dict(os.environ,REPO=str(t),PYTHONDONTWRITEBYTECODE='1'),stdout=log,stderr=sp.STDOUT,stdin=sp.DEVNULL)
        f=b/'retail-toy-test-105.kui';got=f.read_bytes() if f.exists() else b''
        with lock:
            rows.append(got==blob);print('%-9s %-32s %s %s/%s version %s sha256 %s %.0fs'%('same' if got==blob else 'DIFFERENT' if got else 'NO BUILD',name,label,d.name,n,v,hashlib.sha256(got).hexdigest()[:16],time.time()-s),flush=True)
ts=[threading.Thread(target=work,args=(i,)) for i in range(4)];[x.start() for x in ts];[x.join() for x in ts]
print(sum(rows),'of',len(rows),'identical at',git('rev-parse',COMMIT))
