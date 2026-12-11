#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""F-2 round 1 (host only), docs/cdda-f2-handover-spec.md 5.6 check 1: the compiled direct start row
(row.c, built by build.sh) against the spec's 5.1, and the production functions on the owner's two files in
place (the bundle's IP.BIN and 1ST_READ.BIN of the US disc, and the owner's UTDC.BIN).
Prints fields, sizes and hashes only. usage: row.py ROW_TOOL IP.BIN 1ST_READ.BIN UTDC.BIN OUT_JSON"""
import json, subprocess, sys
tool, ip, boot, game, dest = sys.argv[1:6]
SPEC = {'product': 'T15125N', 'version': 'V1.000', 'region': 'U', 'ip_crc32': 'fe2b9b73',
        'launcher_bytes': 170208,
        'launcher_sha256': '3bc993b6b480feebbc83d1d6c928758cd6ee0db829f552dd0eb658c02aa86c90',
        'target': 'UTDC.BIN', 'target_bytes': 2609020,
        'target_sha256': '7da438734ab69aa823033da43dcada5c2f7a281f7e078d20189d7373a710adb3'}
SPEC_CRC = {'launcher': '14f8aa93', 'target': '46509b88'}
rows = [json.loads(l) for l in subprocess.run([tool], capture_output=True, text=True, check=True).stdout.splitlines()]
fields = {k: rows[0][k] == v for k, v in SPEC.items()} if len(rows) == 1 else {}
f = json.loads(subprocess.run([tool, ip, boot, game], capture_output=True, text=True, check=True).stdout)
files = {'product': f['product'] == SPEC['product'], 'version': f['version'] == SPEC['version'],
         'region': f['region'] == SPEC['region'], 'bootfile': f['bootfile'] == '1ST_READ.BIN',
         'native_gd': f['native_gd'] and not f['windows_ce'], 'ip_crc32': f['ip_crc32'] == SPEC['ip_crc32'],
         'launcher_bytes': f['boot_bytes'] == SPEC['launcher_bytes'],
         'launcher_crc32': f['boot_crc32'] == SPEC_CRC['launcher'],
         'launcher_sha256': f['boot_sha256'] == SPEC['launcher_sha256'],
         'target_bytes': f['game_bytes'] == SPEC['target_bytes'], 'target_crc32': f['game_crc32'] == SPEC_CRC['target'],
         'target_sha256': f['game_sha256'] == SPEC['target_sha256'],
         'candidate': f['candidate'], 'launcher': f['launcher'], 'target': f['target']}
ok = len(rows) == 1 and all(fields.values()) and all(files.values())
for k, v in fields.items():
    print('compiled row %-16s %s' % (k, 'equals 5.1' if v else 'DIFFERS from 5.1'))
for k, v in files.items():
    print("owner's files %-15s %s" % (k, 'ok' if v else 'FAIL'))
json.dump({'rows': rows, 'files': f, 'compiled_equals_spec': fields, 'files_check': files, 'all_ok': ok},
          open(dest, 'w'), indent=1)
print('rows %d; all ok: %s' % (len(rows), ok))
sys.exit(0 if ok else 1)
