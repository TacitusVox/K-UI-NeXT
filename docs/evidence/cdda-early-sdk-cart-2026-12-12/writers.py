#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""CART diagnosis: who writes each changed word. For every program of set.jsonl whose live image differs from its
file inside the route's parts, the start-up model is run again to the start-up call with a watch (EMU_WATCH, two
words a run) on each of those words; for CART (455) and Super Speed Racing (1280), on every changed word of the
extent. Prints, per word: the file's word, the live word, how many writes before the call, and the first writer's
pc (for a store in a branch's delay slot, the branch's pc).
usage: writers.py GAMES EMU SET_JSONL"""
import sys, os, json, subprocess
G, EMU, setfile = sys.argv[1:4]
for l in open(setfile):
    r = json.loads(l)
    if not r['reached'] or not r['route'].get('differs_in_route_parts'):
        continue
    words = r['route']['differs'] if r['id'].split('-')[0] in ('455', '1280') else r['route']['differs_in_route_parts']
    ip = os.path.join(G, r['id'], 'IP.BIN'); name = open(ip, 'rb').read(0x70)[0x60:0x70].decode().strip()
    prog = os.path.join(G, r['id'], name)
    steps = None
    for b in range(0, len(words), 2):
        pair = words[b:b + 2]
        e = subprocess.run([EMU, ip, prog, '400000000', r['call']['at']], capture_output=True, text=True,
                           env=dict(os.environ, EMU_WATCH=','.join(w[0] for w in pair)))
        wl = json.loads([x for x in e.stderr.splitlines() if x.startswith('{"watch"')][-1])
        for w, s in zip(pair, wl['watch']):
            print('%-40s %s file %s live %s writes %d first pc %s' % (
                r['id'][:40], w[0], w[1], w[2], s['writes_before_first_break'], s['first_pc']))
