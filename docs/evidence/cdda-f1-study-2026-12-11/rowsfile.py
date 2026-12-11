#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""F-1 study: the table of start-up pools for the programs that lack only
the pool. Reads the model's outputs (base and seeded), the sizing study's
evidence and the programs in place; writes ids, addresses, counts and
hashes only. usage: rowsfile.py REPO GAMES BASE_JSONL SEEDS_JSONL START_ORDER_JSONL OUT_JSON"""
import json,sys,os,hashlib
repo,G,basef,seedf,orderf,dest=sys.argv[1:7]
EV=os.path.join(repo,'docs/evidence/cdda-ef-sizing-2026-12-09/')
why=json.load(open(EV+'why.json')); e4=json.load(open(EV+'e4-calls.json'))
corpus=json.load(open(os.path.join(repo,'docs/evidence/cdda-d1-round/corpus-on.json')))
base={};seeds={}
order={json.loads(l)['id']:json.loads(l) for l in open(orderf)}
for l in open(basef):
    r=json.loads(l); base[r['id']]=r
for l in open(seedf):
    r=json.loads(l); seeds[r['id']]=r
P=0x1fffffff; LEASE=0x47000
# The study's answer per program (docs/cdda-f1-pool-table.md):
#   round-1            a K-UI row is enough; today's reader takes the record
#   needs-late-route-bind  the pool row is right, but the game sets up its SDK interrupt table after the start-up
#                      call: the stage's SCI route bind at that call refuses (F1 Racing Championship's stop)
#   needs-restart-row  the game starts its heap again in play; the reader needs a row for that first
#   needs-preclear     the game clears the reader's stage memory before its start-up call
#   needs-zero-tail    the pool begins inside the file's zero tail (K-UI's overlap refusal);
#                      -and-late-route-bind: and the interrupt table comes after the call
#   needs-zero-tail-and-top-stack  the same, and the pool ends above the top-stack rule's limit
LATE=['1284','1285']
ROUND1=['571','752','950','867','871','792']
RESTART=['1018','1019']
PRECLEAR=['470']
TWO=['1017','1173','1216','169']
TAIL=['206','207']
TAILTOP=['1399','1400','1232','1233']
def find(p): return [g for g in corpus if g.startswith(p+'-')][0]
def h8(x): return '%08x'%x
rows=[]
for kind,ids in (('needs-late-route-bind',LATE),('round-1',ROUND1),('needs-restart-row',RESTART),('needs-preclear',PRECLEAR),
                 ('needs-restart-row-two-slots',TWO),('needs-zero-tail-and-late-route-bind',TAIL),('needs-zero-tail-and-top-stack',TAILTOP)):
    for p in ids:
        gid=find(p); c=corpus[gid]; g=c['gates']; b=base[gid]; w=why.get(gid,{})
        ip=open(os.path.join(G,gid,'IP.BIN'),'rb').read(0x70); name=ip[0x60:0x70].decode().strip()
        d=open(os.path.join(G,gid,name),'rb').read(); ext=g['extent']
        hit=(b.get('hits') or [None])[0]
        row={'id':gid,'kind':kind,'product':c.get('product'),'region':c.get('region'),'title':c.get('title'),
             'tracks':c.get('tracks'),'file_bytes':len(d),'extent':ext,
             'sha256':hashlib.sha256(d[:ext]).hexdigest(),
             'driver_family':g.get('driver_family'),'heap_family':g.get('heap_family')}
        if hit:
            r4=int(hit['r4'],16); r5=int(hit['r5'],16); pr=int(hit['pr'],16); sp=int(hit['sp'],16)
            row.update({'initializer':hit['at'],'begin':hit['r4'],'pool_bytes':hit['r5'],'return_pr':hit['pr'],
                        'call':h8(pr-4),'sp':hit['sp'],'pool_end':h8((r4+r5)&0xffffffff),
                        'marked':[hit['m4'],hit['m5'],hit['mpr'],hit['msp']],'steps':hit['steps']})
            bp=r4&P
            row['kui_refusals']={
                'aligned':not(bp%32 or r5%32 or r5<64),
                'over_program':bp<0x0c010000+ext,
                'quarter_fails':r5//4<LEASE+32,
                'meets_stage':bp<0x0cf00000 and bp+LEASE+64>0x0ce00000}
            s=sp&P
            row['stack']='ip-window' if 0x0c008100<=s<=0x0c00f400 else ('top-window' if 0x0cff0100<=s<=0x0d000000 else 'outside')
            row['pool_end_at_or_below_0cff0000']=((r4+r5)&P)<=0x0cff0000 or ((r4+r5)&0xffffffff)==0
        # K-UI's own listed sites for the slot
        if w.get('sites'):
            row['slot']=h8(w['slot']); sites=[]
            for s in w['sites']:
                e={'load':h8(s['load']),'reg':s['reg'],'jsr':h8(s['jsr']) if s.get('jsr') else None}
                if s.get('expr')==1: e['kui_expression']={'begin':h8(s['first']),'bytes':h8(s['bytes'])}
                elif 'fail_op' in s: e['kui_expression_stops_at_opcode']='%04x'%s['fail_op']
                sites.append(e)
            row['sites']=sites
            if hit:
                m=[s for s in w['sites'] if s.get('jsr') and s['jsr']+4==pr]
                row['model_pr_is_site']=bool(m)
                if m: row['load']=h8(m[0]['load'])
        if kind=='needs-restart-row-two-slots' and gid in e4:
            calls=[]
            for cc in e4[gid]['calls']:
                calls.append({'slot':h8(cc['slot']),'load':h8(cc['load']),'call':h8(cc['call']),
                              'begin':h8(cc['begin']),'bytes':h8(cc['bytes'])})
            row['calls']=calls
            if hit:
                m=[cc for cc in e4[gid]['calls'] if cc['call']+4==pr]
                row['model_pr_is_site']=bool(m)
                if m:
                    row['load']=h8(m[0]['load']); row['slot']=h8(m[0]['slot'])
                    row['model_equals_kui']=(m[0]['begin']==r4 and m[0]['bytes']==r5)
                    row['other_slot']=[h8(cc['slot']) for cc in e4[gid]['calls'] if cc is not m[0]][0]
        o=order.get(gid,{})
        if o.get('reached'):
            row['start_order']={'route_at_call':o['route'],'table_set_up_before_call':o['table_writes_before_call']>0,
                                'table_written_again_after_call':o['table_writes_after_call']>0 and o['table_writes_before_call']>0}
            late=o['route']!=1 or not o['table_writes_before_call']
            assert late==('late-route-bind' in kind),(gid,kind,o)
        sd=seeds.get(gid)
        if sd:
            want=hit and '|'.join(map(str,(hit['r4'],hit['r5'],hit['pr'],hit['sp'],hit['m4'],hit['m5'])))
            row['seeds']={'reached':sum(len(v) for v in sd['seen'].values()),'of':6,
                          'distinct_results':len(sd['seen']),
                          'all_equal_base':bool(want) and list(sd['seen'])==[want],
                          'missed':[m[0] for m in sd['miss']]}
        rows.append(row)
json.dump(rows,open(dest,'w'),indent=1)
for r in rows:
    k=r.get('kui_refusals',{})
    print('%-36s %-21s tr %2s fam d%s h%s ext %7d slot %s load %s call %s begin %s bytes %s sp %s %s site=%s seeds %s/%s d%s ref[%s]'%(
        r['id'][:36],r['kind'][:21],r['tracks'],r['driver_family'],r['heap_family'],r['extent'],r.get('slot'),r.get('load'),r.get('call'),
        r.get('begin'),r.get('pool_bytes'),r.get('sp'),r.get('stack'),r.get('model_pr_is_site'),
        r.get('seeds',{}).get('reached'),r.get('seeds',{}).get('of'),r.get('seeds',{}).get('distinct_results'),
        ','.join(x for x in k if (k[x] if x!='aligned' else not k[x])))+' route %s table-first %s'%(
        r.get('start_order',{}).get('route_at_call'),r.get('start_order',{}).get('table_set_up_before_call')))
