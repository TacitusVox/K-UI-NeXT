# SPDX-License-Identifier: GPL-3.0-only
# Compares each variant's SDK-check rows with the combined round's (byte for byte), counts results, and lists the
# family 19/20 and layout-rule rows. usage: python3 -I compare.py REFERENCE.jsonl VARIANT.jsonl...
import collections, hashlib, json, sys
ref = open(sys.argv[1], 'rb').read()
for p in sys.argv[2:]:
    d = open(p, 'rb').read()
    rows = [json.loads(l) for l in d.decode().splitlines() if l.strip()]
    c = collections.Counter(r['first']['result'] for r in rows)
    print('%s rows %d sha256 %s %s' % (p.rsplit('/', 1)[-1], len(rows), hashlib.sha256(d).hexdigest()[:16],
          'identical to reference' if d == ref else 'DIFFERS from reference'))
    print('  ' + ' '.join('%s %d' % kv for kv in sorted(c.items())))
rows = [json.loads(l) for l in ref.decode().splitlines() if l.strip()]
for r in rows:
    ls = [x for x in r['first'].get('lines', []) if 'family 19' in x or 'family 20' in x or 'layout rule' in x]
    if ls: print('  ref %s %s %s' % (r['id'], r['first']['result'], '; '.join(x.replace('Native reader: ', '') for x in ls)))
