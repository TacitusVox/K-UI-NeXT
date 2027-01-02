#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Show that config/wince-readers.json has the options of the readers before it, by their bytes.
usage: compare_older.py OUT REV   (from the repository root, environ.sh sourced)
The 51 CD music readers of 28 December 2026 (96caf34c4214, wince-slow-window-2), from today's source with that build ID: without the two
later switches, and the two European ones with that day's 16 and 2. And the Quartz reader 27923cdf4ae7 with 16 and 2."""
import json,sys,zipfile,hashlib
from pathlib import Path
sys.path.insert(0,'tools')
import build_wince_set as s
out=Path(sys.argv[1]).resolve();out.mkdir();rev=s.git('rev-parse',sys.argv[2])
inv=json.load(open('docs/evidence/wince-slow-window-2/package-INVENTORY.json'))
want={c['card_path'].split('/')[-1]:c['sha256'] for c in inv['changed']+inv['new_on_the_card'] if 'ce-cdda' in c['path']}
later=('KUI_CE_CDDA_QUARTZ=1','KUI_CE_CDDA_COMPACT=1','KUI_CE_SCREEN_WAIT=1','KUI_CE_REPORT_TICK=1')
old=lambda m:[x.replace('WINDOW=2','WINDOW=16').replace('ADAPT=3','ADAPT=2') for x in m]
rows=s.table(s.git('show',rev+':config/wince-readers.json'))
boot=dict(rows['ce-boot.kui'],make=old(rows['ce-boot.kui']['make']))
rows={n:dict(rows[n],make=[x for x in rows[n]['make'] if x not in later]) for n in want}
for c in inv['new_on_the_card']:
    n=c['card_path'].split('/')[-1];rows[n]['make']=old(rows[n]['make'])
got,bad=s.run(out,rev,rows,'96caf34c4214',4)
same=[n for n in want if n in got and got[n]['sha256']==want[n]]
(out/'quartz').mkdir();q,_=s.run(out/'quartz',rev,{'ce-boot.kui':boot},'27923cdf4ae7',1)
quartz=q['ce-boot.kui']['sha256'].startswith('f4df4239d16d')
for n in sorted(want):print('same     ' if n in same else 'DIFFERENT',n,want[n][:16])
print('same     ' if quartz else 'DIFFERENT','ce-boot.kui of 27923cdf4ae7')
print(len(same),'of',len(want),'CD music readers are the files of 96caf34c4214')
sys.exit(len(same)!=len(want) or not quartz)
