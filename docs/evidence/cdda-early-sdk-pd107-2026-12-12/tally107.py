# SPDX-License-Identifier: GPL-3.0-only
"""pd 1.07 study: the tally. Reads the outputs of the other scripts (no program is read here) and prints the
study's counts and the landing table of the ten pd 1.07 programs under each design step.

Groups as docs/evidence/cdda-groups-b-d-after-e1/groups.py sorts them, in its order: F the card-interrupt table
(SCI family); E the allocator (heap, release, start-up call); D the driver or its layout; C a pool rule or the
stage placement; B the exits; A every gate passes. The steps:
  today  K-UI and reader as delivered (round 1): today's checks in landing107.c (sci_today, driver_today,
         heap_today);
  R2     the spec's round: the unrolled table rule (with PenPen 870's own EXPEVT stub), the pd 1.07 driver
         window and its timer witness beside family 4, syMalloc 1.01 (family 7, layout 4, NEG, release at 2 mod 4,
         pool at R4+32), and the pd 1.07 exit pair (rule family 21); no RAM-end tolerance;
  R3     R2 and the RAM-end tolerance (1.01's pool checked up to the end of RAM where R4+R5 is RAM's end).
Prints ids, counts, flags and addresses only.

usage: python3 -I tally107.py SCI107.json DRV107.json LAYOUT107.json HEAP101.json EXIT107.json LANDING107.json"""
import collections, json, os, sys
sys.dont_write_bytecode = True
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'cdda-early-sdk-2026-12-12'))
from shlib import REPO

sci, drv, lay, heap, ext, land = (json.load(open(p)) for p in sys.argv[1:7])
drv, heap = drv['programs'], heap['programs']
games = {g['id']: g for g in json.load(open(os.path.join(REPO, 'docs/evidence/cd-audio-corpus-2026-11-20/games.json')))}
banners = json.load(open(os.path.join(REPO, 'docs/evidence/cdda-coverage-plan-2026-12-09/banners.json')))
TABLE = 'd542acea9a115f59859f51b9aba4eb050531f4282b9c7798e841816dd8e5c101'
EXPEVT_870 = '75ad6a3a353ecc9fe5d20acf4c0a13ef5252b1ca2a159fd76be061a22fc7ec26'
ten = sorted(k for k in drv if drv[k].get('facts'))


def lib(k, name):
    v = banners.get(k, {}).get(name)
    return v[0].split()[0] if v else '-'


def tracks(k):
    n = games[k].get('hd_audio_tracks') or 0
    return '%d' % n if n >= 4 else '1-3'


print('## 1. The pd 1.07 programs (one pd 1.07 window each, drv107.py over the %d programs)' % len(sci))
print('  %d programs; libraries (syInt, pd, syMalloc, syBt, syTmr):' % len(ten),
      dict(collections.Counter((lib(k, 'syInt'), lib(k, 'pd'), lib(k, 'syMalloc'), lib(k, 'syBt'), lib(k, 'syTmr'))
                               for k in ten)))
print('  soundtrack discs (4 or more tracks): %d; with 1 to 3 tracks: %s' % (
    sum(tracks(k) != '1-3' for k in ten), [k for k in ten if tracks(k) == '1-3']))

print()
print('## 2. The card-interrupt table (sci107.py)')
hits = {k: [c for c in r.get('candidates', []) if c['hash'] == TABLE] for k, r in sci.items()}
print('  windows matching the one fingerprint: %d in %d programs; programs with more than one: %d' % (
    sum(len(v) for v in hits.values()), sum(bool(v) for v in hits.values()), sum(len(v) > 1 for v in hits.values())))
print('  matching programs outside the ten: %s (early INTEVT stubs: %s)' % (
    [k for k in hits if hits[k] and k not in ten], [sci[k].get('stubs', 0) for k in hits if hits[k] and k not in ten]))
