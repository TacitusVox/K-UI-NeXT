# SPDX-License-Identifier: GPL-3.0-only
# Summarises one model run of model_l1.sh: the stage's lease calls, each break
# with r0 and r5, every SDK pool allocate/release with its caller and result,
# and how the run ended. Addresses and values only.
#   python3 -I -B model_summary.py RUN.out RUN.err
import json
import sys

out, err = sys.argv[1], sys.argv[2]
NAMES = {'8c078cd4': 'the SDK initializer returns (the stage\'s COLD 20)',
         '8c0788f2': 'the first request returns (r0 = the heap base)',
         '8c0cd0bc': 'the game\'s heap set-up (r5 = its size)',
         '8c078dcc': 'the display set-up is reached',
         '8c078ef0': 'main\'s Maple set-up is reached'}
for line in open(err):
    line = line.strip()
    if not line.startswith('{'):
        continue
    j = json.loads(line)
    if 'poke' in j:
        print('  model edit: file %s = %s' % (j['poke'], j['halfword']))
    elif 'lease_calls' in j:
        a, b, c = j['lease_calls']
        print('  lease: placeholder at %s, lease at %s, placeholder released' % (a, b))
    elif 'hit' in j:
        print('  %s step %d r0 %s r5 %s: %s' % (j['hit'], j['steps'], j['r0'], j['r5'], NAMES.get(j['hit'], '')))
    elif 'alloc_log' in j:
        for e in j['alloc_log']:
            r0 = e['r0'] if e['kind'] == 'allocate' else '-'
            print('  pool %-8s %s from %s -> %s' % (e['kind'], e['r4'], e['caller'], r0))
        print('  pool calls logged: %d; run ended: %s at pc %s after %d steps' % (
            j['entries'], j['end'], j['pc'], j['steps']))
