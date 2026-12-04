#!/usr/bin/env python3
"""For several shapes of the game's command trains: find the rate at which the present rule gives
Test 100's re-reads (7.5 a second), then apply the candidate waits at that rate."""
import argparse, sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import sim, tables

def run(seeds, seconds, **kw):
    rs = []
    for seed in seeds:
        a = argparse.Namespace(**dict(tables.DEFAULTS, seed=seed, seconds=seconds, **kw))
        rs.append(sim.Sim(a).run())
    out = {k: sum(r[k] for r in rs) / len(rs) for k in tables.KEYS}
    out['dry_lo'] = min(r['dry_min'] for r in rs); out['dry_hi'] = max(r['dry_min'] for r in rs)
    return out

def fit(shape, target=7.5):
    lo, hi = 5.0, 2000.0
    for _ in range(11):
        mid = (lo * hi) ** 0.5
        r = run((11, 12), 600.0, rate=mid, **shape)
        if r['loose_s'] < target: lo = mid
        else: hi = mid
    return (lo * hi) ** 0.5

def main():
    print('Shapes of the game\'s command trains, each at the rate where the present rule gives 7.5 re-reads a second')
    print('(sim.py; the fit by 2 seeds of 600 s, the rows by 3 seeds of 1200 s). Columns as in results.txt.')
    tables.head('')
    for label, shape in (('single commands only', dict(single=1.0)),
                         ('pairs (2 commands)', dict(single=0.0, mean_n=0.01)),
                         ('mean 1+2 commands (0.1 ms and more)', dict(mean_n=1.0)),
                         ('mean 2+2 commands', dict(mean_n=2.0)),
                         ('mean 6+2 commands', dict(mean_n=6.0)),
                         ('mean 20+2 commands (about 1.5 ms with the interrupts)', dict(mean_n=20.0)),
                         ('mean 42+2 commands (about 3 ms)', dict(mean_n=42.0)),
                         ('mean 10+2, 300 us apart (3.6 ms)', dict(mean_n=10.0, cmd_us=300.0)),
                         ('mean 40+2, 100 us apart (4.2 ms and more)', dict(mean_n=40.0, cmd_us=100.0)),
                         ('half singles, half mean 2+2', dict(single=0.5, mean_n=2.0)),
                         ('nine in ten singles, the rest mean 2+2', dict(single=0.9, mean_n=2.0))):
        rate = fit(shape)
        print('%s: %.0f trains a second' % (label, rate))
        tables.row('  now', run((1, 2, 3), 1200.0, rate=rate, **shape))
        for ticks in (1024, 2048, 4096):
            tables.row('  wait %d ticks' % ticks, run((1, 2, 3), 1200.0, rule='wait', wait_us=ticks * 1.28, rate=rate, **shape))
        sys.stdout.flush()

if __name__ == '__main__':
    main()
