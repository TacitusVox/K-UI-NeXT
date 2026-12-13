#!/bin/bash
# Early SDK round 1, check 5: the stage's install on the host for the 7, POD SpeedZone (US, pd 1.50) and
# KOF Dream Match 1999 (US, pd 1.46). usage: check5.sh BUNDLE OUT_DIR
set -eu
R=/home/user/K-UI-NeXT; E=$R/docs/evidence/cdda-early-sdk-round-1; G=${1:?bundle}; O=${2:?out}
cd $R; mkdir -p $O
# The harness's arrays are the stage's own lines.
grep -c 'original\[6\]={0x9028u,0x63e2u,0x023eu,0x12c6u,0x9029u,0x63e2u}' src/loader/vmu_native_passive_stage.inc
grep -c 'pd109\[6\]={0x904eu,0x63e2u,0x023eu,0x12d6u,0x904fu,0xe500u}' src/loader/vmu_native_passive_stage.inc
grep -c 'w\[0xa0u/2u\]!=0x10ecu || w\[0xaau/2u\]!=0x0fd0u' src/loader/vmu_native_passive_stage.inc
cc -std=c11 -O2 -Wall -Wextra -Wno-unused-function $(cat docs/evidence/cdda-groups-b-d-after-e1/DEF.txt) \
  -DKUI_NATIVE_EARLY_SDK=1 -DKUI_NATIVE_EARLY_SDK_DISCOVERY=1 -I include -I src/core $E/install_run.c \
  src/core/vmu_native_discovery_pd109.c src/core/vmu_native_layout.c src/core/vmu_native_discovery.c \
  src/core/vmu_native_program.c src/core/vmu_native_heap.c src/core/vmu_native_exit.c src/core/vmu_native_patch.c \
  src/core/hash.c src/core/data.c docs/evidence/cdda-groups-b-d-after-e1/stub.c -o $O/install_run
python3 -I docs/evidence/cdda-groups-b-d-after-e1/run_all.py $R $G $O/install_run $O/install.json
python3 -I - $O/install.json <<'PY'
import json, sys
d = json.load(open(sys.argv[1]))
want = {'1280': 4, '455': 4, '1443': 4, '1444': 4, '235': 4, '923': 4, '927': 4, '859': 1, '651': 2}
ok = 0
for k in sorted(d):
    n = k.split('-')[0]
    if n not in want: continue
    g = d[k]['gates']
    form = ['d001', '402b', '0009', '5100', '8ced', '0009'] if want[n] == 4 else ['d001', '402b', '0009', '0009', '5100', '8ced']
    good = (g['discover'] == 1 and g['family'] == want[n] and g['aligned'] and g['words'] and g['encoded']
            and g['verify'] and g['patch'] == form and g['loads_hook'])
    ok += good
    print('%-40s family %d submit %s (mod 4 = %d) words %s patch %s loads the hook %s: %s' % (k[:40], g['family'],
          g['submit'], int(g['submit'], 16) & 3, g['words'], ' '.join(g['patch']), g['loads_hook'],
          'PASS' if good else 'FAIL'))
f4 = [k for k in d if d[k]['gates'].get('family') == 4]
print('all family-4 programs: %d; words pass in %d; 2 mod 4 in %d' % (len(f4), sum(d[k]['gates']['words'] for k in f4),
      sum(d[k]['gates']['aligned'] for k in f4)))
print('%d of 9 PASS' % ok)
PY
