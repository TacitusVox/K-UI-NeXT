#!/usr/bin/env python3
"""Rates from the decoded 11 December report of reader e6a7c70c3103 (slots 000 to 002).
Reads ../cdda-sci-route-rebind-round-1/console-2026-12-11/report-decoded.txt; prints counts.txt."""
import os, re
HERE = os.path.dirname(os.path.abspath(__file__))
SRC = os.path.join(HERE, '..', 'cdda-sci-route-rebind-round-1', 'console-2026-12-11', 'report-decoded.txt')
text = open(SRC).read()
slots = re.split(r'==== SLOT (\d+) PART 0 ====', text)[1:]
def num(pat, s, k=1, f=float):
    m = re.search(pat, s); return f(m.group(k)) if m else None
print('slot title                     timer  music_s  rr  rr/s  cut  cut/s  cut/rr  room/s  rebuilt%  pio  wait  pio-rr  key-ons  dry  dry/min  pio_ms  ms/pio')
for i in range(0, len(slots), 2):
    n, s = slots[i], slots[i + 1]
    music = num(r'\(([\d.]+) s of music\)', s)
    if not music: continue
    title = num(r'TITLE (.*)', s, f=str)[:24]
    rr = num(r'(\d+) read again', s, f=int); pio = num(r'(\d+) by programmed', s, f=int)
    wait = num(r'(\d+) visits left one waiting', s, f=int)
    cut = num(r'overruns inside a run (\d+)', s, f=int); room = num(r'want of room (\d+)', s, f=int)
    blocks = num(r'the card: (\d+) blocks', s, f=int); reb = num(r'\((\d+) rebuilt', s, f=int)
    keys = num(r'(\d+) key-ons', s, f=int); dry = num(r'rings run dry (\d+) in', s, f=int)
    pms = num(r'programmed reads ([\d.]+) ms', s)
    timer = 'with' if num(r'(\d+) streams begun with a spare', s, f=int) else 'none'
    print('%-4s %-24s %5s %8.1f %4d %5.2f %4d %6.2f %7.2f %7.2f %9.2f %4d %5d %7d %8d %4d %8.2f %7.2f %6.3f' % (
        n, title, timer, music, rr, rr / music, cut, cut / music, cut / rr, room / music, 100.0 * reb / blocks,
        pio, wait, pio - rr, keys, dry, 60.0 * dry / music, pms, pms / pio))
