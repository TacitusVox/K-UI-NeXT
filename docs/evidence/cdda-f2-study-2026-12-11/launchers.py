#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""F-2 study (docs/cdda-f2-handover-spec.md): the launcher-shaped discs and the menu and demo discs, from
inventory_scan.py's output and a stored run of the production launch check (run_all.py's JSON).
Prints ids, titles, file names, sizes, track counts and group letters only.
usage: python3 -I launchers.py INVENTORY.json RUN.json GROUPS_PY_DIR"""
import json, sys
sys.path.insert(0, sys.argv[3])
from groups import group
inv = [r for r in json.load(open(sys.argv[1])) if not r.get('missing')]
run = json.load(open(sys.argv[2]))
grp = lambda r: group(run[r['id']]['gates']) if r['id'] in run else '?'
num = lambda r: r['id'].split('-')[0]
def big(r, n):
    return ', '.join('%s %d' % (c[0], c[1]) for c in r['bin_candidates'][:n])
print('1. Counts over %d file lists' % len(inv))
print('   GINSU.INI in the root: %d; GINXFER.BIN: %d; GINRESET.BIN: %d' % (
    sum(r['ginsu_ini'] for r in inv), sum(r['ginxfer'] for r in inv), sum(r['ginreset'] for r in inv)))
print()
print('2. Launcher shape: GINSU.INI in the root and a boot file under 600,000 bytes')
print('   (id, title, boot bytes, high-density audio tracks, launch check group today, the two largest program-like files)')
for r in sorted(inv, key=lambda r: r['boot_bytes'] or 0):
    if r['ginsu_ini'] and (r['boot_bytes'] or 0) < 600000:
        print('   %-5s %-30s %7d  audio %3d  %s  %s' % (num(r), r['title'][:30], r['boot_bytes'], r['hd_audio_tracks'], grp(r), big(r, 2)))
print()
print('3. GINXFER.BIN in the root and a boot file of 600,000 bytes or more')
print('   (the boot file is the game or a menu; it keeps the transfer program for a browser or for its parts)')
for r in sorted(inv, key=lambda r: r['title']):
    if r['ginxfer'] and (r['boot_bytes'] or 0) >= 600000:
        print('   %-5s %-30s %8d  audio %3d  %s  GINSU.INI %s  program-like files %d' % (
            num(r), r['title'][:30], r['boot_bytes'], r['hd_audio_tracks'], grp(r), 'yes' if r['ginsu_ini'] else 'no ', r['bin_candidate_count']))
print()
print('4. The menu and demo discs of the brief: program-like files of 64 KiB or more (count, the four largest)')
MENU = ['1102', '336', '333', '302', '483', '274', '276', '279', '1421']
for r in sorted(inv, key=lambda r: int(num(r))):
    if num(r) in MENU:
        print('   %-5s %-28s boot %8d  audio %3d  %s  %d: %s' % (
            num(r), r['title'][:28], r['boot_bytes'], r['hd_audio_tracks'], grp(r), r['bin_candidate_count'], big(r, 4)))
