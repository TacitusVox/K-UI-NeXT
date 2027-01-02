# SPDX-License-Identifier: GPL-3.0-only
exec(open(__import__('os').environ['KUI_ANALYSIS']+'/cmp.py').read().split("if __name__")[0])
import sys
old,new=load('meas-in'),load('meas2')
def runs(r):
    """streams of consecutive reads (movie files): begin, end, sectors"""
    out=[]
    for q in r['requests']:
        if not q['ended']: continue
        if out and 0<=q['lba']-out[-1]['next']<=64 and out[-1]['last']-q['before']<1.5:
            o=out[-1]; o['next']=q['lba']+q['sectors'];o['last']=q['before'];o['sec']+=q['sectors'];o['q'].append(q)
        else: out.append(dict(lba=q['lba'],next=q['lba']+q['sectors'],first=q['before'],last=q['before'],sec=q['sectors'],q=[q]))
    return [o for o in out if o['sec']>400]
W=1.57
def window(r,p,a,b):
    s=[x for x in r['samples'] if b<=x['before']<=a]; n=len(s) or 1
    c=Counter('(loop)' if loop(x['pc']) else p.name(x['pc'],x['asid']) for x in s)
    dur=a-b
    q=[x for x in r['requests'] if b<=x['before']<=a and x['ended']]
    return dict(pic='%.1f'%(sum(x['picture'] for x in s)/dur),idle='%.0f'%min(100,100*W*sum(x['pc'] in US for x in s)/n),open='%.0f'%(100*sum(x['open'] for x in s)/n),
      irq='%.1f'%(sum(x['irq_ms'] for x in q)/dur/10),call='%.1f'%(sum(x['call_ms'] for x in q)/dur/10),lost='%.0f'%(sum(x['count'] for x in r['losses'] if b<=x['before']<=a)/dur),
      top=[(k,round(100*v/n)) for k,v in c.most_common(6)])
for tag,g in(('old',old),('new',new)):
    for t,r,p in g[:-1]:
        print('==',tag,t)
        for o in runs(r):
            d=o['first']-o['last']
            print('  lba %d-%d %4d sectors in %.2fs = %.0f KiB/s, reads %d gap med %.0f ms'%(o['lba'],o['next'],o['sec'],d,o['sec']*2/d if d else 0,len(o['q']),sorted([a['before']-b['before']-a['ms']/1000 for a,b in zip(o['q'],o['q'][1:])])[len(o['q'])//2-1]*1000 if len(o['q'])>2 else 0))
            if d>2: print('      ',window(r,p,o['first'],o['last']))
