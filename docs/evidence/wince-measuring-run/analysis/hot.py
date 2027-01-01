# SPDX-License-Identifier: GPL-3.0-only
exec(open(__import__('os').environ['KUI_ANALYSIS']+'/cmp.py').read().split("if __name__")[0])
old,new=load('meas-in'),load('meas2')
def show(tag,r,p,a,b):
    s=[x for x in r['samples'] if b<=x['before']<=a]
    O=[x for x in s if x['open']];C=[x for x in s if not x['open']]
    ho,hc=Counter(x['pc']&~31 for x in O),Counter(x['pc']&~31 for x in C)
    print('==',tag,'open',len(O),'closed',len(C),'pictures/s open %.1f closed %.1f'%(sum(x['picture'] for x in O)/len(O)*190.7,sum(x['picture'] for x in C)/len(C)*190.7))
    for nm,l in(('open',O),('closed',C)): print('  ',nm,[(k,round(100*v/len(l),1)) for k,v in Counter('(loop)' if loop(x['pc']) else p.name(x['pc'],x['asid']) for x in l).most_common(7)])
    print('   distinct 32-byte lines for half the time: open',next(i for i in range(1,9999) if sum(v for _,v in ho.most_common(i))>=len(O)/2),'closed',next(i for i in range(1,9999) if sum(v for _,v in hc.most_common(i))>=len(C)/2))
    d=sorted(ho,key=lambda k:-(ho[k]/len(O)-hc[k]/len(C)))[:12]
    print('   more while reading:',[('%#x'%k,p.name(k,0),'%.1f/%.1f'%(100*ho[k]/len(O),100*hc[k]/len(C))) for k in d])
for tag,g in(('old',old),('new',new)):
    for t,r,p in g:
        if 'SNO' in t:
            q=[x for x in r['requests'] if 521020<=x['lba']<526300]
        elif 'MAX' in t: q=[x for x in r['requests'] if 533848<=x['lba']<541034]
        else: continue
        show(tag+' '+t,r,p,q[0]['before'],q[-1]['before'])
