# SPDX-License-Identifier: GPL-3.0-only
"""Early-SDK study: the tally. Reads the outputs of the other scripts (no program is read here) and prints the
study's counts: (1) today's groups from the production harness; (2) the card-interrupt table parts;
(3) the controller driver parts; (4) where each early-SDK program would land with both families.
Prints ids, counts, flags, addresses, opcodes and hashes only.

usage: python3 -I tally.py ROWS.json SCI.json DRIVER.json LANDING.json LAYOUT.json"""
import collections, json, os, sys
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from shlib import REPO

rows, sci, drv, land, parts = (json.load(open(p)) for p in sys.argv[1:6])
banners = json.load(open(os.path.join(REPO, 'docs/evidence/cdda-coverage-plan-2026-12-09/banners.json')))
games = {g['id']: g for g in json.load(open(os.path.join(REPO, 'docs/evidence/cd-audio-corpus-2026-11-20/games.json')))}
F1 = os.path.join(REPO, 'docs/evidence/cdda-f1-study-2026-12-11')
model = {json.loads(l)['id']: json.loads(l) for l in open(os.path.join(F1, 'model-base.jsonl'))}
order = {json.loads(l)['id']: json.loads(l) for l in open(os.path.join(F1, 'start-order.jsonl'))}
sys.path.insert(0, os.path.join(REPO, 'docs/evidence/cdda-groups-b-d-after-e1'))
from groups import group

early = sorted(k for k in drv if drv[k]['windows'])


def lib(k, name):
    v = banners.get(k, {}).get(name)
    return v[0].split()[0] if v else '-'


def tracks(k):
    return rows[k]['tracks']


print('## 1. Today: K-UI 70cec325e38a\'s launch check (production harness), stage end as given to run_all.py')
G = {k: group(r['gates']) for k, r in rows.items()}
n = collections.Counter(G.values())
s = collections.Counter(G[k] for k in rows if tracks(k) == '4+')
print('groups: ' + ', '.join('%s %d (4+ %d)' % (x, n[x], s[x]) for x in 'ABCDEF'), '; total', sum(n.values()))
print('the 41 early-SDK programs found by driver_survey.py: %d, all in group F: %s; with 4+ tracks: %d' % (
    len(early), all(G[k] == 'F' for k in early), sum(tracks(k) == '4+' for k in early)))
print('their libraries (syInt, pd, syMalloc, Shinobi): ' + '; '.join('%s %d' % (' '.join(x), c) for x, c in sorted(
    collections.Counter((lib(k, 'syInt'), lib(k, 'pd'), lib(k, 'syMalloc'), lib(k, 'Shinobi')) for k in early).items())))

print()
print('## 2. The card-interrupt table (sci_survey.py)')
c = collections.Counter()
for k in early:
    r = sci[k]
    shapes = tuple((name, len(v), tuple(sorted({x['hash'] for x in v})), all(x['default_ok'] for x in v))
                   for name, v in sorted(r['shapes'].items()) if v)
    c[(r['stubs'], r['event_ok'], r['expevt'], r['common'], r['selected_is_common'], r['reviewed_initializers'],
       shapes)] += 1
print('per program: (INTEVT stubs, event word, EXPEVT stub reviewed, common handler reviewed, stubs name the plain'
      ' common, reviewed initializers, [(shape, count, window SHA-256 with the default literal zeroed, default'
      ' handler reviewed with its event words)])')
for key, v in sorted(c.items(), key=lambda x: -x[1]):
    print('  %2d %s' % (v, key))
for k in early:
    if not sci[k]['expevt']:
        print('EXPEVT stub differs: %s (syInt %s): SHA-256 with the three holes zeroed %s; %s' % (
            k, lib(k, 'syInt'), sci[k]['expevt_hash'], '; '.join(sci[k]['expevt_differs_at'])))
by = collections.defaultdict(list)
for k in early:
    for name, v in sci[k]['shapes'].items():
        for x in v:
            by[(name, x['hash'])].append(k)
for (name, h), ks in sorted(by.items()):
    print('shape %s %s: %d programs; syInt %s' % (name, h, len(ks), sorted({lib(k, 'syInt') for k in ks})))
print('outside the 41: programs with one early INTEVT stub %d; candidate windows of either shape in programs'
      ' without one:' % sum(1 for k in sci if k not in early and sci[k]['stubs'] == 1))
