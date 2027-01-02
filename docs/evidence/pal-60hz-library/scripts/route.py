# route.py : which K-UI reader starts each European program (boot program of the disc), with K-UI's own launch checks built for this machine (tools/library_compat_table.py of the given K-UI tree).
# dual = the combined New reader ; new = the stand-alone New reader ; none = neither recognizes it (Background loading Off).  Writes /tmp/eu/route.json
import sys,glob,hashlib,json
from pathlib import Path
T=sys.argv[1] if len(sys.argv)>1 else '/root/w/kn'
sys.path[:0]=[T+'/tools','/tmp/eu']
import library_compat_table as L
from native_runtime_layout import BACKGROUND_COMPACT
import native_library_sweep as sweep
from mkcf import progfile
import table
work=Path('/tmp/eu/route_work');work.mkdir(exist_ok=True)
files={};of={}
for r in table.ROWS:
    for n in r[1].split():
        g=sorted(glob.glob('/tmp/eu/g/%s-*'%n))
        p=progfile(g[0]) if g else None
        if not p: continue
        k=hashlib.sha256(open(p,'rb').read()).hexdigest();files.setdefault(k,Path(p));of[n]=k
rep=L.audit([(k[:16],p) for k,p in files.items()],L.STAGE_BEGIN,0x8cebe748,selected_layout=BACKGROUND_COMPACT)
by={x['slug']:x for x in rep['results']}
fam={k:v.get('sdk_sci_family')==1 for k,v in sweep.sci_families(files,work).items()}
ar=L.arena_plans(files,work)
out={}
for n,k in of.items():
    g=by[k[:16]];a,b,c=L.routes(g,fam[k],ar[k]);out[n]=('dual' if a!='refused' else 'new' if b!='refused' else 'none',c,files[k].stat().st_size)
json.dump(out,open('/tmp/eu/route.json','w'))
import collections
print(len(files),collections.Counter(v[0] for v in out.values()))
