#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""play_callers.py over every disc with four or more CD tracks.

usage: B2_CORPUS=<unpacked bundle> python3 -I survey.py > survey.tsv

One line per disc: how many places in its start program ask for a CD track
(by track, by sector), pause one, or "not reached" when the program does
not use the library form the search knows. "open" counts the calls of the
drive whose command number is not a constant, which the search cannot
judge. "heard" is yes when the disc is not in the per-game triage's table
of discs not yet heard (19 December).
The control for the search: a disc whose music the owner has heard must
show at least one such place, or be a launcher that starts another file.
"""
import csv
import os
import re
import sys

sys.dont_write_bytecode = True
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import play_callers  # noqa: E402

DOCS = os.environ.get('STUDY_DOCS') or os.path.dirname(os.path.dirname(HERE))
TRIAGE = os.path.join(DOCS, 'evidence/cdda-per-game-triage/outputs')


def rows(name):
    with open(os.path.join(TRIAGE, name), newline='') as f:
        return list(csv.DictReader(f, delimiter='\t'))


def main():
    games = os.path.join(os.environ['B2_CORPUS'], 'games')
    waiting = {r['id'] for r in rows('triage.tsv')}
    print('id\ttitle\tregion\tcd_tracks\theard\tlibrary\tby_track\tby_sector'
          '\tpause\tcarry_on\topen')
    for r in rows('soundtrack.tsv'):
        folder = os.path.join(games, r['id'])
        info = open(os.path.join(folder, 'startup-info.json')).read()
        boot = re.search(r'"boot_path"\s*:\s*"([^"]+)"', info).group(1)
        p = play_callers.Program(os.path.join(folder, *boot.split('/')))
        m = re.search(rb'gdFs Ver ([0-9.]+)', p.data)
        found = play_callers.study(p)
        uses = play_callers.play_uses(found)
        cells = ['not reached'] * 4 if uses is None else [
            str(len(uses[c])) for c in (20, 21, 22, 23)]
        cells.append(str(len(found['commands'].get(None, []))))
        print('\t'.join([r['id'].split('-')[0], r['title'], r['region'],
                         r['hd_tracks'], 'no' if r['id'] in waiting else 'yes',
                         m.group(1).decode() if m else '-'] + cells),
              flush=True)


if __name__ == '__main__':
    main()
