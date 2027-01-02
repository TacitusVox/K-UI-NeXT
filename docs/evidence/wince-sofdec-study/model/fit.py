# SPDX-License-Identifier: GPL-3.0-only
"""fit.py RUNDIR   the loss chances that come nearest to Surfer 4's own counts for its three movies [console], by replay.py.
RUNDIR: a run made with KSIM_POLLS=1, which records every repeated read of sound memory."""
import itertools
import sys
from multiprocessing import Pool
import replay

WANT = {'Mattel': (67.9, 56.4), 'Krome': (47.0, 46.5), 'Intro': (41.5, 46.9)}     # lost per 1,000 blocks, % at half speed
SLOWLOSS = .395                                                                   # share of the losses at half speed, whole run


def one(v):
    pf, ps, yf, ys, xf, xs = v
    runs = [replay.replay(DATA, pf, ps, yf, ys, seed=s, xf=xf, xs=xs) for s in (1, 2)]
    err, row = 0, []
    for k, (a, b) in WANT.items():
        p, s, h = [sum(r[k][f] for r in runs) / 2 for f in ('per1000', 'slow', 'slowshare')]
        err += ((p - a) / a) ** 2 + ((s - b) / b) ** 2 + (((h - SLOWLOSS) / SLOWLOSS) ** 2) / 3
        row.append((round(p, 1), round(s, 1), round(h, 2)))
    return err, v, row


if __name__ == '__main__':
    DATA = replay.load(sys.argv[1])
    grid = list(itertools.product([1., .5], [.05, .1, .15], [0., 1.], [0., .3, 1.], [0., 30., 60., 90.], [0., 15., 30.]))
    with Pool(4) as pool:
        out = sorted(pool.map(one, grid, chunksize=8), key=lambda x: x[0])
    print('error, (PF PS YF YS XF XS), per movie (lost per 1,000, % slow, share of losses at half speed)')
    for o in out[:14]:
        print(round(o[0], 3), o[1], o[2])
