import sys,json,hashlib,subprocess as sp;from pathlib import Path
R=Path('/home/user/K-UI-NeXT');sys.path[:0]=[str(R/'tools')]
import build_wince_set as b
rows=b.table((R/'config/wince-readers.json').read_text());rev=sp.check_output(['git','rev-parse','HEAD'],cwd=R,text=True).strip()
out=Path(sys.argv[1]);out.mkdir(exist_ok=True)
for f in ('ce-cdda-c162b4f15c5e.kui','ce-cdda-395a1a009ac8.kui','ce-cdda-0974f36c0dfe.kui','ce-cdda-28ed98cbb3b9.kui'):
    tree=Path('/root/w/rd/tree')
    sp.run(['rm','-rf',str(tree)]);sp.run(['git','worktree','prune'],cwd=R);sp.run(['git','worktree','add','-q','--detach',str(tree),rev],cwd=R,check=True);(tree/'.deps').symlink_to(R/'.deps')
    row=dict(rows[f]);row['make']=row['make']+['KUI_CE_TV60=1']
    d=b.build(tree,row,rev[:12],out/(f+'.log'));(out/f).write_bytes(d);print(f,row['game'],len(d),hashlib.sha256(d).hexdigest())
