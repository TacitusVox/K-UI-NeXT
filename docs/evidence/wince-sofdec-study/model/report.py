# SPDX-License-Identifier: GPL-3.0-only
"""report.py [-v] RUNDIR ...   per movie: the console's own counters as the model sees them, and what each shortfall found."""
import csv
import statistics as st
import sys
from pathlib import Path

SURFER = [('Mattel', 354192, 3284), ('Krome', 319729, 2349), ('Intro', 322078, 27135)]     # first sector (fad) and length


def load(d):
    ev = []
    for r in csv.reader((Path(d) / 'ksim.csv').open()):
        if r and r[0] != 'us':
            try:
                ev.append((float(r[0]), r[1], int(r[2]), r[3:]))
            except (ValueError, IndexError):
                pass
    return ev


def high(v, p):
    v = sorted(v)
    return v[min(len(v) - 1, int(p * len(v)))] if v else float('nan')


def analyse(d):
    g = Path(d) / 'game.txt'
    clips = SURFER
    if g.exists():
        rows = [line.split() for line in g.read_text().splitlines()]
        clips = [('M%d' % i, int(a, 16), int(b, 16)) for i, (k, a, b) in enumerate(rows) if k == 'movie']
    ev = load(d)
    win = [None] * len(clips)
    for t, e, th, a in ev:
        if e == 'start':
            c = next(i for i, (n, f, l) in enumerate(clips) if f <= int(a[0]) < f + l)
            win[c] = [win[c][0] if win[c] else t, t]
    out = []
    for c, w in enumerate(win):
        if not w:
            continue
        later = [x[0] for x in win if x and x[0] > w[0]]
        E = [x for x in ev if w[0] <= x[0] < (min(later) if later else ev[-1][0])]
        ring = [x for x in E if x[1] == 'ring' and x[3][0] == '4']          # the player's state 4: playing
        if not ring:
            continue
        first, last = ring[0][0], ring[-1][0]
        playing = [x for x in E if first <= x[0] <= last]
        # the console samples the player's late flag and ready count at each new request while it plays
        seen = late = 0
        ready, latest = [], None
        for x in E:
            if x[1] == 'ring':
                latest = x
            if x[1] == 'start' and latest and latest[3][0] == '4' and x[0] >= first:
                seen += 1
                ready.append(int(x[3][6]))
                late += int(latest[3][5]) > 0
        short = [x for x in E if x[1] == 'SHORT' and x[0] <= last]
        done = [x for x in E if x[1] == 'done']
        starts = [x for x in E if x[1] == 'start']
        if len(done) < 2 or len([x for x in playing if x[1] in ('loop', 'feed')]) < 3:
            continue
        a, b = done[0][3], done[-1][3]
        blocks, slow, lost, slowlost = [int(float(b[i])) - int(float(a[i])) for i in (1, 2, 3, 4)]
        span = (w[1] - w[0]) / 1e6
        out.append(dict(
            run=Path(d).name, clip=clips[c][0], span=round(span, 2), play=round((last - first) / 1e6, 2), seen=seen, SHORT=len(short),
            audio_empty=sum(int(x[3][3]) < 2400 for x in short), LATE=late, minready=min(ready) if ready else None,
            per1000=round(1000 * lost / max(1, blocks), 1), slowpct=round(100 * slow / max(1, blocks), 1),
            slowloss=round(slowlost / max(1, lost), 2), cpu=round(100 * (float(b[5]) - float(a[5])) / 1e6 / span, 1),
            pictures=sum(x[1] == 'pic' for x in playing), skipped=sum(x[1] == 'late' for x in playing),
            read=round(st.mean(float(x[3][0]) for x in done) / 1000, 1), wait=round(st.mean(float(x[3][2]) for x in starts[1:]) / 1000, 1),
            wait95=round(high([float(x[3][2]) / 1000 for x in starts[1:]], .95), 1),
            shorts=[(round((x[0] - first) / 1e6, 2),) + tuple(int(v) for v in x[3][1:5]) + (x[3][6], round(float(x[3][7]) / 1000, 1), int(x[3][8]))
                    for x in short[:400]]))
    return out


if __name__ == '__main__':
    for d in [a for a in sys.argv[1:] if a != '-v']:
        for o in analyse(d):
            s = o.pop('shorts')
            print(' '.join('%s=%s' % kv for kv in o.items()))
            if '-v' in sys.argv:
                print('   shortfalls: s, then bytes in the input, video and audio queues, pairs ready, sectors left in the read,')
                print('   ms since it began or ended, bytes in the file ring\n   ', s[:40])
