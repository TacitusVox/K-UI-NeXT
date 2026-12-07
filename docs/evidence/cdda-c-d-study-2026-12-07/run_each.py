#!/usr/bin/env python3
"""C/D study tool. usage: B2_CORPUS=... python3 -I run_each.py REPO BINARY TODAY_JSON GROUP OUT_JSON
Runs a one-argument harness (why_layout, dgates, why_tail, recinfo built from this folder) over every startup program
whose group today (tally.py on TODAY_JSON) is GROUP, read in place; stores its JSON answer by disc id with the title,
region, tracks and sound driver. The harnesses print flags, numbers and addresses only."""
import sys, os, json, subprocess
repo, exe, today_json, group, out = sys.argv[1:6]
here = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(repo, 'docs/evidence/cdda-b2-study-2026-12-05'))
sys.path.insert(0, here)
import corpus, tally
c = corpus.load()
rows = json.load(open(today_json))
picked = sorted(i for i, r in rows.items() if tally.today(r['gates']) == group)
res = {}
for i in picked:
    run = subprocess.run([exe, c[i]['path']], capture_output=True, text=True)
    row = json.loads(run.stdout) if run.returncode == 0 else {'unread': True}
    row.update(title=c[i]['title'], region=c[i]['region'], tracks=c[i]['tracks'], drv=c[i]['drv'], boot=c[i]['boot'])
    res[i] = row
json.dump(res, open(out, 'w'), indent=0, sort_keys=True)
print(len(res), 'programs of group', group)
