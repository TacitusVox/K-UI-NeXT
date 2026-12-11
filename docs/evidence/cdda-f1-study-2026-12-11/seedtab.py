#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""F-1 study: one line per program from seedw.py's rows (the eight candidates, then the controls).
usage: seedtab.py SEEDW_JSONL"""
import json,sys
def rng(ws):
    s=sorted({'no write' if w[0]=='ffffffff' else '%s-%s'%(w[0],w[1]) for w in ws})
    return ' / '.join(s)
for l in open(sys.argv[1]):
    r=json.loads(l);ss=list(r['seeds'].values());ok=[s for s in ss if s['reached']]
    print('  %-44s reached %d of %d; pool, caller and stack equal the %s: %s; stage window: %s; low reader area: %s'%(
        r['id'][:44],len(ok),len(ss),'base run (control)' if r.get('control') else 'row',all(s['equals_row'] for s in ok),
        rng([s['stage_writes'] for s in ok]),rng([s['reader_low_writes'] for s in ok])))
