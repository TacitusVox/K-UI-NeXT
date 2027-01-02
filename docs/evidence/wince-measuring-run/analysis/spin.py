# SPDX-License-Identifier: GPL-3.0-only
exec(open(__import__('os').environ['KUI_ANALYSIS']+'/cmp.py').read().split("if __name__")[0])
new=load('meas-in')
for t,r,p in [g for g in new if 'SNO' in g[0]]:
    lo,hi=(521020,526300) if 'SNO' in t else (533848,541034)
    q=[x for x in r['requests'] if x['ended'] and lo<=x['lba']<hi]; a,b=q[0]['before'],q[-1]['before']
    s=[x for x in r['samples'] if b<=x['before']<=a and x['pc']<0x80000000]
    c=Counter(x['pc'] for x in s); l=Counter(x['pc']>>8 for x in s)
    print(t,len(s),'user samples; top single addresses',[('%#x'%k,round(100*v/len(s),1)) for k,v in c.most_common(8)],'\n  top 256-byte pages',[('%#x'%(k<<8),round(100*v/len(s),1)) for k,v in l.most_common(14)])
    # spacing of new pictures in screen refreshes
    pc=sorted((x['before'] for x in r['samples'] if x['picture'] and b<=x['before']<=a),reverse=True)
    print('  spacing in refreshes',sorted(Counter(round((x-y)*60) for x,y in zip(pc,pc[1:])).items()))
