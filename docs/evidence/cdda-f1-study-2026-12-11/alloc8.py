#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""F-1 study: what each given row's program asks of its pool in the model's reach after the start-up call:
entries to the allocator's allocate (K-UI's own heap scan names the entry), the sizes' sum, the largest
request, and whether they fit beside the CD music reader's lease (0x47000 and 64 bytes of headers).
Sizes and counts only. The model has no drive and no interrupts, so this is start-up only.
usage: alloc8.py GAMES EMU HEAP_ENTRIES ROWS_JSON MAXSTEPS number..."""
import sys,os,json,subprocess
G,EMU,HE,rowsfile,maxsteps=sys.argv[1:6]
rows={r['id'].split('-')[0]:r for r in json.load(open(rowsfile))}
LEASE=0x47000+64
for p in sys.argv[6:]:
    r=rows[p]; gid=r['id']
    ip=os.path.join(G,gid,'IP.BIN'); name=open(ip,'rb').read(0x70)[0x60:0x70].decode().strip()
    prog=os.path.join(G,gid,name)
    h=json.loads(subprocess.run([HE,prog],capture_output=True,text=True).stdout)
    env=dict(os.environ,EMU_ALLOC='%s,%s'%(h['allocate'],h['release']))
    out=subprocess.run([EMU,ip,prog,maxsteps,r['initializer'],'0'],capture_output=True,text=True,env=env)
    a=json.loads(out.stderr.strip().splitlines()[-1])
    pool=int(r['pool_bytes'],16)
    print('  %-44s pool %8d | allocate entries %5d, release entries %5d | sizes\' sum %9d (%4.1f%% of the pool) | largest %8d (%4.1f%%) | '
          'sum and lease fit: %s | ran %d steps (%s)'%(gid[:44],pool,a['allocate_entries'],a['release_entries'],a['sizes_sum'],
          100.0*a['sizes_sum']/pool,a['largest'],100.0*a['largest']/pool,a['sizes_sum']+LEASE<=pool,a['steps'],a['end']))
