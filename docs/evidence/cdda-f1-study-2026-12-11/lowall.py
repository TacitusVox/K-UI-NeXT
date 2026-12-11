#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""F-1 study: every program whose start-up writes the low reader area [0C004000, 0C008000) before the first
entry to the allocator's initializer, from the model's base rows. usage: lowall.py BASE_JSONL"""
import json,sys
n=reached=0
for l in open(sys.argv[1]):
    r=json.loads(l)
    if not r.get('hits'): continue
    reached+=1;h=r['hits'][0];w=h['reader_low_writes']
    if w[0]=='ffffffff': continue
    n+=1
    print('  %-44s low reader area %s-%s  stack at the call %s  stack floor %s'%(r['id'][:44],w[0],w[1],h['sp'],h['minsp']))
print('  programs that write it: %d of the %d the model took to the call'%(n,reached))
