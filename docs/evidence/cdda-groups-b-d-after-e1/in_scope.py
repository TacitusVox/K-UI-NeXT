#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""B/D after E1 study: the study's 40 programs, their group with production K-UI and with every study rule on,
and the input inventory (the library's product, version, CD tracks and the program's full SHA-256, hashed here).
usage: python3 -I in_scope.py BUNDLE PROD.json STUDY.json OUT_DIR   (writes in-scope.tsv and inventory.tsv)"""
import json, os, sys, hashlib, importlib.util
bundle, prod_path, study_path, out = sys.argv[1:5]
here = os.path.dirname(os.path.abspath(__file__))
spec = importlib.util.spec_from_file_location('groups', os.path.join(here, 'groups.py'))
groups = importlib.util.module_from_spec(spec); spec.loader.exec_module(groups)
SCOPE = [  # (number, why it is in the study)
 *[(n, 'E1 to B') for n in ('1026', '1066', '1068', '1077', '1078', '1467', '167', '168', '283', '284', '422', '628',
                             '629', '630', '748')],
 *[(n, 'E1 to D') for n in ('1370', '1446', '946', '416', '417')],
 *[(n, 'B own exit') for n in ('022', '023', '697', '698', '282', '285', '432')],
 *[(n, 'seventh rule') for n in ('1079', '183', '239')],
 *[(n, 'D3') for n in ('1195', '1196', '699', '727')],
 ('425', 'D4'), ('524', 'D6'), ('525', 'D6'), ('1108', 'W'), ('714', 'W'), ('1252', 'S')]
prod = json.load(open(prod_path)); study = json.load(open(study_path))
lib = json.load(open(os.path.join(bundle, 'library.json')))
def walk(x):
    if isinstance(x, dict):
        if 'boot_sha256' in x: yield x
        for v in x.values(): yield from walk(v)
    elif isinstance(x, list):
        for v in x: yield from walk(v)
by_hash = {it['boot_sha256']: it for it in walk(lib)}
ids = {k.split('-', 1)[0]: k for k in prod}
def family(s):
    if s.get('record'): return s.get('exit_family')
    return next((s.get(f) for f in ('exit_first_family', 'exit_rules_family', 'exit_proof_family',
                                    'exit_proof_rules_family') if s.get(f)), '-')
rows, inv = [], []
for n, why in SCOPE:
    k = ids[n]; path = os.path.join(bundle, 'games', k, '1ST_READ.BIN')
    h = hashlib.sha256(open(path, 'rb').read()).hexdigest(); it = by_hash.get(h, {})
    p, s = prod[k], study[k]['gates']
    rows.append('\t'.join(map(str, (k, why, p['title'], p['region'], it.get('product'), it.get('version'),
        it.get('audio_tracks'), p['tracks'], groups.group(p['gates']), groups.group(s), family(s),
        s.get('layout_rule') or '-', s.get('data_words', '-')))))
    inv.append('\t'.join(map(str, (k, it.get('product'), it.get('version'), it.get('region'), os.path.getsize(path),
                                   h, 'library entry ' + ('matches' if it else 'missing')))))
open(os.path.join(out, 'in-scope.tsv'), 'w').write(
    'id\tin the study as\ttitle\tregion\tproduct\tversion\taudio tracks\ttracks class\tgroup today\t'
    'group with every study rule\texit family (the record\'s, or the exit check\'s alone)\tlayout rule\tdata words\n' + '\n'.join(rows) + '\n')
open(os.path.join(out, 'inventory.tsv'), 'w').write(
    'id\tproduct\tversion\tregion\tprogram bytes\tprogram SHA-256\tlibrary\n' + '\n'.join(inv) + '\n')
print(len(rows), 'programs')
