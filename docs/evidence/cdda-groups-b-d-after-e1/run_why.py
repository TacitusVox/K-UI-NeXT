#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""B/D after E1 study: run bd_exit_why on chosen programs (or a group from the gates rows) with the three hook
windows K-UI's record builder adds (submit 12, heap initializer 12, release 20 bytes), and write one JSON per id.
usage: python3 -I run_why.py REPO BUNDLE HARNESS GATES.json OUT.json (ID ...|--group B|--group D)
GATES.json: run_all.py's output for bd_gates2 built from the production sources (prod-3f.json)."""
import json, os, sys, subprocess, importlib.util, concurrent.futures as cf
repo, bundle, harness, gates_path, out_path = sys.argv[1:6]
args = sys.argv[6:]
os.environ['B2_CORPUS'] = bundle
spec = importlib.util.spec_from_file_location('corpus', os.path.join(repo, 'docs/evidence/cdda-b2-study-2026-12-05/corpus.py'))
corpus = importlib.util.module_from_spec(spec); spec.loader.exec_module(corpus)
table = corpus.load()
rows = json.load(open(gates_path))
here = os.path.dirname(os.path.abspath(__file__))
gspec = importlib.util.spec_from_file_location('groups', os.path.join(here, 'groups.py'))
groups = importlib.util.module_from_spec(gspec); gspec.loader.exec_module(groups)
if args and args[0] == '--group':
    ids = sorted(k for k in rows if groups.group(rows[k]['gates']) in args[1])
else:
    ids = args
def one(i):
    g = rows[i]['gates']; cmd = [harness, table[i]['path']]
    if g.get('driver') == 1 and g.get('submit'): cmd.append('%d:12' % g['submit'])
    if g.get('heap') == 1 and g.get('initializer'): cmd.append('%d:12' % g['initializer'])
    if g.get('heap') == 1 and g.get('release_at'): cmd.append('%d:20' % g['release_at'])
    r = subprocess.run(cmd, capture_output=True, text=True, timeout=300)
    return i, json.loads(r.stdout)
out = {}
with cf.ThreadPoolExecutor(8) as ex:
    for i, res in ex.map(one, ids): out[i] = res
json.dump(out, open(out_path, 'w'), indent=1, sort_keys=True)
print(len(out), 'programs')
