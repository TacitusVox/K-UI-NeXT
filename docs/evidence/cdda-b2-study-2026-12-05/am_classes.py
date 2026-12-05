#!/usr/bin/env python3
# Study helper (B2): classes of the AUDIO64 programs by who picks the sound ports, from the census JSON of am_census.py.
# The library's picker (amVoiceAllocate) is the call target 4 to 28 bytes before its first error text;
# the target 54 bytes before it is the voice table's initialiser, which amInit calls.
# usage: am_classes.py CENSUS_JSON [--list] [--json OUT]
import sys, json, collections
r = json.load(open(sys.argv[1]))
ENTRY = ('amSoundAllocateVoiceChannel', 'amStreamAllocateVoiceChannels', 'amMidiAllocateSequencePort', 'amMidiAllocateSoundEffectPort')
def game(x, f):
    y = x.get(f); return 0 if not y else y['game']
def picker_game(x):
    y = x.get('amVoiceAllocate')
    if not y: return 0
    return sum(1 for s in y['sites'] if s[3] == 'game' and s[2] != 'word' and y['first_use'] - s[1] <= 28)
def picker_lib(x):
    y = x.get('amVoiceAllocate')
    if not y: return []
    return sorted(set(s[3][4:] for s in y['sites'] if s[3] != 'game' and y['first_use'] - s[1] <= 28))
def cls(x):
    names = set(x['names'])
    if not any(n.startswith('acDigi') for n in names): return 'no library texts'
    lib_pick = picker_game(x) + sum(game(x, f) for f in ENTRY)
    own = game(x, 'acDigiOpen')
    if x.get('amVoiceAllocate') is None:
        return 'own opens (no picker linked)' if own else 'no picker linked, no open found'
    if lib_pick and own: return 'library picker and own opens'
    if lib_pick: return 'library picker'
    if own: return 'own opens (picker linked, not called)'
    return 'picker linked, no caller found'
ORDER = ['library picker', 'library picker and own opens', 'own opens (picker linked, not called)', 'own opens (no picker linked)',
         'picker linked, no caller found', 'no picker linked, no open found', 'no library texts']
A = {i: x for i, x in r.items() if 'AUDIO64' in x['drv']}
t = collections.Counter(); tg = collections.Counter()
for i, x in A.items():
    c = cls(x); t[c] += 1; tg[(x['group'], c)] += 1
print('%d programs on discs that carry AUDIO64' % len(A))
print('%-42s %4s  %s' % ('class', 'all', '  '.join('%3s' % g for g in 'ABCDEF')))
for c in ORDER: print('%-42s %4d  %s' % (c, t[c], '  '.join('%3d' % tg[(g, c)] for g in 'ABCDEF')))
sh = collections.Counter(x.get('picker_shape') for x in A.values() if x.get('picker_shape'))
print('picker shapes: %d in %d programs: %s' % (len(sh), sum(sh.values()), ' '.join('%s:%d' % kv for kv in sh.most_common())))
if '--json' in sys.argv:
    out = {i: dict(group=x['group'], driver=x['drv'], tracks=x['tracks'], title=x['title'], region=x['region'], product=x['product'], bytes=x['bytes'],
                   cls=cls(x), picker_shape=x.get('picker_shape'), picker_game_calls=picker_game(x), picker_library_callers=picker_lib(x),
                   game_calls={f: game(x, f) for f in ENTRY + ('acDigiOpen', 'acDigiPlay', 'acMidiOpen', 'acSystemInit', 'amInit')},
                   picker_at=(x['amVoiceAllocate']['first_use'] if x.get('amVoiceAllocate') else None)) for i, x in sorted(A.items())}
    json.dump(out, open(sys.argv[sys.argv.index('--json') + 1], 'w'), indent=1, sort_keys=True)
if '--list' in sys.argv:
    for c in ORDER:
        print('\n==', c)
        for i, x in sorted(A.items(), key=lambda kv: (kv[1]['group'], kv[1]['title'])):
            if cls(x) != c: continue
            print('  %s %-16s %-5s %-40s %-12s %s picker(game) %d %s open(game) %d midi(game) %d' % (x['group'], x['drv'], x['tracks'], (x['title'] + ' ' + x['region'])[:40], x['product'][:12],
                  x.get('picker_shape') or '-', picker_game(x), ','.join('%s:%d' % (f[2:14], game(x, f)) for f in ENTRY if game(x, f)), game(x, 'acDigiOpen'), game(x, 'acMidiOpen')))
