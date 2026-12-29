import sys, os, argparse, itertools
H = os.path.dirname(os.path.abspath(__file__)); sys.path[:0] = [H, os.path.join(H, '../../cdda-dry-rings-study-2026-12-04')]
import sim3 as sim, tables
RINGS = {'m2': (7823, 4064, 8128), 'a64': (9871, 4410, 12224), 'm1': (11919, 4410, 12224)}
BASE = dict(tables.DEFAULTS, model='frame2', rule='wait', wait_us=2048 * 1.28, rate=0.0, fixed_n=256, extra_p=0.0,
            extra_n=0, cmd_us=3.5, mask_us=3.0, read_us=1.0, keep=False)
def run(ring='m2', seeds=(1, 2, 3), seconds=300.0, **kw):
    sim.MOST, sim.PRIME, sim.RINGF = RINGS[ring]
    rs = []
    for seed in seeds:
        a = argparse.Namespace(**dict(BASE, seed=seed, seconds=seconds, **kw))
        rs.append(sim.Sim(a).run())
    keys = tables.KEYS + ('events_s',)
    out = {k: sum(r[k] for r in rs) / len(rs) for k in keys}
    out['dry_lo'] = min(r['dry_min'] for r in rs); out['dry_hi'] = max(r['dry_min'] for r in rs)
    return out
def fmt(r):
    return 'cut/s %5.1f full/s %5.1f rr/s %5.2f reb%% %5.2f dry/min %6.2f (%5.2f..%5.2f) ms/dry %4.0f vis %4.2f cut/rr %5.1f' % (
        r['cuts_s'], r['fulls_s'], r['loose_s'], r['rebuilt_pct'], r['dry_min'], r['dry_lo'], r['dry_hi'], r['silent_each'], r['visits_hb'], r['cuts_per_loose'])
if __name__ == '__main__':
    print('target: cut/s 56.7 full/s 14.9 rr/s 10.14 reb% 8.49 dry/min 31.2 ms/dry <=122 vis 3.38 cut/rr 5.6')
    for cmd in (3.5, 6.0, 10.0):
        for phase in (500.0, 4000.0, 10000.0):
            for xp in (0.0, 0.15, 0.3):
                kw = dict(cmd_us=cmd, mask_us=min(3.0, cmd - 0.5), phase_us=phase, jitter_us=1000.0, extra_p=xp, extra_n=256 if xp else 0)
                print('train 256 x %4.1fus (%.2f ms) phase %5.0f extra %.2f:' % (cmd, 256 * cmd / 1000, phase, xp), fmt(run(**kw)))
                sys.stdout.flush()
