#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""F-1 study: what the installed reader's stage does at the game's start-up heap call, on the start-up
model's memory, for the given programs:
  the lease transaction (lease_at_return.c): the model runs to the return of the game's first start-up heap
  call, then makes the three calls into the game's own allocator that the stage makes, and reports the range
  of the model's writes into the stage's window [0CE00000, 0CFF0000) from the program's start to the end of
  those calls (the stage runs there while it makes them);
  the live comparisons before the stage patches (proto/stage_replay.c with STAGE_REPLAY_LIVE), where REC holds
  K-UI's record for the program (the prototype's rows and the control 951).
Then two controls of these tools on the first row: the pool size 32 bytes short must fail the fresh-heap
check, and one changed byte in the allocator's code must fail the live comparison.
The dumps hold the program: SCRATCH only, removed.
usage: lease_tab.py GAMES EMU LEASE_AT_RETURN STAGE_REPLAY REC BASE_JSONL SCRATCH number..."""
import sys,os,json,subprocess
G,EMU,LR,SR,REC,basefile,scratch=sys.argv[1:8]
base={}
for l in open(basefile):
    b=json.loads(l); base[b['id'].split('-')[0]]=b
LEASE=['bottom_fresh','owner_stack','preallocate','bottom_code_valid','bottom_placeholder','bottom_allocated',
       'lease_valid_with_release','release_size_right','bottom_code_valid_after','bottom_ready','lease_valid']
LIVE=['heap_code','release_head','exit_entries','submit_head','completion_slot']
def run(cmd,env=None):
    return subprocess.run(cmd,capture_output=True,text=True,env=dict(os.environ,**(env or {})))
def live(n,prog,dump,sp):
    w=os.path.join(REC,n+'.wire')
    if not os.path.exists(w): return None
    o=run([SR,prog,w,os.path.join(REC,n+'.digest'),'8ced3728',sp],{'STAGE_REPLAY_LIVE':dump}).stdout
    return json.loads(o.strip().splitlines()[-1]).get('live')
first=None
print('program | pool | allocate calls (model steps) | stage-window writes to the end of the calls | lease | the 11 lease checks | the 5 live comparisons')
for n in sys.argv[8:]:
    b=base[n]; h=b['hits'][0]; gid=b['id']
    ip=os.path.join(G,gid,'IP.BIN'); name=open(ip,'rb').read(0x70)[0x60:0x70].decode().strip()
    prog=os.path.join(G,gid,name); dump=os.path.join(scratch,'lease.bin')
    args=[EMU,ip,prog,str(h['steps']+100000000),h['pr']]   # break: the call's return address
    run(args+['1'],{'EMU_DUMP':dump})
    a=json.loads(run([LR,prog,dump,h['r4'],h['r5'],h['sp']]).stdout); lv=live(n,prog,dump,h['sp']); steps=None; sw='not run'
    if first is None and lv is not None:
        first=n
        short=json.loads(run([LR,prog,dump,h['r4'],'%08x'%(int(h['r5'],16)-32),h['sp']]).stdout)
        d=bytearray(open(dump,'rb').read()); d[(int(h['at'],16)&0x1fffffff)-0x0c000000+4]^=1
        open(dump+'.c','wb').write(d); changed=live(n,prog,dump+'.c',h['sp']); os.remove(dump+'.c')
    if a['bottom_fresh'] and a['preallocate'] and a['bottom_code_valid']:
        chain='%s,%s;%s,%s;%s,@1'%(a['allocate'],a['placeholder_bytes'],a['allocate'],a['lease_bytes'],a['release'])
        e=run(args,{'EMU_DUMP':dump,'EMU_CALL':chain})
        c=[json.loads(l) for l in e.stderr.splitlines() if l.startswith('{"call"')]
        if len(c)==3:
            steps=[x['call_steps'] for x in c]
            w=json.loads(e.stdout)['hits'][-1]['stage_writes']; sw='none' if w==['ffffffff','00000000'] else '-'.join(w)
            a=json.loads(run([LR,prog,dump,h['r4'],h['r5'],h['sp'],dump+'.1',c[0]['r0'],dump+'.2',c[1]['r0'],dump+'.3']).stdout)
    for f in (dump,dump+'.1',dump+'.2',dump+'.3'):
        if os.path.exists(f): os.remove(f)
    ok=[k for k in LEASE if a.get(k)]
    print('%-46s | %s+%s | %s | %s | %s-%s | %d of 11%s | %s'%(gid[:46],h['r4'],h['r5'],steps,sw,a.get('lease_begin'),a.get('lease_end'),len(ok),
        '' if len(ok)==11 else ' (not: '+','.join(k for k in LEASE if not a.get(k))+')',
        'no record in REC' if lv is None else '%d of 5%s'%(sum(1 for k in LIVE if lv[k]),'' if all(lv[k] for k in LIVE) else ' (not: '+','.join(k for k in LIVE if not lv[k])+')')))
print('control of the tools, on %s: pool size 32 bytes short -> bottom_fresh %s; one changed byte in the allocator\'s code -> heap_code %s'%(
    first,short['bottom_fresh'],changed['heap_code']))
