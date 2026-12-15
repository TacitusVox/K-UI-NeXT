# SPDX-License-Identifier: GPL-3.0-only
"""S3 spec 7.5, 7.6. Adapt compare_s3.py for the two combined builds with K2."""
from pathlib import Path
from collections import Counter
import json, hashlib, sys
if not __debug__: raise SystemExit('Assertions must be enabled')
ev=Path(sys.argv[1]).resolve()/'docs/evidence'
def load(path,count=426):
    rows=list(map(json.loads,path.read_text().splitlines()))
    result={r['id']:r for r in rows}
    assert len(rows)==len(result)==count
    return result
def drop(d,*keys):
    return {k:v for k,v in d.items() if k not in keys}
reference=load(ev/'kui-launch-prep-speed/outputs/426-cd-index-k2.jsonl')
tails={i for i,r in reference.items() if 'reviewed zero tail' in str(r['first']['lines'])}
assert {int(i.split('-')[0]) for i in tails}=={206,207,1232,1233,1399,1400}
for path in [Path('.'), Path('real')]:
    print('Complete 713ffc33dbcf reader payload' if path.name else 'K2 fixture with 713ffc33dbcf capabilities')
    def get(x):
        return load(path/'results'/(x+'.jsonl'))
    b,n,old,again=[get(x) for x in ['base-two','s3-two','base-reload','s3-reload']]
    assert b.keys()==n.keys()==old.keys()==again.keys()==reference.keys()
    if not path.name:
        assert b==reference
        print('PASS baseline 426/426 identical to archived 426-cd-index-k2.jsonl')
    # Only the real module permits the heap tail in program 833.
    extra=1 if path.name else 0
    changed={i for i in b if b[i]['first']['result']!=reference[i]['first']['result']}
    assert changed==({'833-T36805D-61-THE-NOMAD-SOUL'} if extra else set())
    if changed: print('Reader fixture difference for 833, identical on both commits')
    keys=set()
    for i in sorted(b):
        assert b[i]['bytes']==n[i]['bytes']==reference[i]['bytes']
        for tag in ('first','repeat'):
            for x in (b,n):
                for k in ('record','lines','result','named'):
                    if i not in changed: assert x[i][tag].get(k)==reference[i][tag].get(k),(i,k)
                    else: assert x[i][tag]['result']=='READY'
        for x,y in [(b,old),(n,again)]:
            assert y[i]['preloaded']==n[i]['card_files']
            for tag in ('first','repeat'):
                assert drop(x[i]['repeat'],'asked_preload')==drop(y[i][tag],'asked_preload'),(i,tag)
                assert y[i][tag]['asked_preload']==x[i]['repeat']['hit']
            assert drop(y[i],'first','repeat','preloaded')==drop(n[i],'first','repeat','preloaded')
        for tree,rows in [('base',b),('s3',n)]:
            files=list((path/tree/'card'/i).glob('*.nvr'))
            assert len(files)==rows[i]['card_files']==int(rows[i]['repeat']['hit'])
            if files:
                f=files[0]
                assert f.name==rows[i]['file_1'].split()[0]
                assert len(f.read_bytes())==1088
                assert f.stem.startswith(rows[i]['first']['stored_key'])
                if tree=='base':
                    assert f.read_bytes()==(path/'s3/card'/i/f.name).read_bytes()
        if i not in tails:
            assert b[i]==n[i],i
            continue
        a,f,r=b[i]['first'],n[i]['first'],n[i]['repeat']
        assert a['asked']==a['gmcache_skipped']==12 and f['asked']==f['gmcache_skipped']==17
        assert drop(a,'asked','asked_digest','gmcache_skipped')==drop(f,'asked','asked_digest','gmcache_skipped','stored_key')
        assert not f['hit'] and f['builds']==1 and not b[i]['card_files'] and not b[i]['repeat']['hit']
        assert f['result']==r['result']=='READY' and r['hit'] and r['builds']==0 and r['asked']==1 and r['card_read_bytes']==1088
        assert r['card_opens']==r['card_stats']==1 and r['gmcache_skipped']==0 and 'stored_key' not in r
        assert r['record']==f['record'] and r['named']==f['named']<n[i]['bytes'] and r['lines']==f['lines']
        assert not old[i]['first']['asked_preload'] and old[i]['first']['builds']==1
        name=n[i]['file_1'].split()[0]
        assert hashlib.sha256(('0:/KUI/GMCACHE/'+name+'\x00').encode()).hexdigest()[:16]==r['asked_digest']
        keys.add(name)
        print('%s  stored %s  hit %s  builds %d  scan %d -> %d'%(i,f['stored_key'],r['hit'],r['builds'],f['scan_entries'],r['scan_entries']))
    assert len(keys)==6
    assert sum(x['card_files'] for x in b.values())==187+extra and sum(x['card_files'] for x in n.values())==193+extra
    print('PASS 420/420 other originals unchanged in every field on both launches, including',187+extra,'identical stored files')
    print('PASS 6/6 new distinct records and hits, same seeded record, named length and Native reader lines')
    print('PASS 426/426 rollback, prior repeat result on both launches with S3 card, zero tail names requested')
    print('PASS 426/426 S3 reload, S3 repeat result on both launches with S3 card')
    print('First-launch results',dict(sorted(Counter(r['first']['result'] for r in n.values()).items())))
    print()
trace=load(Path('real/s3/trace.jsonl'),6)
assert trace.keys()==tails
assert all(r==again[i] for i,r in trace.items())
assert Path('real/s3/trace.txt').read_text().count('startup_p2 at vmu_native_discovery.c:354')==4
print('PASS instrumented S5 trace for all six matches uninstrumented reload. Only both Vigilante pairs build an index.')
