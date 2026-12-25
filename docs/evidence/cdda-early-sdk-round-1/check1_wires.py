#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Early SDK round 1, check 1: for each program the flag gives a family-4 record (on.json, record true, and
the same harness without the flag gives none), write the record with the "on" harness (fifth argument) into
OUT/wires, then read it with old_decode. Prints ids and the decoder's verdicts only.
usage: python3 -I check1_wires.py REPO BUNDLE OUT STAGE_END"""
import json, os, subprocess, sys, importlib.util
repo, bundle, out, end = sys.argv[1:5]
os.environ['B2_CORPUS'] = bundle
spec = importlib.util.spec_from_file_location('corpus', os.path.join(repo, 'docs/evidence/cdda-b2-study-2026-12-05/corpus.py'))
corpus = importlib.util.module_from_spec(spec); spec.loader.exec_module(corpus)
c = corpus.load()
on = json.load(open(os.path.join(out, 'on.json'))); nobit = json.load(open(os.path.join(out, 'nobit.json')))
res = {}
for k in sorted(on):
    if on[k]['gates'].get('record') and not nobit[k]['gates'].get('record'):
        prefix = os.path.join(out, 'wires', k)
        r = subprocess.run([os.path.join(out, 'bin/on'), c[k]['path'], '1ff', end, prefix],
                           capture_output=True, text=True, timeout=600, check=True)
        d = subprocess.run([os.path.join(out, 'bin/old_decode'), prefix + '.wire'], capture_output=True, text=True,
                           timeout=60, check=True)
        res[k] = json.loads(d.stdout.strip())
        print(k, d.stdout.strip())
json.dump(res, open(os.path.join(out, 'old-decode.json'), 'w'), indent=1, sort_keys=True)
