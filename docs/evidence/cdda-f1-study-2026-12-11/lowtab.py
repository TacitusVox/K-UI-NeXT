#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""F-1 study: the low reader area [0C004000, 0C008000) and the stage window from the model's rows.
usage: lowtab.py LOW21_JSONL LOW8_LONG_JSONL"""
import json,sys
def rng(w): return 'no write' if w[0]=='ffffffff' else '%s-%s'%(w[0],w[1])
for l in open(sys.argv[1]):
    r=json.loads(l)
    if not r.get('hits'):
        print('  %-44s not reached in %d steps'%(r['id'][:44],r['steps']));continue
    h=r['hits'][0]
    print('  %-44s first entry at step %-9d low reader area %s  stage window %s  stack floor %s'%(
        r['id'][:44],h['steps'],rng(h['reader_low_writes']),rng(h['stage_writes']),h['minsp']))
print()
for l in open(sys.argv[2]):
    r=json.loads(l)
    print('  %-44s entries to the initializer %d; low reader area after the first %s; ran %d steps (%s)'%(
        r['id'][:44],len(r['hits']),rng(r['reader_low_writes_after_first_hit']),r['steps'],r['end']))