early = [k for k, r in sci.items() if r.get('stubs')]
print('  programs with the early INTEVT stub: %d; initializers each (reviewed + loop + unrolled):' % len(early),
      dict(collections.Counter(r.get('reviewed_initializers', 0) + r.get('loop_initializers', 0) + len(hits[k])
                               for k, r in sci.items() if r.get('stubs'))))
for k in ten:
    r, c = sci[k], hits[k][0]
    print('  %-50s at %s mod4 %d pad %s literal %s event %s common %s default %s expevt %s%s' % (
        k, c['at'], c['mod4'], c['pad'], c['literal'], r['event_ok'], r['selected_is_common'], c.get('default_ok'),
        r['expevt'], '' if r['expevt'] else ' (%s)' % r.get('expevt_hash')))

print()
print('## 3. The driver (drv107.py) and its layout (layout107.c, production code)')
keys = ('S_mod4', 'S+2_literal', 'S+12', 'S+12_literal', 'S+14', 'cell_minus_static', 'lock_image_word_is_lock_plus_4',
        'lock_load_at', 'lock_words_loads_stores', 'gate_is_S+90', 'ready_is_S+f8', 'consumer_is_S+10e', 'servers',
        'wrapper_capacity', 'wrapper_words', 'api_words', 'dispatchers')
for s, n in collections.Counter(tuple((x, json.dumps(drv[k]['facts'].get(x))) for x in keys) for k in ten).items():
    print('  %2d %s' % (n, ' '.join('%s=%s' % x for x in s)))
print('  timer registrations (pd 1.07 order, today\'s first words):',
      dict(collections.Counter((drv[k]['facts']['timer1']['pd107_registration'],
                                drv[k]['facts']['timer1']['today_registration_words'],
                                drv[k]['facts']['timer2']['pd107_registration'],
                                drv[k]['facts']['timer2']['today_registration_words']) for k in ten)))
print('  branches or words into the submit window:', {k: drv[k]['facts']['branches_into_window'] for k in ten
                                                      if drv[k]['facts']['branches_into_window']})
for s, n in collections.Counter(tuple((x, lay[k][x]) for x in ('timers', 'first', 'r1', 'r5', 'tail', 'store_d2'))
                                for k in ten).items():
    print('  %2d layout: %s' % (n, ' '.join('%s=%s' % x for x in s)))
print('  TX - RX of the root found:', dict(collections.Counter(
    lay[k].get('first_tx_minus_rx') or lay[k].get('store_d2_tx_minus_rx') for k in ten)))

print()
print('## 4. The allocator (heap101.py, landing107.c)')
print('  programs with the syMalloc 1.01 initializer: %d (%d outside the ten: %s)' % (
    len(heap), len([k for k in heap if k not in ten]), [k for k in heap if k not in ten]))
for k in sorted(heap):
    L = land[k]
    pool = ''
    if L.get('call'):
        b, n = L['call_pool']
        pool = 'R4 %08x R5 %08x R4+R5 %08x pool %08x..%08x' % (b, n, (b + n) & 0xffffffff, L['as_heap']['pool'],
                                                               L['as_heap']['pool'] + L['as_heap']['pool_bytes'])
    tj = [t for v in heap[k]['tail_jumps'].values() for t in v]
    print('  %-50s init %s mod4 %d release mod4 %d metadata %s release %s call %s %s%s' % (
        k, heap[k]['initializer'], L['initializer_mod4'], L['release_mod4'], L['metadata'], L['release'], L['call'],
        pool, ' tail jump through %s from %s' % (tj[0]['wrapper'], tj[0]['wrapper_callers']) if tj else ''))
print('  table set up before the heap call (static read):', dict(collections.Counter(
    all(s.get('table_set_before_call') for s in heap[k]['start_order'].values()) and bool(heap[k]['start_order'])
    for k in ten)))

