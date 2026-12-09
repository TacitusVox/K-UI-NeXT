#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""B/D after E1 study: one prototype run against the production run, program by program.
A row changes when any gate field differs. It counts as a record or group change when a field of the record path
differs (record, its digest, exit family, layout rule, proof, pool, pool rules, replay, placement) or the group
does; otherwise it is a gate-only change (a check passes, an earlier one still refuses: group and record stay).
Prints a summary, then each changed row with its group before and after: the programs the variant admits (group A
afterwards, not before), soundtrack discs (4+ tracks) among them, every other record or group change, and the
gate-only changes with their fields. usage: python3 -I bd_compare.py BASE.json VARIANT.json [LABEL]"""
import json, sys, os, importlib.util
here = os.path.dirname(os.path.abspath(__file__))
spec = importlib.util.spec_from_file_location('groups', os.path.join(here, 'groups.py'))
groups = importlib.util.module_from_spec(spec); spec.loader.exec_module(groups)
base = json.load(open(sys.argv[1])); var = json.load(open(sys.argv[2]))
label = sys.argv[3] if len(sys.argv) > 3 else os.path.basename(sys.argv[2])
FIELDS = ('record', 'digest', 'exit_family', 'layout_rule', 'proof', 'pool', 'pool_bytes', 'small', 'overlap',
          'meets_stage', 'replay', 'encode', 'placed', 'data_words', 'exit_entries')
admitted, other, gate_only = [], [], []
for k in sorted(base):
    b, v = base[k]['gates'], var[k]['gates']
    every = [f for f in sorted(set(b) | set(v)) if b.get(f) != v.get(f)]
    if not every: continue
    diff = [f for f in FIELDS if b.get(f) != v.get(f)]
    gb, gv = groups.group(b), groups.group(v)
    row = dict(id=k, tracks=base[k]['tracks'], title=base[k]['title'], region=base[k]['region'], drv=base[k]['drv'],
               before=gb, after=gv, family=(b.get('exit_family'), v.get('exit_family')), layout_rule=v.get('layout_rule'),
               proof=v.get('proof'), replay=v.get('replay'), placed=v.get('placed'), data_words=v.get('data_words'),
               small=v.get('small'), overlap=v.get('overlap'), meets_stage=v.get('meets_stage'), fields=diff or every)
    if not diff and gb == gv: gate_only.append(row)
    elif gv == 'A' and gb != 'A': admitted.append(row)
    else: other.append(row)
def show(r):
    return ('%-5s %-58s %-3s %s->%s family %s->%s layout_rule %s proof %s replay %s placed %s data_words %s '
            'small %s overlap %s meets_stage %s' % (r['tracks'], r['id'][:58], r['region'], r['before'], r['after'],
            r['family'][0], r['family'][1], r['layout_rule'], r['proof'], r['replay'], r['placed'], r['data_words'],
            r['small'], r['overlap'], r['meets_stage']))
print('== %s: %d programs admitted (%d with 4+ tracks); %d other record or group changes; %d gate-only changes'
      % (label, len(admitted), sum(r['tracks'] == '4+' for r in admitted), len(other), len(gate_only)))
for r in admitted: print('  admitted ', show(r))
for r in other: print('  other    ', show(r), 'fields', ','.join(r['fields']))
for r in gate_only: print('  gate only', show(r), 'fields', ','.join(r['fields']))
