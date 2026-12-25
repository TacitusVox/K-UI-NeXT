#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""F-2 study (docs/cdda-f2-handover-spec.md): which discs of the corpus carry a launcher or several programs.
Reads only each bundle's startup-info.json (names, sizes, sectors) and the
corpus record (docs/evidence/cd-audio-corpus-2026-11-20/games.json). No game bytes are read or written.
usage: python3 -I inventory_scan.py BUNDLE/games CORPUS_RECORD OUT.json   (OUT.json is a scratch file)"""
import json,os,sys
bundles,record,out=sys.argv[1],sys.argv[2],sys.argv[3]
games={g['id']:g for g in json.load(open(record))}
rows=[]
for gid in sorted(games):
    p=os.path.join(bundles,gid,'startup-info.json')
    if not os.path.exists(p):
        rows.append({'id':gid,'missing':True});continue
    d=json.load(open(p))
    inv=d.get('inventory',[])
    root={e['path'].upper():e for e in inv if '/' not in e['path']}
    boot=d.get('boot_filename','').upper()
    files=[e for e in inv if not (e.get('flags',0)&2)]
    def has(n): return n in root
    # Program-like names anywhere: .BIN/.ELF/.EXE of 64 KiB or more, the boot file aside.
    cand=[]
    for e in files:
        n=e['path'].upper();base=n.rsplit('/',1)[-1]
        if base==boot and '/' not in n: continue
        if base.rsplit('.',1)[-1] in('BIN','ELF','EXE','PRG') and e['bytes']>=65536:
            cand.append((n,e['bytes']))
    g=games[gid]
    rows.append({'id':gid,'title':g['title'],'product':g['product'],'region':g['region'],
        'hd_audio_tracks':g['hd_audio_tracks'],'boot':boot,'boot_bytes':root.get(boot,{}).get('bytes'),
        'ginsu_ini':has('GINSU.INI'),'ginsu_ini_bytes':root.get('GINSU.INI',{}).get('bytes'),
        'ginxfer':has('GINXFER.BIN'),'ginxfer_bytes':root.get('GINXFER.BIN',{}).get('bytes'),
        'ginreset':has('GINRESET.BIN'),'files':len(files),
        'bin_candidates':sorted(cand,key=lambda t:-t[1])[:40],'bin_candidate_count':len(cand)})
json.dump(rows,open(out,'w'),indent=1)
n=len(rows);print('discs',n,'missing',sum(1 for r in rows if r.get('missing')))
r2=[r for r in rows if not r.get('missing')]
print('GINSU.INI in root',sum(r['ginsu_ini'] for r in r2),'GINXFER.BIN in root',sum(r['ginxfer'] for r in r2),
      'GINRESET.BIN in root',sum(r['ginreset'] for r in r2))
