#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""F-2 round 1 (host only), docs/cdda-f2-handover-spec.md 5.6 check 4: the four results of 4.5 again on the
owner's UTDC.BIN, read in place, with the production code of the build: the tools of
docs/evidence/cdda-f1-round-1/build.sh (g3_prod, g3_rows, admits, stage_replay), against the study's
tables.txt D1 to D4 and D7. Prints addresses, flags and hashes only; the record files it writes hold no
program bytes. usage: utdc.py REPO F1_BIN UTDC.BIN OUT_DIR"""
import json, os, re, subprocess, sys
repo, B, utdc, out = sys.argv[1:5]
os.makedirs(out, exist_ok=True)
READER = os.path.join(repo, 'docs/evidence/cdda-bd-round/retail-native-cdda-2169b7ca8619.kui')
SHA = '7da438734ab69aa823033da43dcada5c2f7a281f7e078d20189d7373a710adb3'
h8 = lambda x: '%08x' % x
def run(*a, cwd=None):
    return subprocess.run([str(x) for x in a], capture_output=True, text=True, check=True, cwd=cwd).stdout
prod = json.loads(run(os.path.join(B, 'g3_prod'), utdc, '1ff', '8ced3728').splitlines()[-1])
rows = json.loads(run(os.path.join(B, 'g3_rows'), utdc, '1ff', '8ced3728', os.path.join(out, 'utus')).splitlines()[-1])
adm = run(os.path.join(B, 'admits'), READER, 'utus.wire', cwd=out).strip()
st = json.loads(run(os.path.join(B, 'stage_replay'), utdc, os.path.join(out, 'utus.wire'),
                    os.path.join(out, 'utus.digest'), '8ced3728', '8c00f400').splitlines()[-1])
c = {}
# 1. K-UI's production launch check (tables.txt D1, D2).
c['1_launch_check'] = bool(prod['record'] and prod['encode'] and prod['placed'] and prod['replay'] and
    h8(prod['pool']) == '8c312cc0' and h8(prod['pool'] + prod['pool_bytes']) == '8cfdd000' and
    not prod['small'] and not prod['overlap'] and not prod['meets_stage'] and prod['exit_family'] == 9 and
    [h8(x) for x in prod['exit_entries'][:3]] == ['8c014e28', '8c014e5e', '8c044cfe'] and
    prod['digest'] == '82f9551cfbf05cdd34473515f68c180d6ad6bc1aa697c8a45dce9c7fba656f44' and
    {k: v for k, v in rows.items() if k != 'record_call'} == prod and
    [h8(x) for x in rows['record_call']] == ['8c05b07a', '8c05b080', '8c05b084'])
# 2. K-UI's reader-admission check on that record for the packaged reader (D3).
c['2_reader_admission'] = adm == 'utus.wire: exit family 9, extended proof 0, admitted as the combined reader 1, as another module 1'
# 3. The reader's stage checks on that record (D4).
c['3_stage_checks'] = bool(st['stage_replay'] and st['release_head'] and st['aligned_entries'] and st['placed'] and
    st['owner_stack'] and st['coherence'] and st['unmapped_reads'] == 0 and st['budget'] == 0)
# 4. The reviewed heap rows for a level change hold the US program, in K-UI and in the reader (D7).
pattern = re.compile(r'\{2609020u,\{' + r',\s*'.join('0x%02x' % b for b in bytes.fromhex(SHA)) + r'\}')
k_ui = len(pattern.findall(open(os.path.join(repo, 'src/core/vmu_native_heap.c')).read()))
reader_src = len(pattern.findall(open(os.path.join(repo, 'include/kui/native_heap_restart.h')).read()))
packed = open(READER, 'rb').read()
at = [m.start() for m in re.finditer(re.escape(bytes.fromhex(SHA)), packed)]
c['4_heap_rows'] = k_ui == 1 and reader_src == 1 and at == [259156]
for k, v in c.items():
    print(k, 'ok' if v else 'FAIL')
print('launch check: record %s pool %s..%s exit family %s entries %s digest %s' % (prod['record'], h8(prod['pool']),
      h8(prod['pool'] + prod['pool_bytes']), prod['exit_family'], ' '.join(h8(x) for x in prod['exit_entries'][:3]),
      prod['digest']))
print('record_call', ' '.join(h8(x) for x in rows['record_call']))
print(adm)
print('stage', json.dumps(st))
print('heap rows: K-UI %d, reader source %d, packaged reader offsets %s' % (k_ui, reader_src, at))
json.dump({'launch_check': prod, 'record_file': rows, 'admits': adm, 'stage': st,
           'heap_rows': {'kui': k_ui, 'reader_source': reader_src, 'packaged_offsets': at}, 'checks': c,
           'all_ok': all(c.values())}, open(os.path.join(out, 'utdc.json'), 'w'), indent=1)
print('all ok:', all(c.values()))
sys.exit(0 if all(c.values()) else 1)
