#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""F-1 study (host only): the prototype rows on the round-1 programs, with the controls.
For each program: K-UI's record path without the flag (must build no record) and with it (g3_rows_off,
g3_rows), the record against the row, and the installed reader's stage checks on that record
(stage_replay). Then the controls: a game that plays today, a record on the wrong program, a record with
one bit changed, a stack pointer outside both windows, and the coherence check with a moved wrapper.
Prints addresses and flags only; the records it writes hold no program bytes.
usage: check_rows.py GAMES ROWS_JSON BIN OUT_JSON   (BIN: the folder build.sh filled)"""
import json, os, subprocess, sys
G, rowsf, B, dest = sys.argv[1:5]
RULES, STAGE_END = '1ff', '8ced3728'
rows = [r for r in json.load(open(rowsf)) if r['kind'] == 'round-1']
os.makedirs(os.path.join(B, 'rec'), exist_ok=True)
def boot(folder):
    ip = open(os.path.join(G, folder, 'IP.BIN'), 'rb').read(0x70)
    return os.path.join(G, folder, ip[0x60:0x70].decode('ascii').strip())
def run(*a):
    o = subprocess.run(list(a), capture_output=True, text=True)
    return json.loads(o.stdout.strip().splitlines()[-1]) if o.stdout.strip() else {'exit': o.returncode}
h8 = lambda x: '%08x' % x
out = []; ok = True
for r in rows:
    n = r['id'].split('-')[0]; p = boot(r['id']); pre = os.path.join(B, 'rec', n)
    off = run(os.path.join(B, 'g3_rows_off'), p, RULES, STAGE_END)
    on = run(os.path.join(B, 'g3_rows'), p, RULES, STAGE_END, pre)
    st = run(os.path.join(B, 'stage_replay'), p, pre + '.wire', pre + '.digest', STAGE_END, r['sp'])
    same = (on.get('record') and h8(on['pool']) == r['begin'] and h8(on['pool_bytes']) == r['pool_bytes'] and
            [h8(x) for x in on['record_call']] == [r['load'], r['call'], r['return_pr']])
    row = {'id': r['id'], 'flag_off_record': off.get('record'),
           'kui': {k: on.get(k) for k in ('record', 'layout_rule', 'replay', 'encode', 'placed', 'proof', 'exit_family',
                                          'record_heap', 'overlap', 'small', 'meets_stage')},
           'stage': st, 'record_equals_row': bool(same)}
    row['kui']['pool'] = '%s+%s' % (h8(on['pool']), h8(on['pool_bytes'])) if on.get('record') else None
    row['kui']['call'] = [h8(x) for x in on['record_call']] if on.get('record') else None
    good = (off.get('record') is False and same and on['replay'] and on['encode'] and on['placed'] and on['proof'] and
            not on['overlap'] and not on['small'] and not on['meets_stage'] and st.get('stage_replay') and
            st['release_head'] and st['aligned_entries'] and st['placed'] and st['owner_stack'] and
            not st['tail_call'] and st['coherence'] and st.get('budget', 0) == 0)
    row['all_checks'] = bool(good); ok &= bool(good); out.append(row)
    print('%-5s flag off: record %s; flag on: record %s rule %s pool %s equals row %s; stage: replay %s placed %s stack %s '
          'coherence %s (skipped by family %s) budget %s -> %s' % (n, off.get('record'), on.get('record'),
          on.get('layout_rule'), row['kui']['pool'], same, st.get('stage_replay'), st.get('placed'), st.get('owner_stack'),
          st.get('coherence'), st.get('coherence_skipped_by_family'), st.get('budget', 'none'), 'ok' if good else 'FAIL'))
# Controls.
ctl = {}
play = [d for d in os.listdir(G) if d.startswith('951-')][0]; pre = os.path.join(B, 'rec', '951')
today = run(os.path.join(B, 'g3_prod'), boot(play), RULES, STAGE_END)
on = run(os.path.join(B, 'g3_rows'), boot(play), RULES, STAGE_END, pre)
st = run(os.path.join(B, 'stage_replay'), boot(play), pre + '.wire', pre + '.digest', STAGE_END, '8c00b39c')
ctl['plays_today_951'] = {'production_record': today.get('record'), 'prototype_record': on.get('record'),
                          'proof': on.get('proof'), 'stage': st}
ok &= bool(today.get('record') and on.get('record') and not on.get('proof') and st.get('stage_replay') and
           st['placed'] and st['owner_stack'] and st['coherence'] and not st['coherence_skipped_by_family'])
a, b = rows[0], rows[1]; na, nb = a['id'].split('-')[0], b['id'].split('-')[0]
st = run(os.path.join(B, 'stage_replay'), boot(b['id']), os.path.join(B, 'rec', na + '.wire'),
         os.path.join(B, 'rec', na + '.digest'), STAGE_END, b['sp'])
ctl['record_%s_on_program_%s' % (na, nb)] = st; ok &= st.get('stage_replay') is False
w = bytearray(open(os.path.join(B, 'rec', na + '.wire'), 'rb').read()); w[len(w) // 2] ^= 1
open(os.path.join(B, 'rec', 't.wire'), 'wb').write(w)
st = run(os.path.join(B, 'stage_replay'), boot(a['id']), os.path.join(B, 'rec', 't.wire'),
         os.path.join(B, 'rec', na + '.digest'), STAGE_END, a['sp'])
ctl['record_%s_one_bit_changed' % na] = st; ok &= st.get('stage_replay') is False
st = run(os.path.join(B, 'stage_replay'), boot(a['id']), os.path.join(B, 'rec', na + '.wire'),
         os.path.join(B, 'rec', na + '.digest'), STAGE_END, '8c7ff000')
ctl['stack_outside_both_windows'] = {'owner_stack': st.get('owner_stack')}; ok &= st.get('owner_stack') is False
blitz = [r for r in rows if r['driver_family'] == 1][0]; nz = blitz['id'].split('-')[0]
st = run(os.path.join(B, 'stage_replay'), boot(blitz['id']), os.path.join(B, 'rec', nz + '.wire'),
         os.path.join(B, 'rec', nz + '.digest'), STAGE_END, blitz['sp'], '2')
ctl['coherence_%s_wrapper_moved_2' % nz] = {'coherence': st.get('coherence')}; ok &= st.get('coherence') is False
for k, v in ctl.items(): print('control', k, json.dumps(v))
json.dump({'rows': out, 'controls': ctl, 'all_ok': bool(ok)}, open(dest, 'w'), indent=1)
print('all ok:', bool(ok))
sys.exit(0 if ok else 1)
