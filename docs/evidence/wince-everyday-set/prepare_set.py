#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""K-UI's own launch preparation (build/test-wince-packaged-prepare) with every reader of config/wince-readers.json.
usage: prepare_set.py SET KERNELS   (from the repository root; KERNELS: a folder of 0WINCEOS.BIN files named by their SHA-256, private)
A kernel that is not there is replaced by the test's stand-in."""
import json,re,subprocess as sp,sys,glob,os
from concurrent.futures import ThreadPoolExecutor as P
SET,K=sys.argv[1:];F=json.load(open('config/wince-readers.json'))['files']
have={os.path.basename(f)[:12]:f for f in glob.glob(K+'/*')}
fam={'armada':'a7628c78090f','bam4':'2a8d24738bb5','worms':'39b80e305947','wwp':'189719d8d376'}
opt={'armada':['--armada'],'bam4':['--bam4'],'worms':[],'wwp':['--wwp']};kopt={'armada':'--armada-kernel','bam4':'--bam4-kernel','worms':'--worms-kernel','wwp':'--kernel'}
def one(r):
    g=r.get('group')
    if not g:return None
    t=open('include/kui/wince_cdda_%s_kernels.h'%g).read();a=[]
    if r.get('kernel'):
        b=t[t.index('== KUI_WINCE_CDDA_%s_KERNEL_%s\n'%(g.upper(),r['kernel'])):]
        sha=''.join(re.findall(r'0x(\w\w)\b',b[b.index('SHA256_BYTES'):])[:32]);size=re.search(r'KERNEL_BYTES (\d+)',b)[1]
        if r['kernel'].startswith('NIGHTMARE'):a+=['--tracks','90' if 'PAL' in r['kernel'] else '89']
        a+=[kopt[g],sha,size]
    else:sha=fam[g];a+=opt[g]
    real=have.get(sha[:12])
    p=sp.run(['build/test-wince-packaged-prepare',*a,real or '-',SET+'/'+r['file']],env=dict(os.environ,ASAN_OPTIONS='detect_leaks=0'),capture_output=True,text=True)
    return p.returncode==0,r['file'],r['game'],'real kernel' if real else 'stand-in',(p.stdout.strip().splitlines() or [''])[-1] if not p.returncode else p.stderr[-300:]
with P(3) as p:x=[q for q in p.map(one,F) if q]
for q in x:print('PASS' if q[0] else 'FAIL',*q[1:],sep='  ')
print(sum(q[0] for q in x),'of',len(x),'prepared;',sum(q[3]=='real kernel' for q in x),'with the game\'s own kernel')
