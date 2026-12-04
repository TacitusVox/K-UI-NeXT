#!/usr/bin/env python3
"""Run the dry-ring model's tables (sim.py) with fixed seeds. Prints the mean over the seeds of each figure,
and for the dry rings a minute also the least and the most of the seeds."""
import argparse, sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import sim

DEFAULTS = dict(rule='now', wait_us=2621.44, model='poisson', rate=123.0, single=0.05, mean_n=2.0, cmd_us=30.0,
                mask_us=15.0, read_us=3.0, serve_us=30.0, isr_us=50.0, arm_us=5.0, chip_us=20.0, out_us=120.0, visit_us=20.0,
                block_us=170.0, longest_us=520.0, slice_us=60.0, pio_us=1220.0, frames=1, busy=1.0, phase_us=3000.0,
                jitter_us=0.0, burst=1, gap_us=0.0, seconds=1200.0, seed=1)
SEEDS = (1, 2, 3, 4, 5)
KEYS = ('cuts_s', 'fulls_s', 'loose_s', 'rebuilt_pct', 'dry_min', 'silent_each', 'visits_hb', 'dead_pct', 'cuts_per_loose')

def run(**kw):
    rs = []
    for seed in SEEDS:
        a = argparse.Namespace(**dict(DEFAULTS, seed=seed, **kw))
        rs.append(sim.Sim(a).run())
    out = {k: sum(r[k] for r in rs) / len(rs) for k in KEYS}
    out['dry_lo'] = min(r['dry_min'] for r in rs); out['dry_hi'] = max(r['dry_min'] for r in rs)
    return out

def row(label, r):
    print('%-44s %6.1f %6.1f %6.2f %6.2f %7.2f (%5.2f..%5.2f) %6.0f %5.2f %5.1f %6.1f' % (
        label, r['cuts_s'], r['fulls_s'], r['loose_s'], r['rebuilt_pct'], r['dry_min'], r['dry_lo'], r['dry_hi'],
        r['silent_each'], r['visits_hb'], r['dead_pct'], r['cuts_per_loose']))

def head(title):
    print(); print(title)
    print('%-44s %6s %6s %6s %6s %7s %15s %6s %5s %5s %6s' % (
        '', 'cut/s', 'full/s', 'rr/s', 'reb%', 'dry/min', '(seeds)', 'ms/dry', 'vis', 'dead%', 'cut/rr'))

def main():
    print('Model of the CD music card stream and ring (sim.py); %d seeds of %d s each; per second of music.' % (
        len(SEEDS), DEFAULTS['seconds']))
    print('Measured, Test 100 (long run / short run): cut/s 53.2 (short; the long run\'s count is capped), full/s 22.5,')
    print('rr/s 7.76 / 7.42, reb% 7.01 / 6.83, dry/min 9.70 / 5.41, ms/dry about 150 / 130, vis 3.30 / 3.32, dead% 12.9 / 12.4,')
    print('cut/rr 7.17 (short).')
    head('T1. The present rule against Test 100: no game events, and trains of game commands at random times (mean 2+2 commands)')
    row('quiet (no game events)', run(rate=0.0))
    for rate in (110.0, 123.0, 135.0):
        row('now, %d trains/s' % rate, run(rate=rate))
    head('T2. The present rule: re-reads a second against rings run dry a minute')
    for rate in (25.0, 50.0, 75.0, 100.0, 125.0, 150.0, 175.0):
        row('now, %d trains/s' % rate, run(rate=rate))
    head('T3. The rules at the fitted load (123 trains/s, mean 2+2 commands)')
    row('now', run())
    row('hold to the next heartbeat', run(rule='hold'))
    for ticks in (256, 512, 1024, 2048, 3072, 4096, 8192):
        row('wait %d ticks (%.2f ms)' % (ticks, ticks * 1.28e-3), run(rule='wait', wait_us=ticks * 1.28))
    head('T4. One train (mean 8+2 commands) behind every heartbeat at a fixed time, no other events')
    for phase in (300.0, 1000.0, 1500.0, 2500.0, 4000.0, 6000.0, 8000.0, 12000.0):
        for rule in ('now', 'hold', 'wait'):
            row('%s, train %.1f ms behind the heartbeat' % (rule, phase / 1e3),
                run(rule=rule, model='frame', rate=0.0, phase_us=phase, mean_n=8.0))
    head('T5. The game\'s update as a burst: every second heartbeat (30 a second), at a random time in the frame,\n'
         '    N trains (mean 1+2 commands) G apart')
    for burst, gap in ((4, 150.0), (8, 150.0), (8, 400.0), (16, 150.0), (16, 400.0), (8, 800.0), (16, 800.0)):
        kw = dict(model='frame', rate=0.0, frames=2, phase_us=0.0, jitter_us=2e6 / 60.0, burst=burst, gap_us=gap, mean_n=1.0)
        label = '%d trains %d us apart (%.1f ms)' % (burst, gap, (burst - 1) * gap / 1e3)
        row('now: ' + label, run(**kw))
        for ticks in (2048, 4096):
            row('wait %d: ' % ticks + label, run(rule='wait', wait_us=ticks * 1.28, **kw))
    head('T6. Heavier loads of trains at random times')
    for label, kw in (('250 trains/s, mean 2+2', dict(rate=250.0)),
                      ('400 trains/s, mean 2+2', dict(rate=400.0)),
                      ('123 trains/s, mean 42+2 commands (about 3 ms)', dict(mean_n=42.0)),
                      ('123 trains/s, mean 40+2, 100 us apart (4 ms and more)', dict(mean_n=40.0, cmd_us=100.0))):
        row('now: ' + label, run(**kw))
        for ticks in (2048, 4096):
            row('wait %d: ' % ticks + label, run(rule='wait', wait_us=ticks * 1.28, **kw))

if __name__ == '__main__':
    main()
