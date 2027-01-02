# stagegrow.py : a reader with the list has a start-up stage that is some 13 KB longer. K-UI's placement model over every program at hand, with the stage's end as it is and moved up:
# which programs change their answer? (combined New reader: 8CEBE748 in the repository's library table, 8CEC49E8 in the build of 6 December; everyday CD music reader: 8CED8948 by its last record)
import sys,glob,hashlib,json,os,collections,concurrent.futures as cf
from pathlib import Path
T='/root/w/kn';sys.path[:0]=[T+'/tools','/tmp/eu']
import library_compat_table as L
from native_runtime_layout import BACKGROUND_COMPACT
from mkcf import progfile
ENDS=dict(new_table=0x8cebe748,new_table_list=0x8cebe748+0x3800,new_6dec=0x8cec49e8,new_6dec_list=0x8cec49e8+0x3800,cd=0x8ced8948,cd_list=0x8ced8948+0x3800)
files={};name={}
for d in sorted(glob.glob('/tmp/eu/g/*'))+sorted(glob.glob('/tmp/eu/j/*')):
    if not os.path.isdir(d): continue
    p=progfile(d)
    if not p or os.path.getsize(p)>12<<20: continue
    k=hashlib.sha256(open(p,'rb').read()).hexdigest()[:16];files.setdefault(k,Path(p));name.setdefault(k,os.path.basename(d))
J=list(files.items());N=4
def job(a):
    e,i=a;r=L.audit(J[i::N],L.STAGE_BEGIN,ENDS[e],selected_layout=BACKGROUND_COMPACT)
    return e,{x['slug']:x['first_refusal'] for x in r['results']}
if __name__=='__main__':
    sys.stderr=open(os.devnull,'w');R=collections.defaultdict(dict)
    with cf.ProcessPoolExecutor(4) as ex:
        for e,r in ex.map(job,[(e,i) for e in ENDS for i in range(N)]): R[e].update(r)
    json.dump(R,open('/tmp/eu/stagegrow.json','w'))
    print(len(J),'programs')
    for e in ENDS: print(e,hex(ENDS[e]),dict(collections.Counter(str(v) for v in R[e].values()).most_common(5)))
    for a,b in (('new_table','new_table_list'),('new_6dec','new_6dec_list'),('new_table','new_6dec_list'),('cd','cd_list')):
        d=[(name[k],R[a][k],R[b][k]) for k in files if R[a][k]!=R[b][k]];print(a,'->',b,len(d),'programs change',d[:12])