for k in sorted(sci):
    if k in early:
        continue
    sh = sci[k].get('shapes', {})
    if any(sh.get(x) for x in ('loop', 'unrolled')):
        print('  %s syInt %s pd %s sci %s: %s' % (k, lib(k, 'syInt'), lib(k, 'pd'), rows[k]['gates']['sci'],
                                                {x: sh.get(x) for x in sh if sh.get(x)}))

print()
print('## 3. The controller driver (driver_survey.py)')
print('programs with an early MDST start window: %d; with the early server\'s consumer call: %d; both: %d; the 41'
      ' equal the sizing study\'s F1 and F2: see README' % (
          sum(1 for k in drv if drv[k]['windows']), sum(1 for k in drv if drv[k]['servers']),
          sum(1 for k in drv if drv[k]['windows'] and drv[k]['servers'])))
c = collections.Counter()
for k in early:
    w, sv = drv[k]['windows'], drv[k]['servers']
    w0, s0 = w[0], sv[0]
    c[(lib(k, 'pd'), len(w), len(sv), w0['order'], 'aligned4' if w0['aligned4'] else 'halfword', ' '.join(w0['after']),
       w0['checks'], w0['busy'], w0['routine_hash'], w0['lock_initial'] == '%08x' % (int(w0['lock'], 16) + 4),
       s0['hash'], s0['gate_hash'], s0['consumer_hash'], s0['ready_hash'], s0['gate'] is not None,
       s0['slot_loads'], s0['consumer_words'], s0['gate_minus_slot'], s0['ready_minus_slot'], s0['registers'],
       drv[k].get('static_literals'))] += 1
print('per program: (pd, windows, servers, window order, alignment, the two words after the store, routine checks'
      ' found, busy word 0xfb8 read, DMA start routine SHA-256/16, lock cell holds cell+4, server SHA-256/16, gate,'
      ' consumer, ready SHA-256/16 of 32 bytes, gate found, loads of the consumer slot, words holding the'
      ' consumer, gate slot - consumer slot, ready slot - consumer slot, server reads 0xa05f810c and 0xa05f80dc,'
      ' literals holding the static manager)')
for key, v in sorted(c.items(), key=lambda x: (x[0][0], -x[1])):
    print('  %2d %s' % (v, key))
print('manager cell - static manager = 0x10f4 in every program (by construction of the entry search);'
      ' entries found: %s' % collections.Counter(len([e for e in drv[k].get('entries', []) if e]) for k in early))
roles = collections.Counter()
for k in early:
    w0, s0 = drv[k]['windows'][0], drv[k]['servers'][0]
    sub = int(w0['submit'], 16)
    off = lambda a: '%+x' % (int(a, 16) - sub)
    roles[(lib(k, 'pd'), 'routine ' + off(w0['routine']), 'initializer ' + off([e for e in drv[k]['entries'] if e][0]),
           'gate ' + off(s0['gate']), 'ready ' + off(s0['ready']), 'consumer ' + off(s0['consumer']),
           'server entry to call %d' % s0['entry_to_call'], 'server entry SHA-256/16 ' + s0['entry_hash'],
           'BSR callers %d' % drv[k]['server_bsr_callers'],
           'error-status callers that restart the DMA %d' % drv[k]['server_irq_callers'])] += 1
print('roles from the submit site, the server entry, and the server\'s callers by BSR:')
for key, v in sorted(roles.items()):
    print('  %2d %s' % (v, key))
lay = collections.Counter()
for k in early:
    ac = drv[k].get('api_callers', [])
    vals = {(a['r5'], a['r6']) for a in ac}
    kind = 'none' if not ac else 'literal' if all(a['r5'].startswith('literal') and a['r6'].startswith('literal')
                                                  for a in ac) else 'computed'
    diff = {int(a['r6'].split()[1], 16) - int(a['r5'].split()[1], 16) for a in ac if kind == 'literal'}
    lay[(lib(k, 'pd'), kind, len(ac), len(vals), tuple(sorted('%x' % d for d in diff)))] += 1
print('the game\'s call of the driver API (entry <- wrapper <- API <- game): (pd, R5/R6 kind, calls, distinct'
      ' argument pairs, R6 - R5)')
