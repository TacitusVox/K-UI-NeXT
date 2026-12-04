#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""The 426 regular games with CD audio tracks of the corpus of 20 November
2026, sorted by what stands between each disc and its music on the CD music
reader with Virtual VMU Off (docs/cdda-coverage-plan.md).

usage: python3 -I coverage.py games.json gates.json > coverage.txt

Reads the two metadata tables of docs/evidence/cd-audio-corpus-2026-11-20
only: no game bytes. The groups are host readings of the bundle run's
structural gates, necessary and not sufficient; RESULT is the owner's console
where a disc has one. Counts are discs: regional copies count separately."""
import collections
import json
import sys

GROUPS = [
    ('A', 'K-UI offers the CD music reader today (every gate of the worker passes)'),
    ('B', 'only the exit check fails'),
    ('C', "the worker's memory is not placed (the pool covers the program, or is too small)"),
    ('D', 'no controller hook: the music has no heartbeat'),
    ('E', 'the heap family or its start-up call is not found: no memory for a worker'),
    ('F', 'no card-interrupt family: no New reader at all'),
]
# The owner's console, by corpus id (docs/cdda-background-test-84.md to -102.md).
RESULT = {
    '859-T-17713N-POD-SPEEDZONE': 'PLAYS (Test 102)',
    '155-MK-51049-CHUCHU-ROCKET': 'PLAYS (Test 102)',
    '651-T3101N-THE-KING-OF-FIGHTERS-DREAM-MATCH-1999': 'PLAYS (Test 102)',
    '764-T1402N-MR-DRILLER': 'PLAYS (Test 102)',
    '828-T18701M-TETSUMAN-MENKYOKAIDEN': 'PLAYS (Test 102)',
    '1082-HDR-0054-SEGAGT-HOMOLOGATION-SPECIAL': 'PLAYS (Test 102)',
    '1354-MK-5102050-TOY-COMMANDER': 'PLAYS (Test 102; AUDIO64, its two slots reserved)',
    '1355-MK-57020-TOY-COMMANDER': 'own adapter today (K-UI route)',
    '681-T12501D-50-MDK2': 'own adapter (hands every channel out in turn)',
    '682-T12502N-MDK2': 'own adapter (hands every channel out in turn)',
    '067-T40217N-BANGAI-O': 'SILENT: no two stream ports free (Tests 84, 88)',
    '607-T41201M-JETCOASTER-DREAM2': 'SILENT: no two stream ports free (Test 89)',
    '705-MK-51050-MAKEN-X': 'asked for no CD music where played (Test 88)',
    '1111-T-8106N-SHADOWMAN': 'made no CD play (Test 93)',
    '240-T14305M-NASUBI-NO-HEYA': 'played 1.5 s, the game slow (Test 88; open)',
    '944-MK-5106150-QUAKE-3-ARENA': 'RESTARTS: its own loader overwrites the reader (Test 89)',
    '833-T36805D-61-THE-NOMAD-SOUL': 'no CD command: its program holds no play reference (Test 84)',
    '1090-MK-51146-SEGA-SMASH-PACK-VOLUME-1': 'runs on the Smash modules',
    '921-HDR-0091-PROYAKYU-TEAM-DE-ASOBOU-NET': "refused by K-UI's pool rule",
    '926-HDR-0173-PUROYAKYUU-TIMU-WO-TUKUROU-AND-ASOBOU': "refused by K-UI's pool rule",
    '1356-MK-5114950-TOY-RACER': 'refused before launch (4 December 2026)',
    '1324-T40202N-TOKYO-XTREME-RACER': 'black screen with the lease: its pool has 272 bytes to spare',
    # The sweep of 4 December 2026 on Test 102's file
    # (docs/evidence/cdda-background-test-102/console-2026-12-04-sweep).
    '427-T3001N-F1-WORLD-GRAND-PRIX': 'PLAYS (Test 102, sweep)',
    '428-T3002M-50-F1-WORLD-GRAND-PRIX-II': 'PLAYS (Test 102, sweep)',
    '603-T-43401M-JAH-MONG': 'PLAYS (Test 102, sweep)',
    '1481-T43301M-ZUSAR-VASAR': 'PLAYS (Test 102, sweep)',
    '161-T15128N-COASTER-WORKS': 'SILENT: no two stream ports free (sweep)',
    '653-T14306M-KITAHE-PHOTO-MEMORIES': 'asked for no CD music where played; a screen fault, open (sweep)',
    # The four below fail the same with CD music Off (the owner's second note):
    # not the CD music reader's doing.
    '268-6107140-DREAMCAST-MAGAGINE-GD-VOL1': 'STOPS when its menu starts a game, CD music On or Off: a disc of several programs (sweep)',
    '354-8320011-50-DREAMON-4': 'FAILS when its menu starts a game, CD music On or Off: a disc of several programs (sweep)',
    '484-51034-DREAMCAST-GENERATOR': 'RESTARTS the console, CD music On or Off: a disc of several programs (sweep)',
    '865-T2102M-PANZER-FRONT': 'black screen after the bootstrap, CD music On or Off (sweep; open)',
    '1217-T41704N-SPECOPS-OMEGA-SQUAD': 'launched, no report saved, no word on it yet (sweep)',
}


def family(game):
    names = set(i['family'] for i in game.get('driver_instances') or [])
    if not names and game.get('driver_family'):
        names = {game['driver_family']}
    if any('AICADRV' in n for n in names):
        return 'AICADRV'
    return '+'.join(sorted(names)).replace('CUSTOM-VISUALCONCEPTS', 'VISUAL CONCEPTS') or 'none'


def tracks(game):
    if game['hd_audio_tracks'] == 1 and game['hd_audio_sectors'] <= 1000:
        return 'short'
    return '4+' if game['hd_audio_tracks'] >= 4 else '1-3'


def group(gate):
    maple = gate['driver'] == 1 and gate['layout']
    heap = gate['heap'] == 1 and gate['initializer_slot'] and gate['initializer_call']
    exits = gate['exits'] and gate['guarded_exits']
    if gate['class'] == 'vmu_and_new':
        return 'A'
    if gate['sdk_sci_family'] != 1:
        return 'F'
    if not heap:
        return 'E'
    if not maple:
        return 'D'
    if not gate['placement_384k']:
        return 'C'
    assert not exits
    return 'B'


def main(games_path, gates_path):
    games = json.load(open(games_path))
    gates = {g['id']: g for g in json.load(open(gates_path))['games']}
    rows = [(group(gates[g['id']]), tracks(g), family(g), g) for g in games]
    count = collections.Counter((r[0], r[1]) for r in rows)
    print('Discs by group and by CD audio tracks in the high-density area')
    print('(4+: four or more; 1-3: fewer, not one short track; short: one track of at most 1,000 sectors)')
    print()
    print('%-5s %6s %6s %6s %6s  %s' % ('group', '4+', '1-3', 'short', 'all', 'what stands in the way'))
    for key, text in GROUPS:
        n = [count[(key, t)] for t in ('4+', '1-3', 'short')]
        print('%-5s %6d %6d %6d %6d  %s' % (key, n[0], n[1], n[2], sum(n), text))
    n = [sum(count[(k, t)] for k, _ in GROUPS) for t in ('4+', '1-3', 'short')]
    print('%-5s %6d %6d %6d %6d' % ('all', n[0], n[1], n[2], sum(n)))
    print()
    fams = ['MANATEE', 'AUDIO64', 'AUDIO64+MANATEE', 'AICADRV', 'VISUAL CONCEPTS']
    byfam = collections.Counter((r[0], r[2]) for r in rows)
    print('%-5s %s' % ('group', '  '.join('%15s' % f for f in fams)))
    for key, _ in GROUPS:
        print('%-5s %s' % (key, '  '.join('%15d' % byfam[(key, f)] for f in fams)))
    assert sum(byfam.values()) == len(rows) == 426
    hybrid = [r for r in rows if any(i.get('variant') for i in r[3].get('driver_instances') or [])]
    print()
    print('Discs that carry an AUDIO64 MIDI/DA hybrid build: %d (%s)' % (
        len(hybrid), ', '.join('%s %d' % kv for kv in sorted(collections.Counter(r[0] for r in hybrid).items()))))
    order = {'4+': 0, '1-3': 1, 'short': 2}
    for key, text in GROUPS:
        print()
        print('== %s: %s' % (key, text))
        mine = [r for r in rows if r[0] == key]
        mine.sort(key=lambda r: (order[r[1]], r[3]['title'], r[3]['region'], r[3]['product']))
        for _, t, fam, g in mine:
            result = RESULT.get(g['id'], '')
            print('%-5s %3d %-16s %-3s %-12s %-46s %s' % (
                t, g['hd_audio_tracks'], fam, g['region'], g['product'], g['title'][:46], result))
    missing = set(RESULT) - set(g['id'] for g in games)
    assert not missing, missing


if __name__ == '__main__':
    main(sys.argv[1], sys.argv[2])
