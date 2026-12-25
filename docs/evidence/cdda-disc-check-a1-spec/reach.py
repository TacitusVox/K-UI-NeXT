# SPDX-License-Identifier: GPL-3.0-only
# A1 spec, section 3: per READY program, the exit record from production discovery, which entries A1 leaves
# unpatched (entries[1], and entries[0] where its window is the eight-byte head), and checks:
#   the record's family equals K-UI's on round 3's route; entries[1] is the routine the diagnosis's static scan
#   found as the R4=2 routine; no other entry sets R4=2; every entry A1 leaves unpatched sets only R4 in {1,2}.
# usage: python3 -I reach.py ENTRIES CORPUS ROUTE.jsonl FN2.jsonl OUT.jsonl
import sys, os, json, re, subprocess, collections, struct
LOAD = 0x8c010000
def s12(x): return x - 4096 if x & 0x800 else x
def naming(b, entry):
    """What names an entry in the program: PC-relative loads of a pool word holding it (or its P2 alias),
    bsr/bra to it, and other aligned words holding it (the diagnosis's fn2_reach.py scan)."""
    n = len(b) & ~1; h = struct.unpack_from('<%dH' % (n // 2), b)
    want = {entry, entry | 0x20000000}; pool = set(); loads = 0
    for i, op in enumerate(h):
        if op >> 12 != 0xd: continue
        la = ((LOAD + 2 * i) & ~3) + 4 + (op & 0xff) * 4; o = la - LOAD
        if 0 <= o <= len(b) - 4 and struct.unpack_from('<I', b, o)[0] in want: loads += 1; pool.add(la)
    words = 0
    for v in want:
        needle = struct.pack('<I', v); o = b.find(needle)
        while o >= 0:
            if o % 4 == 0 and LOAD + o not in pool: words += 1
            o = b.find(needle, o + 1)
    br = sum(1 for i, op in enumerate(h) if op >> 12 in (0xa, 0xb) and LOAD + 2 * i + 4 + 2 * s12(op & 0xfff) == entry)
    return loads + words + br
EXE, C, ROUTE, FN2, OUT = sys.argv[1:6]
fn2 = {json.loads(l)['id']: json.loads(l) for l in open(FN2)}
rows = [json.loads(l) for l in open(ROUTE)]
named = {i for i, r in fn2.items() if any(f['loads'] or f['branches'] or f['words'] for f in r['fn2'])}
fam = collections.Counter(); hooks_before = hooks_after = 0; bad = []; out = []
dropped = collections.Counter()
for r in rows:
    if r['result'] != 'READY': continue
    d = os.path.join(C, 'games', r['id'])
    name = open(os.path.join(d, 'IP.BIN'), 'rb').read(0x70)[0x60:0x70].decode('ascii', 'replace').strip()
    args = [EXE, os.path.join(d, name)]
    m = [re.search(r'executable (\d+) of', l) for l in r['log']]
    m = [x for x in m if x]
    if m: args.append(m[0].group(1))
    image = open(args[1], 'rb').read()
    if m: image = image[:int(m[0].group(1))]
    e = json.loads(subprocess.run(args, capture_output=True, text=True, check=True).stdout)
    row = {'id': r['id'], 'route_family': r['exit_family']}
    if not e['found']:
        bad.append((r['id'], 'not found')); out.append(row); continue
    ent = e['entries']; row.update(family=e['family'], count=e['count'], pass_=e['pass'])
    early = ent[0]['window'] == 8
    drop = [1] + ([0] if early else [])
    keep = [i for i in range(e['count']) if i not in drop]
    s = fn2[r['id']]['fn2']
    checks = {
        'family_matches_route': e['family'] == r['exit_family'],
        'entry1_is_static_fn2': len(s) == 1 and s[0]['entry'] == ent[1]['at'],
        'entry1_sets_r4_2': ent[1]['r4'] == 1 << 2,
        'no_kept_entry_sets_r4_2': all(not ent[i]['r4'] & 4 for i in keep),
        'dropped_entries_r4_1_or_2_only': all(ent[i]['r4'] in (2, 4) for i in drop),
    }
    for k, v in checks.items():
        if not v: bad.append((r['id'], k))
    head_named = naming(image, int(ent[0]['at'], 16)) if early else None
    row.update(entries=ent, dropped=drop, kept=keep, early=early, named=r['id'] in named,
               head_named=head_named, checks=checks)
    out.append(row)
    fam[(e['family'], early)] += 1; dropped[len(drop)] += 1
    hooks_before += e['count']; hooks_after += len(keep)
with open(OUT, 'w') as f:
    for row in out: f.write(json.dumps(row) + '\n')
ready = [x for x in out if 'family' in x]
print('READY on round 3 route E: %d; exit record found by production discovery: %d' % (len(out), len(ready)))
print('exit families (family, early head) -> programs:', dict(sorted(fam.items())))
print('programs losing 1 hooked exit entry (entries[1]): %d; losing 2 (entries[0] head and entries[1]): %d' % (dropped[1], dropped[2]))
print('hooked exit entries over these programs: before %d, after %d' % (hooks_before, hooks_after))
print('programs whose disc-check routine is named in their code (diagnosis 1.6): %d' % len(named & {x['id'] for x in ready}))
for x in ready:
    if x['named']: print('  named: %s family %d early %s dropped %s' % (x['id'], x['family'], x['early'], x['dropped']))
heads = [x for x in ready if x['early']]
print('early-pair programs whose function 1 head (entries[0]) is named in their code: %d of %d' %
      (sum(1 for x in heads if x['head_named']), len(heads)))
for x in heads:
    if x['head_named']: print('  head named: %s family %d (%d references)' % (x['id'], x['family'], x['head_named']))
for want in ('425-', '1284-', '1285-'):
    for x in ready:
        if x['id'].startswith(want):
            print('control %s: family %d, dropped %s, kept %s, disc check named %s, head named %s' %
                  (x['id'], x['family'], x['dropped'], x['kept'], x['named'], x['head_named']))
print('check failures: %d' % len(bad))
for b in bad: print('  FAIL', *b)
