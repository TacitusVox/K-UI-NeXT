#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""F-1 study: for programs whose start-up writes the low reader area before the first start-up call, what the
model sees between that first write and the call: the firmware calls by vector (b8 is the flash call, bc the
disc and misc call). The model answers a firmware call without doing its work (the flash calls' buffers are
marked, not filled), so a library that fills a buffer only after a good flash header does not fill it here.
usage: order.py GAMES EMU BASE_JSONL MAXSTEPS number..."""
import json,os,subprocess,sys
def program(d):
    info=os.path.join(d,'startup-info.json')
    boot=json.load(open(info)).get('boot_file') if os.path.exists(info) else None
    p=os.path.join(d,boot or '1ST_READ.BIN')
    if not os.path.exists(p):
        ip=open(os.path.join(d,'IP.BIN'),'rb').read(0x70)
        p=os.path.join(d,ip[0x60:0x70].decode('ascii','replace').strip())
    return p
def main():
    games,emu,base,maxsteps=sys.argv[1:5]
    rows={json.loads(l)['id']:json.loads(l) for l in open(base)}
    for number in sys.argv[5:]:
        gid=[g for g in rows if g.split('-')[0]==number][0];row=rows[gid];d=os.path.join(games,gid)
        r=subprocess.run([emu,os.path.join(d,'IP.BIN'),program(d),maxsteps,row['inits'][0][0],'1'],capture_output=True,text=True,
                         env=dict(os.environ,EMU_ORDER='1'),timeout=900)
        o=json.loads(r.stderr.strip().splitlines()[-1]);hit=json.loads(r.stdout)['hits'][0]
        by={}
        for c in o['calls']: by[c['vector']]=by.get(c['vector'],0)+1
        flash=[(c['r7'],c['r4'],c['r5'],c['r6']) for c in o['calls'] if c['vector']=='b8']
        disc=[(c['r6'],c['r7']) for c in o['calls'] if c['vector']=='bc']
        print(gid[:44].ljust(44),'first low write at step',o['first_low_write']['step'],'sp',o['first_low_write']['sp'],
              '| the call at step',hit['steps'],'sp',hit['sp'])
        print('   firmware calls before the write:',o['firmware_calls_before_it'],'| from the write to the call:',
              o['firmware_calls_from_it_to_the_first_break'],'by vector',dict(sorted(by.items())))
        print('   flash calls (r7 function, r4, r5, r6):',flash[:12])
        print('   disc and misc calls (r6, r7):',disc[:12])
main()
