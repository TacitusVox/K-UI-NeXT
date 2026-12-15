#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Host-only dry run of real pre-extent lookup using stored game metadata.
Run: python3 -I check_names.py /path/to/K-UI-NeXT
Only missing/truncated records are tested. This cannot test game bytes,
successful replay, discovery, routing outcomes or any Dreamcast timing.
"""
from pathlib import Path
import hashlib
import json
import subprocess
import sys
import tempfile

here = Path(__file__).resolve().parent
repo = Path(sys.argv[1]).resolve()
ev = repo / 'docs/evidence'
ks = ev / 'kui-launch-prep-speed'
cd = ev / 'cdda-s5-cached-route-bind/retail-native-cdda-713ffc33dbcf.kui'
cart = ev / 'cdda-early-sdk-cart-lease/retail-native-cdda-cart-be05b52800ec.kui'
games = {g['id']: (g['program_bytes'],g['program_sha256']) for g in
         json.loads((ev / 'cd-audio-corpus-2026-11-20/games.json').read_text())}
assert len(games)==426
for reader in (cd,cart):
    subprocess.run([sys.executable,'-I',repo/'tools/runtime_package.py','verify',reader],check=True)
def archived(tag):
    path=ks/'outputs'/('426-'+tag+'-index-k2.jsonl')
    rows={r['id']:r for r in map(json.loads,path.read_text().splitlines())}
    assert rows.keys()==games.keys()
    assert all(r['bytes']==games[i][0] for i,r in rows.items())
    return rows
prototype = {r['id']: r for r in map(json.loads, (ev/'cdda-s3-zero-tail-store-spec/outputs/two-s23.jsonl').read_text().splitlines())}
baseline = archived('cd')
vmubase = archived('vmu')
tails={i for i,r in baseline.items() if 'reviewed zero tail' in str(r['first']['lines'])}
assert {int(i.split('-')[0]) for i in tails} == {1232,1233,1399,1400,206,207}
assert all(not baseline[i]['card_files'] and not baseline[i]['repeat']['hit'] for i in tails)
assert {i for i,(n,_) in games.items() if n in {games[k][0] for k in tails}}==tails

def compile_probe(w, switch):
    target=w/'lookup_fixture.c'
    subprocess.run([sys.executable,'-I',ev/'cdda-s3-zero-tail-store-spec/make_fixture.py',
                    repo/'tests/test_games_native_cache.c',target],check=True)
    fixture=target.read_text()
    anchor='#include "../src/apps/games_native_cache.inc"'
    assert fixture.count(anchor)==1
    # Supply just the known program digest. The fixture's fail_extent
    # terminates the attempt after name lookup and before SDK discovery.
    fixture=fixture.replace(anchor,'''static uint8_t lookup_digest[32];
#define kui_game_image_read(...) KUI_GAME_OK
#define kui_sha256_prefix_hash(m,b,n,h) memcpy((h),lookup_digest,32)
'''+anchor+'''
#undef kui_game_image_read
#undef kui_sha256_prefix_hash''')
    target.write_text(fixture)
    recipe=(ks/'kspeed_route.sh').read_text()
    def value(name):
        return next(s.split('"')[1] for s in recipe.splitlines() if s.startswith(name+'="')).split()
    defs=[i for i in value('DEF') if i.startswith('-D')]
    assert '-DKUI_NATIVE_ZERO_TAIL_MARKS=1' in defs
    exe=w/('lookup-'+str(switch))
    subprocess.run(['cc','-std=c11','-O1','-ffunction-sections','-fdata-sections','-Wl,--gc-sections','-fno-pie','-no-pie','-Wl,--wrap=kui_sha256_update',
                    *defs,'-DKUI_NATIVE_SCAN_INDEX=1','-DKUI_NATIVE_GMCACHE_LIST=1',
                    '-DKUI_NATIVE_ZERO_TAIL_STORE='+str(switch),'-Iinclude','-I'+str(w),'-Itests',
                    here/'probe.c',*value('SRC'),'src/core/native_scan_index.c','src/core/hash.c','src/core/data.c',
                    '-o',exe],cwd=repo,check=True)
    return exe

def run(exe, route, data=games, preload=None):
    source=''.join('%d %s %s\n'%(n,d,preload[i] if preload else '-') for i,(n,d) in data.items())
    r=subprocess.run([exe,cart if route=='cart' else cd,route],input=source,capture_output=True,text=True)
    if r.returncode: raise RuntimeError(r.stderr)
    lines=r.stdout.splitlines()
    assert len(lines)==len(data)
    out={}
    for i,line in zip(data,lines):
        word,skipped,stats,*names=line.split()
        assert bool(int(word)&(1<<26)) == (route!='cart')
        assert int(skipped)+int(stats)==len(names)
        out[i]=(names,int(skipped),int(stats))
    return out

def check_archived(actual,ref):
    for i,(names,skipped,stats) in actual.items():
        a=ref[i]['first']
        digest=hashlib.sha256(b''.join(n.encode()+b'\0' for n in names)).hexdigest()[:16]
        assert (len(names),skipped,digest)==(a['asked'],a['gmcache_skipped'],a['asked_digest']),i
        if ref[i]['card_files']:
            path='0:/KUI/GMCACHE/'+ref[i]['file_1'].split()[0]
            assert path in names and ref[i]['repeat']['hit'],i

def key(name):
    return name.rsplit('/',1)[1].split('.')[0]

with tempfile.TemporaryDirectory() as tmp:
    off,on=(compile_probe(Path(tmp),i) for i in (0,1))
    for route in ('fixture','vmu','reader','cart'):
        a,b=run(off,route),run(on,route)
        if route in ('fixture','vmu'):
            ref=baseline if route=='fixture' else vmubase
            check_archived(a,ref)
            print(route,'archived first-launch lookup counts and order digests match 426; stored paths covered:',
                  sum(r['card_files'] for r in ref.values()))
        changed={i for i in games if a[i]!=b[i]}
        assert changed==(tails if route in ('fixture','reader') else set()),route
        print(route,'on/off: %d unchanged, %d changed'%(len(games)-len(changed),len(changed)))
        if not changed: continue
        # The prototype used the same synthetic module identity and
        # flags. It digested just the first 16 names out of 17.
        if route=='fixture':
            for i in changed:
                names=b[i][0]
                p=prototype[i]
                assert key(names[0]).startswith(p['first']['stored_key'])
                for field,count in (('first',16),('repeat',1)):
                    data=b''.join(x.encode()+b'\0' for x in names[:count])
                    assert hashlib.sha256(data).hexdigest()[:16]==p[field]['asked_digest']
            print('  all six prototype stored key prefixes and archived request digests match')
        old={n for names,_,_ in a.values() for n in names}
        new=set()
        for i in changed:
            names,skipped,stats=b[i]
            assert names[5:]==a[i][0] and len(names)==skipped==17 and stats==0
            new.update(names[:5])
        assert len(new)==30 and new.isdisjoint(old)
        print('  30 distinct extra lookup names before the original 12, all skipped by K2 on empty card; no old-name collision')
        focus={i:games[i] for i in sorted(changed)}
        other={i:(n,hashlib.sha256(bytes.fromhex(d)).hexdigest()) for i,(n,d) in focus.items()}
        different=run(on,route,other)
        assert all(len(names)==17 and new.isdisjoint(names) for names,_,_ in different.values())
        for mutation in (False,True):
            # Matching short record or different full key sharing the K2 bucket.
            present={i:key(b[i][0][0]) for i in focus}
            if mutation:
                present={i:k[:-1]+('%x'%(int(k[-1],16)^1)) for i,k in present.items()}
            with_file=run(on,route,focus,present)
            rollback=run(off,route,focus,present)
            for i in focus:
                assert with_file[i][0]==b[i][0] and with_file[i][2]>=1
                assert rollback[i][0]==a[i][0] and all(key(n)!=present[i] for n in rollback[i][0])
        print('  all six: changed digest at same length, short record, 15-bit bucket collision and switch-off lookup passed')
print('PASS lookup only. Metadata SHA-256 injected. Stopped before extent scan, discovery and replay.')