print()
print('## 5. The exits (exit107.py, landing107.c)')
print('  programs with the pd 1.07 exit pair: %d; all ten: %s' % (len(ext), sorted(ext) == ten))
for s, n in collections.Counter((len(r['pairs']), r['first_mod4'], r['second_mod4'], r['vector_shared'],
                                 r['vector_loads_only_in_pair'], r['boot_loads'], r['pair_sha256'][:16])
                                for r in ext.values()).items():
    print('  %2d (pairs, first mod 4, second mod 4, shared vector literal, vector loads only in the pair, boot loads,'
          ' pair SHA-256/16) %s' % (n, s))
print('  today\'s exit check (first pass, rules 12-20, data-word proof):', dict(collections.Counter(
    (land[k]['exit_first'], land[k]['exit_rules'], land[k]['exit_proof']) for k in ten)))
print('  five windows in one production scan (plain, island proof):', dict(collections.Counter(
    (land[k]['pair_scan'], land[k]['pair_scan_islands']) for k in ten)))
for k in ten:
    if not land[k]['pair_scan']:
        names = ('first exit', 'second exit', 'submit', 'initializer', 'release')
        print('    %s: plain scan refuses at %s; island proof holds all: %s' % (
            k, [names[i] for i, (a, _) in enumerate(land[k]['pair_scan_each']) if not a], land[k]['pair_scan_islands']))


def landing(k, step):
    L, r = land[k], sci[k]
    if step == 'today':
        if L['sci_today'] != 1:
            return 'F', 'no card-interrupt table family (sci %d)' % L['sci_today']
        return '?', 'not modelled'
    if not hits[k] or not (r['expevt'] or r.get('expevt_hash') == EXPEVT_870):
        return 'F', 'table'
    if not (L['metadata'] and L['release']):
        return 'E', 'allocator'
    if not L['call']:
        tj = any(heap[k]['tail_jumps'].values())
        return 'E', ('start-up call through a wrapper\'s tail jump (slot load, JMP)' if tj else
                     'start-up call: a register set before the window (words not admitted)')
    f = drv[k]['facts']
    if not (f['timer1']['pd107_registration'] and f['timer2']['pd107_registration'] and
            (lay[k]['first'] == 1 or lay[k]['store_d2'] == 1)):
        return 'D', 'driver layout'
    pool = L['as_heap'] if step == 'R2' or 'as_heap_to_ram_end' not in L else L['as_heap_to_ram_end']
    refused = [x for x in ('overlap', 'small', 'meets_stage') if pool[x]]
    if refused:
        return 'C', 'pool rule %s' % refused
    if not (pool['in_ram'] and pool['placed']):
        return 'C', 'pool ends %d bytes past the end of RAM' % L.get('past_ram_end', 0)
    e = ext[k]
    if not (e['vector_loads_only_in_pair'] and e['boot_loads'] == 0 and len(e['pairs']) == 1 and
            (L['pair_scan'] or L['pair_scan_islands'])):
        return 'B', 'exits'
    return 'A', 'every gate passes (exit scan: %s)' % ('plain' if L['pair_scan'] else 'island proof')


print()
print('## 6. Landing of the ten (production gates with the designs; R3 adds the RAM-end tolerance)')
steps = ('today', 'R2', 'R3')
res = {k: {s: landing(k, s) for s in steps} for k in ten}
for s in steps:
    c = collections.Counter(res[k][s][0] for k in ten)
    print('  %-5s %s; reaching A: %d (soundtrack discs %d)' % (s, ' '.join('%s %d' % x for x in sorted(c.items())),
                                                             c['A'], sum(res[k][s][0] == 'A' and tracks(k) != '1-3'
                                                                         for k in ten)))
print('  %-50s %-28s %-5s %s' % ('program', 'title', 'trk', ' | '.join(steps)))
for k in ten:
    print('  %-50s %-28s %-5s %s' % (k, games[k]['title'][:28], tracks(k),
                                     ' | '.join('%s %s' % res[k][s] for s in steps)))
