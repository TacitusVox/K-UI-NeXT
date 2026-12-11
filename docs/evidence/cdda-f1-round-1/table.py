#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""F-1 round 1 (host only), docs/cdda-f1-pool-table.md 7.6 check 2.
Compares the compiled start-up pool table (build.sh's `table`) with the six round-1 rows of the study's
rows.json, field by field, and checks the table's two rules on the owner's programs in place: each row's
extent is the whole file, and the ordinary proof finds no call in it (call_discover answers exactly 0).
Also reports the row check's record on each program against the row. Prints sizes, hashes and addresses only.
usage: table.py GAMES ROWS_JSON TABLE_TOOL OUT_JSON"""
import json, os, subprocess, sys
G, rowsf, tool, dest = sys.argv[1:5]
rows = [r for r in json.load(open(rowsf)) if r['kind'] == 'round-1']
table = [json.loads(l) for l in subprocess.run([tool], capture_output=True, text=True, check=True).stdout.splitlines()]
def boot(folder):
    ip = open(os.path.join(G, folder, 'IP.BIN'), 'rb').read(0x70)
    return os.path.join(G, folder, ip[0x60:0x70].decode('ascii').strip())
ok = len(table) == len(rows) == 6
out = []
for t, r in zip(table, rows):
    want = {'bytes': r['file_bytes'], 'sha256': r['sha256'], 'load': r['load'], 'call': r['call'],
            'begin': r['begin'], 'pool_bytes': r['pool_bytes']}
    fields = {k: t[k] == want[k] for k in want}
    p = json.loads(subprocess.run([tool, boot(r['id'])], capture_output=True, text=True, check=True).stdout)
    whole = p['extent_ok'] and p['extent'] == p['bytes'] == r['file_bytes'] and p['sha256'] == r['sha256']
    none = p['heap'] and p['ordinary_proof'] == 0
    rec = p.get('record_call') == [r['load'], r['call'], r['return_pr'], r['begin'], r['pool_bytes']]
    good = all(fields.values()) and whole and none and p['listed'] and p['row'] and rec
    ok &= good
    out.append({'id': r['id'], 'fields_equal': fields, 'program': p, 'extent_is_whole_file': whole,
                'ordinary_proof_finds_none': none, 'row_record_equals_row': rec, 'ok': good})
    print('%-5s fields %s; extent %s of %s whole %s; ordinary proof %d; row record %s -> %s' % (
        r['id'].split('-')[0], 'equal' if all(fields.values()) else fields, p['extent'], p['bytes'], whole,
        p['ordinary_proof'], p.get('record_call'), 'ok' if good else 'FAIL'))
json.dump({'table': table, 'rows': out, 'all_ok': bool(ok)}, open(dest, 'w'), indent=1)
print('table rows %d; all ok: %s' % (len(table), bool(ok)))
sys.exit(0 if ok else 1)
