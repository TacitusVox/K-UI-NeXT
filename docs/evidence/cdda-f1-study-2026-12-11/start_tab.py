#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""F-1 study: start_order.py's rows as a table, joined with K-UI's launch check (the corpus run with the
prototype's rows asked). usage: start_tab.py START_ORDER_JSONL CORPUS_ROWS_ON_JSON ROWS_JSON"""
import sys,json,collections
order=[json.loads(l) for l in open(sys.argv[1])]
corpus=json.load(open(sys.argv[2])); rows=json.load(open(sys.argv[3]))
def admits(gid):
    g=corpus[gid]['gates']; return bool(g.get('record')) and not (g.get('overlap') or g.get('small') or g.get('meets_stage'))
reached=[r for r in order if r['reached']]
adm=[r for r in order if admits(r['id'])]
print('programs %d; the model reached the start-up call in %d; K-UI admits (a record and no pool refusal, rows asked) %d, of them reached %d'%(
    len(order),len(reached),len(adm),sum(1 for r in adm if r['reached'])))
print('VBR at the call: %s'%dict(collections.Counter(r['vbr'] for r in reached)))
c=collections.Counter((r['table_writes_before_call']>0,r['route'],admits(r['id'])) for r in reached)
print('table set up before the call | route result at the call | K-UI admits | programs')
for k in sorted(c,reverse=True): print('   %-5s | %2d | %-5s | %d'%(k[0],k[1],k[2],c[k]))
print('programs whose table is not set up before the call (every one has route -1):')
for r in reached:
    if not r['table_writes_before_call']:
        print('   %-50s call at step %9d, table first written at step %9d; K-UI admits %s'%(r['id'][:50],r['call_at_step'],r['table_first_write_after_step'],admits(r['id'])))
print('admitted by K-UI with a route result other than 1:')
for r in reached:
    if admits(r['id']) and r['route']!=1: print('   %s  route %d'%(r['id'],r['route']))
again=[r for r in reached if r['table_writes_before_call'] and (r['table_writes_after_call'] or r['eri_writes_after_call'])]
print('set up before the call and written again within the steps after it (the model waits for hardware early): %d'%len(again))
for r in again: print('   %s table %d eri %d'%(r['id'],r['table_writes_after_call'],r['eri_writes_after_call']))
print('console results of 9 December with the CD music reader (round 3), against this check:')
by={r['id'].split('-')[0]:r for r in order}
for n,what in (('651','played'),('432','played'),('765','played'),('1077','played'),('422','played'),('1079','played'),('1195','played'),
               ('629','played'),('425','stopped at the route bind, phase 0xA detail 7')):
    r=by[n]; print('   %-50s console: %-46s model: route %2d, table before the call %s'%(r['id'][:50],what,r['route'],r['table_writes_before_call']>0))
print('the 21 rows:')
for w in rows:
    r=by[w['id'].split('-')[0]]
    print('   %-46s %-36s route %2d  table before the call %-5s (table step %9d, call step %9d)'%(w['id'][:46],w['kind'],r['route'],
        r['table_writes_before_call']>0,r['table_first_write_step'] or r['table_first_write_after_step'],r['call_at_step']))
