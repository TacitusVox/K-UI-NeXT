#!/usr/bin/env python3
"""The dry-ring model (../cdda-dry-rings-study-2026-12-04/sim.py, unchanged) with two rules added
for a stream that has no timer. Nothing here ran on a Dreamcast.

  nowpoll : the present rule without a timer (e6a7c70c3103, mode 0): a cut behind a run of 128
            bytes and more is received on at once; a shorter run waits 82 us doubling to 1.31 ms,
            and that wait ends only at a heartbeat's card visit at or after its time (no
            interrupt ends it: kui_wire_service, wire_waited).
  poll    : the candidate (A): every cut inside a run waits 2048 ticks (2.62 ms), ended only at
            a heartbeat's card visit at or after that time. The existing code with the fixed wait
            set for a stream without a timer too.
The model's own rules stay: now (the ladder with a timer to end its waits), hold, wait (a 2.62 ms
wait ended by an interrupt: Test 101 with a timer, and the shape of candidate (B))."""
import argparse, os, sys
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, '..', 'cdda-dry-rings-study-2026-12-04'))
import sim

_serve = sim.Stream.serve

def serve(s, now, visit):
    rule = s.sim.a.rule
    if rule not in ('nowpoll', 'poll'):
        return _serve(s, now, visit)
    n = s.sim.n
    if s.state == 'RUN':
        s.note_stop(now)
        if not s.pending: return
        kind, at, _ = s.pending; s.pending = None
        lost = at + 1
        s.holes.append(lost); s.head = lost + 1
        run = s.head - 1 - s.run_begin
        cut = kind == 'cut'
        n['cuts' if cut else 'segments'] += 1
        if not cut:
            if run >= sim.GOOD: s.backoff = sim.BACK_MIN
            s.arm(now); return
        if rule == 'poll':
            s.state = 'POLL'; s.t_resume = now + s.sim.a.wait_us; n['waits'] += 1
            return
        if run >= sim.GOOD:
            s.backoff = sim.BACK_MIN; s.arm(now); return
        s.state = 'POLL'; s.t_resume = now + s.backoff; n['waits'] += 1
        if s.backoff < sim.BACK_MAX: s.backoff *= 2
    elif s.state == 'POLL':
        if visit == 'tick' and now >= s.t_resume: s.arm(now)
    elif s.state == 'FULL':
        s.arm(now)

sim.Stream.serve = serve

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
        r['silent_each'], r['visits_hb'], r['dead_pct'], r['cuts_per_loose']), flush=True)

def head(title):
    print(); print(title)
    print('%-44s %6s %6s %6s %6s %7s %15s %6s %5s %5s %6s' % (
        '', 'cut/s', 'full/s', 'rr/s', 'reb%', 'dry/min', '(seeds)', 'ms/dry', 'vis', 'dead%', 'cut/rr'))

RULES = ('nowpoll', 'poll', 'wait')

def main():
    print('The dry-ring model with the no-timer rules; %d seeds of %d s each; per second of music.' % (
        len(SEEDS), DEFAULTS['seconds']))
    print('Console, e6a7c70c3103, 11 December (no timer): Monaco GP (US) cut/s 7.95, rr/s 1.44, reb% 6.83, dry/min 0.64,')
    print('cut/rr 5.5; On-line cut/s 26.2, rr/s 4.81, reb% 6.65, dry/min 6.90, cut/rr 5.45. POD SpeedZone (Test 104, no')
    print('timer): rr/s 0.51, cut/s 1.97, dry 0.')
    head('N1. Trains of 2+2 commands at random times: the present rule without a timer, against the load')
    row('quiet (no game events), nowpoll', run(rule='nowpoll', rate=0.0))
    for rate in (25.0, 50.0, 75.0, 100.0, 123.0):
        row('nowpoll, %d trains/s' % rate, run(rule='nowpoll', rate=rate))
    head('N2. The rules at three random loads')
    for rate in (50.0, 100.0, 123.0):
        for rule in RULES:
            row('%s, %d trains/s' % (rule, rate), run(rule=rule, rate=rate))
    head('N3. One train (mean 8+2 commands) behind every heartbeat at a fixed time, no other events')
    for phase in (300.0, 1000.0, 1500.0, 2500.0, 4000.0, 8000.0, 12000.0):
        for rule in RULES:
            row('%s, train %.1f ms behind' % (rule, phase / 1e3),
                run(rule=rule, model='frame', rate=0.0, phase_us=phase, mean_n=8.0))
    head('N4. A burst every second heartbeat at a random time: 8 trains (mean 1+2) 400 us apart (2.8 ms)')
    kw = dict(model='frame', rate=0.0, frames=2, phase_us=0.0, jitter_us=2e6 / 60.0, burst=8, gap_us=400.0, mean_n=1.0)
    for rule in RULES:
        row(rule, run(rule=rule, **kw))

if __name__ == '__main__':
    main()
