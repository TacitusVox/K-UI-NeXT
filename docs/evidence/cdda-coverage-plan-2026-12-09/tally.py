#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""The coverage plan's group table under K-UI 945f4e0a836c, and the SDK and
middleware libraries that groups E and F carry (docs/cdda-coverage-plan.md).
usage: python3 -I tally.py REPO > tally.txt

Inputs, all in the repository, no game bytes:
- docs/evidence/cdda-d1-round/corpus-on.json: K-UI 945f4e0a836c's gates per
  program, sorted into groups as the stops study does (its tally.py);
- docs/evidence/cd-audio-corpus-2026-11-20/games.json: tracks and drivers;
- banners.json (banners.py): the library banners in each program.
A count is of discs (programs); regional copies count separately."""
import collections, json, os, re, sys
repo = sys.argv[1]
ev = os.path.join(repo, 'docs/evidence')
on = json.load(open(os.path.join(ev, 'cdda-d1-round/corpus-on.json')))
games = {g['id']: g for g in json.load(open(os.path.join(ev, 'cd-audio-corpus-2026-11-20/games.json')))}
ban = json.load(open(os.path.join(ev, 'cdda-coverage-plan-2026-12-09/banners.json')))
assert set(on) == set(games) == set(ban) and len(on) == 426

def group(g):
    g = dict(g); g['layout'] = g['rule_layout']
    if g['record'] and not (g['overlap'] or g['small'] or g['meets_stage']): return 'A'
    if g['sci'] != 1: return 'F'
    if g['heap'] != 1 or not g['call'] or not g['release']: return 'E'
    if g['driver'] != 1 or not g['layout']: return 'D'
    if g['record']: return 'C'
    return 'B'

def tracks(g):
    if g['hd_audio_tracks'] == 1 and g['hd_audio_sectors'] <= 1000: return 'short'
    return '4+' if g['hd_audio_tracks'] >= 4 else '1-3'

def driver(g):
    names = set(i['family'] for i in g.get('driver_instances') or [])
    if not names and g.get('driver_family'): names = {g['driver_family']}
    if any('AICADRV' in n for n in names): return 'AICADRV'
    s = '+'.join(sorted(names))
    if 'VISUALCONCEPTS' in s: return 'Visual Concepts'
    if 'AUDIO64' in s and 'MANATEE' in s: return 'Both'
    if 'AUDIO64' in s: return 'AUDIO64'
    if 'MANATEE' in s: return 'MANATEE'
    return 'none'

G = {k: group(v['gates']) for k, v in on.items()}
GR = 'ABCDEF'
size = collections.Counter(G.values())
print('# 1. Groups under K-UI 945f4e0a836c (round D-1 rules), CD music reader with Virtual VMU Off')
print('group discs 4+ 1-3 short')
tot = collections.Counter()
for x in GR:
    t = collections.Counter(tracks(games[k]) for k in G if G[k] == x)
    tot.update(t)
    print(x, size[x], t['4+'], t['1-3'], t['short'])
print('all', sum(size.values()), tot['4+'], tot['1-3'], tot['short'])
plan = collections.Counter((on[k]['plan'], G[k]) for k in G)
print('\n# The plan of 4 December -> today')
for (a, b), n in sorted(plan.items()): print('  %s -> %s %3d' % (a, b, n))
print('\n# By sound driver')
DR = ('MANATEE', 'AUDIO64', 'Both', 'AICADRV', 'Visual Concepts', 'none')
print('group ' + ' | '.join(DR))
for x in GR:
    d = collections.Counter(driver(games[k]) for k in G if G[k] == x)
    print(x, ' '.join(str(d[y]) for y in DR))

print('\n# 2. Why E and F fail (gates of corpus-on.json)')
for x in 'EF':
    c = collections.Counter()
    for k in G:
        if G[k] != x: continue
        g = on[k]['gates']
        if x == 'F': c['sci=%s' % g['sci']] += 1
        else: c['heap=%s call=%s release=%s' % (g['heap'], g['call'], g['release'])] += 1
    for r, n in c.most_common(): print(' ', x, n, r)

# 3. Libraries
def ver(s): return s.split(' (')[0]
def has(k, lib): return lib in ban[k]
print('\n# 3. Library banners: programs carrying each, by group (libraries in 5+ programs)')
libs = collections.Counter(l for k in ban for l in ban[k])
print('library ' + ' '.join(GR) + ' | E+F share  A-D share')
for lib, n in sorted(libs.items(), key=lambda t: (-t[1], t[0])):
    if n < 5: continue
    c = collections.Counter(G[k] for k in ban if lib in ban[k])
    ef = c['E'] + c['F']; ad = n - ef
    print('%-14s %s | %5.0f%% %5.0f%%' % (lib, ' '.join('%3d' % c[x] for x in GR),
        100.0 * ef / (size['E'] + size['F']), 100.0 * ad / (426 - size['E'] - size['F'])))

KEY = ('Shinobi', 'syMalloc', 'syStart', 'syStartCw', 'syStartNm', 'syInt', 'syChain', 'gdFs', 'syHw', 'Ninja', 'KAMUI', 'Audio64')
print('\n# 4. Versions of the key libraries, by group (a program with two versions counts in each)')
for lib in KEY:
    print('\n%s' % lib)
    vs = collections.defaultdict(collections.Counter)
    for k in ban:
        for v in set(map(ver, ban[k].get(lib, []))): vs[v][G[k]] += 1
        if lib not in ban[k]: vs['(none)'][G[k]] += 1
    for v in sorted(vs, key=lambda v: (v == '(none)', v)):
        print('  %-12s %s' % (v, ' '.join('%s %3d' % (x, vs[v][x]) for x in GR)))

print('\n# 5. Programs with no Shinobi banner: what they carry instead')
for x in GR:
    ks = [k for k in G if G[k] == x and 'Shinobi' not in ban[k]]
    print('%s %d' % (x, len(ks)))
    for k in sorted(ks):
        g = games[k]
        print('   %-5s %-2s %-14s %-40s %s' % (tracks(g), g['region'], g['product'], g['title'][:40], ', '.join(sorted(ban[k]))[:150] or '(no banners)'))

print('\n# 6. Groups E and F, each program: Shinobi / syMalloc / syStart(+Cw,Nm) / syInt / gdFs, and what failed')
for x in 'EF':
    print('\n%s' % x)
    for k in sorted((k for k in G if G[k] == x), key=lambda k: games[k]['title']):
        g = games[k]; b = ban[k]; ga = on[k]['gates']
        def v(l): return '/'.join(sorted(set(map(ver, b.get(l, []))))) or '-'
        st = v('syStart') if 'syStart' in b else ('Cw ' + v('syStartCw') if 'syStartCw' in b else ('Nm ' + v('syStartNm') if 'syStartNm' in b else '-'))
        why = 'sci=%s' % ga['sci'] if x == 'F' else 'heap=%s call=%d release=%d' % (ga['heap'], ga['call'], ga['release'])
        print('  %-5s %-2s %-14s %-36s Shinobi %-6s syMalloc %-6s syStart %-8s syInt %-6s gdFs %-6s %-8s %s' % (
            tracks(g), g['region'], g['product'], g['title'][:36], v('Shinobi'), v('syMalloc'), st, v('syInt'), v('gdFs'), driver(g), why))

print('\n# 7. Cross-counts: each group-E and group-F failure by library version')
for x, lib in (('E', 'syMalloc'), ('E', 'Shinobi'), ('E', 'syInt'), ('E', 'syStart'), ('F', 'Shinobi'), ('F', 'syInt')):
    c = collections.defaultdict(collections.Counter)
    for k in G:
        if G[k] != x: continue
        ga = on[k]['gates']
        why = 'sci=%s' % ga['sci'] if x == 'F' else 'heap=%s call=%d release=%d' % (ga['heap'], ga['call'], ga['release'])
        c[why]['/'.join(sorted(set(map(ver, ban[k].get(lib, []))))) or '(none)'] += 1
    print('\n%s by %s version' % (x, lib))
    for why in sorted(c):
        print('  %-26s %s' % (why, ', '.join('%s %d' % t for t in sorted(c[why].items()))))

print('\n# 8. Every disc of groups A to D, by group (E and F are in section 6)')
for x in 'ABCD':
    print('\n%s' % x)
    for k in sorted((k for k in G if G[k] == x), key=lambda k: games[k]['title']):
        g = games[k]
        print('  %-5s %-2s %-14s %-44s %-8s (4 Dec: %s)' % (tracks(g), g['region'], g['product'], g['title'][:44], driver(g), on[k]['plan']))
