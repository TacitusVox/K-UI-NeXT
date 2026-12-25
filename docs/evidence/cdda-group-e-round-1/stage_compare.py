# SPDX-License-Identifier: GPL-3.0-only
"""CD music group E round 1, the stage check's comparison (docs/cdda-group-e-round-1-spec.md 5, check 5): the
stage's answers for the base K-UI's records and the build's (stage.sh's two OUT.jsonl files and the build's
stage-NAME.txt with the named records at the model's stack). Every record of the base must be in the build with
the same record digest and the same answers; the build's other records must be exactly the named new ones, each
with replay, release head, coherence and placement true, and the stack check true at the model's stack.
usage: stage_compare.py BASE.jsonl BUILD.jsonl BUILD.txt NEW_ID..."""
import json
import sys

base = {json.loads(l)['id']: json.loads(l) for l in open(sys.argv[1])}
build = {json.loads(l)['id']: json.loads(l) for l in open(sys.argv[2])}
named = {}
for line in open(sys.argv[3]):
    parts = line.split(' ', 2)
    if len(parts) == 3 and parts[1] == 'proto' and parts[2].startswith('{'):
        named[parts[0]] = json.loads(parts[2])
want = set(sys.argv[4:])
same = [i for i in base if i in build and base[i]['record'] == build[i]['record'] and
        base[i]['proto'] == build[i]['proto'] and base[i]['base'] == build[i]['base']]
new = sorted(set(build) - set(base))
print('base records %d; build records %d; base records with the same record and answers in the build: %d; '
      'base records missing or different: %d' % (len(base), len(build), len(same), len(base) - len(same)))
print('new records: %d (%s); exactly the named ones: %s' % (len(new), ' '.join(i.split('-')[0] for i in new),
      sorted(i.split('-')[0] for i in new) == sorted(want)))
ok = len(same) == len(base) and sorted(i.split('-')[0] for i in new) == sorted(want)
for i in new:
    p = build[i]['proto']
    s = named.get(i, {})
    flags = {k: bool(p.get(k)) for k in ('replay', 'release_head', 'coherence', 'placed')}
    print(' ', i, 'record', build[i]['record'], json.dumps(flags, sort_keys=True),
          'stack_today at the model stack %s: %s' % (s.get('sp'), s.get('stack_today')))
    print('    answers', json.dumps(p, sort_keys=True))
    ok = ok and all(flags.values()) and build[i]['base'] == p and s.get('stack_today') is True
for k in ('replay', 'release_head', 'coherence', 'placed'):
    print('build %s true: %d of %d' % (k, sum(bool(r['proto'].get(k)) for r in build.values()), len(build)))
print('PASS' if ok else 'FAIL')
sys.exit(0 if ok else 1)
