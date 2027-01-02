# SPDX-License-Identifier: GPL-3.0-only
exec(open(__import__('os').environ['KUI_ANALYSIS']+'/cmp.py').read().split("if __name__")[0])
old,new=load('meas-in'),load('meas2')
for name,ranges in(('SNO',[(518550,519878),(519871,521019),(521020,523000),(523000,526300),(521020,526300)]),('MAX',[(533848,536037),(536037,538164),(538164,539599),(539599,541034)])):
  for lo,hi in ranges:
    for tag,g in(('old',old),('new',new)):
        for t,r,p in g:
            if name not in t: continue
            q=[x for x in r['requests'] if x['ended'] and lo<=x['lba']<hi]
            if len(q)<10: continue
            a,b=q[0]['before'],q[-1]['before']; pc=[x['before'] for x in r['samples'] if x['picture'] and b<=x['before']<=a]
            print(name,lo,hi,tag,'%.3f s'%(a-b),'reads',len(q),'pictures',len(pc),'%.2f/s'%(len(pc)/(a-b)),'sectors',sum(x['sectors'] for x in q),'reader %.1f%%'%(sum(x['irq_ms']+x['call_ms'] for x in q)/(a-b)/10),'loss/s %.0f'%(sum(x['overruns'] for x in q)/(a-b)))
