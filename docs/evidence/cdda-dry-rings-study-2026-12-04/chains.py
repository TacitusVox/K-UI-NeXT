#!/usr/bin/env python3
"""How the model's re-reads follow one another, and what stands before a ring run dry.

A re-read found at heartbeat k leaves heartbeat k+1 without a block and k+2 with one (the block read by
programmed transfers, behind which the new stream begins), so the next re-read can be found at k+3 at the
earliest: "back to back". A run is re-reads each at most 4 heartbeats behind the one before."""
import argparse, sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import sim, tables

def trace(**kw):
    a = argparse.Namespace(**dict(tables.DEFAULTS, **kw))
    s = sim.Sim(a); t = 0.0; end = a.seconds * 1e6; k = 0; loose = []; dry = []
    while t < end:
        T = k * sim.HB
        trains = s.gen_events(max(t, 0.0), T) if T > t else []
        s.game(t, T, trains)
        l0, d0 = s.n['loose'], s.n['dry']
        t = s.heartbeat(T)
        if s.n['loose'] > l0: loose.append(k)
        if s.n['dry'] > d0: dry.append(k)
        k += 1
    return s, loose, dry, k

def stats(label, **kw):
    tot = dict(rr=0, b2b=0, runs=[], before=[], hb=0, dry=0)
    for seed in (1, 2, 3):
        s, loose, dry, k = trace(seed=seed, **kw)
        tot['rr'] += len(loose); tot['hb'] += k; tot['dry'] += len(dry)
        run = 1
        for i in range(1, len(loose)):
            gap = loose[i] - loose[i - 1]
            if gap <= 3: tot['b2b'] += 1
            if gap <= 4: run += 1
            else: tot['runs'].append(run); run = 1
        if loose: tot['runs'].append(run)
        j = 0
        for d in dry:
            n = sum(1 for x in loose if d - 15 <= x < d)
            tot['before'].append(n)
    runs = tot['runs']; sec = tot['hb'] / 60.0
    long_share = sum(r for r in runs if r >= 4) / max(1, sum(runs))
    print('%-58s rr/s %5.2f  back to back %4.1f%%  runs: mean %.2f, longest %d, re-reads in runs of 4 and more %4.1f%%  dry/min %5.2f'
          % (label, tot['rr'] / sec, 100.0 * tot['b2b'] / max(1, tot['rr']), sum(runs) / max(1, len(runs)), max(runs or [0]),
             100.0 * long_share, 60.0 * tot['dry'] / sec)
          + ('  re-reads in the 15 heartbeats before a dry ring: mean %.1f, least %d' % (
              sum(tot['before']) / len(tot['before']), min(tot['before'])) if tot['before'] else ''))

def main():
    print('3 seeds of 1200 s each (sim.py, tables.py defaults).')
    stats('now, 123 trains/s of mean 2+2 commands (the fit)')
    stats('wait 2048, the same load', rule='wait')
    stats('now, 75 trains/s', rate=75.0)
    stats('now, 100 trains/s', rate=100.0)
    stats('now, 150 trains/s', rate=150.0)
    stats('now, one train 12 ms behind every heartbeat', model='frame', rate=0.0, phase_us=12000.0, mean_n=8.0)
    stats('now, one train 6 ms behind every 6th heartbeat', model='frame', rate=0.0, frames=6, phase_us=6000.0, mean_n=8.0)
    stats('now, one train 3 ms behind every 6th heartbeat', model='frame', rate=0.0, frames=6, phase_us=3000.0, mean_n=8.0)

if __name__ == '__main__':
    main()
