#!/usr/bin/env python3
"""The Fire Pro model (../cdda-fire-pro-at-once/model/sim3.py, unchanged) with this reader's rules, for Guilty Gear X.
Ring: 12,943 frames of lead (15,296 less 2,048, 241 and 64). At-once rule on, as built (1,147 us, 1,034 us).
  poll : no spare timer (this reader today): the 2.62 ms wait behind a lost byte ends at a heartbeat's card visit only.
  wait : the same wait ended by an interrupt (a spare timer).
Assumed loads, not measured ones. usage: timer_model.py REPOSITORY"""
import sys, os
R = os.path.abspath(sys.argv[1]); E = os.path.join(R, 'docs/evidence')
sys.path[:0] = [os.path.join(E, 'cdda-fire-pro-at-once/model'), os.path.join(E, 'cdda-dry-rings-study-2026-12-04')]
import sim3 as sim, hm4
from multiprocessing import Pool
hm4.RINGS['ggx'] = (12943, 4410, 15296)
_serve = sim.Stream.serve
def serve(s, now, visit):
    if s.sim.a.rule != 'poll': return _serve(s, now, visit)
    if s.state == 'WAIT':
        if visit == 'tick' and now >= s.t_resume: s.arm(now)
        return
    s.sim.a.rule = 'wait'
    try: _serve(s, now, visit)
    finally: s.sim.a.rule = 'poll'
sim.Stream.serve = serve
# The model's game loop wakes a waiting stream by itself: not without a timer.
_game = sim.Sim.game
class NoWake(sim.Stream): pass
def game(s, t0, t1, trains):
    if s.a.rule != 'poll': return _game(s, t0, t1, trains)
    w = s.w
    # t_resume is kept aside while the loop looks for interrupts: a waiting stream shows it none
    class View:
        def __getattr__(v, k):
            x = getattr(w, k)
            return 'POLL' if k == 'state' and x == 'WAIT' else x
        def __setattr__(v, k, x): setattr(w, k, x)
    s.w = View()
    try: return _game(s, t0, t1, trains)
    finally: s.w = w
sim.Sim.game = game
FAST = dict(fast=1147., same=1034., ring='ggx')
def job(a):
    label, rule, sec, seeds, kw = a
    return label, rule, hm4.run(rule=rule, seconds=sec, seeds=seeds, **dict(FAST, **kw))
def table(title, loads, sec, seeds, pool):
    print('\n' + title)
    jobs = [(l, r, sec, seeds, k) for l, k in loads for r in ('poll', 'wait')]
    got = {(l, r): x for l, r, x in pool.map(job, jobs, chunksize=1)}
    print('%-46s | %-37s | %-37s' % ('', 'no timer: cut/s  reread/s  dry/min', 'timer: cut/s  reread/s  dry/min'))
    for l, _ in loads:
        a, b = got[l, 'poll'], got[l, 'wait']
        print('%-46s | %15.1f %9.2f %11.2f | %15.1f %9.2f %11.2f' % (l, a['cuts_s'], a['loose_s'], a['dry_min'], b['cuts_s'], b['loose_s'], b['dry_min']))
    sys.stdout.flush()
if __name__ == '__main__':
    with Pool(4) as p:
        T = dict(mask_us=15., read_us=3.)
        table('1. Trains of sound commands at random times (console: 28.4 cuts/s, 5.0 re-reads/s, 2.6 dry a minute)',
              [('%d trains/s, %d reads, %d us apart' % (r, m, c), dict(T, model='poisson', rate=float(r), single=.3, mean_n=float(m), cmd_us=float(c)))
               for r, m, c in ((50, 2, 30), (100, 2, 30), (200, 2, 30), (100, 4, 120), (200, 4, 120), (350, 4, 120), (100, 2, 700), (200, 2, 700))], 200., (1, 2), p)
        table('2. One train in every frame at a fixed time behind the heartbeat (16 reads, 6 us apart, +0.2 ms)',
              [('%.1f ms behind' % (ph / 1e3), dict(model='frame2', fixed_n=16, cmd_us=6., mask_us=3., phase_us=ph, jitter_us=200.))
               for ph in (300., 1000., 1500., 2000., 2500., 4000., 8000., 12000.)], 100., (1, 2), p)
        table('3. The same, 1.0 ms behind, in only a part of the frames (at random)',
              [('%d%% of the frames' % (100 * b), dict(model='frame2', fixed_n=16, cmd_us=6., mask_us=3., phase_us=1000., jitter_us=200., busy=b))
               for b in (.3, .5, .6, .7, .8, .9)], 200., (1, 2), p)