for key, v in sorted(lay.items(), key=lambda x: -x[1]):
    print('  %2d %s' % (v, key))
for k in early:
    ac = drv[k].get('api_callers', [])
    if not ac or len(ac) != 1 or not all(a['r5'].startswith('literal') for a in ac):
        print('  %s: %s' % (k, [(a['jsr'], a['r5'], a['r6']) for a in ac]))

print()
print('## 3b. Today\'s layout parts on the early driver (layout_parts.c, production code)')
pc = collections.Counter((lib(k, 'pd'), tuple(sorted(parts[k].items()))) for k in early)
for (pd, items), v in sorted(pc.items()):
    print('  %2d pd %s: %s' % (v, pd, ' '.join('%s=%s' % x for x in items)))

print()
print('## 4. Where each would land with the table rule, the driver family and the layout rule (landing.c)')


def landing(k):
    L = land[k]
    so = order.get(k, {})
    m = model.get(k, {})
    note = []
    if L['heap'] == 0:
        return 'E', 'no allocator K-UI knows (syMalloc %s); the F-1 model finds none either' % lib(k, 'syMalloc'), note
    if L['heap'] == -2:
        return 'E', 'allocator start-up named by more than one word, no single proved call (heap -2)', note
    if not L['release']:
        return 'E', 'release head', note
    exits = L.get('exit_first') or L.get('exit_rules') or L.get('exit_proof')
    if not L['call']:
        mp = L.get('model')
        if not mp:
            return 'E', 'start-up call not proved; the F-1 model did not reach it', note
        refused = [x for x in ('overlap', 'small', 'meets_stage') if mp[x]]
        late = so.get('reached') and not so.get('table_writes_before_call')
        what = 'start-up call not proved; the model\'s pool %08x+%08x' % (mp['pool'], mp['pool_bytes'])
        if refused:
            return 'E', what + ', which K-UI\'s rules refuse (%s)' % ','.join(refused), note
        if late:
            return 'E', what + '; the table is set up after the call: F-1\'s late route bind', note
        return 'E', what + ' passes K-UI\'s rules: an F-1 pool row' + ('' if exits else '; exits fail'), note
    kp = L['kui']
    refused = [x for x in ('overlap', 'small', 'meets_stage') if kp[x]]
    if refused:
        return 'C', 'a pool rule refuses (%s)' % ','.join(refused), note
    if not kp['placed']:
        return 'C', 'stage placement refuses', note
    if not exits:
        return 'B', 'no exit check passes', note
    how = 'first pass' if L.get('exit_first') else 'rules' if L.get('exit_rules') else 'data-word proof'
    return 'A', 'every gate passes (exits: %s, family %d)' % (how, L['exit_family']), note


res = {k: landing(k) for k in early}
cnt = collections.Counter((res[k][0], res[k][1]) for k in early)
for (g, why), v in sorted(cnt.items()):
    s4 = sum(1 for k in early if res[k][:2] == (g, why) and tracks(k) == '4+')
    print('  %s %2d (4+ %2d): %s' % (g, v, s4, why))
lay_kind = {}
for k in early:
    ac = drv[k].get('api_callers', [])
    lay_kind[k] = 'literal' if ac and all(a['r5'].startswith('literal') and a['r6'].startswith('literal') for a in ac) \
        else 'computed' if ac else 'none'
print('per program (id, tracks, pd, landing, why, layout input, the F-1 model\'s start order: table set up before'
      ' the call, live image equals the file at the call):')
for k in early:
    so = order.get(k, {})
    print('  %-52s %-5s %-5s %s  %-95s %-8s %s' % (
        k, tracks(k), lib(k, 'pd'), res[k][0], res[k][1], lay_kind[k],
        'not reached' if not so.get('reached') else 'table %s, live=file %s' % (
            'before' if so.get('table_writes_before_call') else 'after', so.get('live_image_equals_file'))))
print()
print('soundtrack discs (4+ tracks): %d' % sum(tracks(k) == '4+' for k in early))
for k in early:
    if tracks(k) == '4+':
        g = games[k]
        print('  %-52s %-26s %s %-5s hd tracks %3s  %s %s' % (k, g['title'][:26], g['region'], lib(k, 'pd'),
                                                            g.get('hd_audio_tracks'), res[k][0], res[k][1]))
