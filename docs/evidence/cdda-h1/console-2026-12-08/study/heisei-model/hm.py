import sys, os, argparse, time
sys.path.insert(0, os.path.join(os.path.dirname(os.path.abspath(__file__)), 'model'))
import sim, tables
RINGS = {'m2': (7823, 4064, 8128), 'a64': (9871, 4410, 12224), 'm1': (11919, 4410, 12224)}
def setring(name):
    sim.MOST, sim.PRIME, sim.RINGF = RINGS[name]
def run(ring, seeds=(1,2,3), seconds=600.0, **kw):
    setring(ring)
    rs = []
    for seed in seeds:
        a = argparse.Namespace(**dict(tables.DEFAULTS, seed=seed, seconds=seconds, **kw))
        rs.append(sim.Sim(a).run())
    keys = tables.KEYS + ('events_s', 'blocks_hb', 'music', 'sec')
    out = {k: sum(r[k] for r in rs) / len(rs) for k in keys}
    out['dry_lo'] = min(r['dry_min'] for r in rs); out['dry_hi'] = max(r['dry_min'] for r in rs)
    return out
def fmt(r):
    return 'cut/s %5.1f full/s %5.1f rr/s %5.2f reb%% %5.2f dry/min %6.2f (%5.2f..%5.2f) ms/dry %4.0f vis %4.2f cut/rr %5.1f ev/s %5.0f' % (
        r['cuts_s'], r['fulls_s'], r['loose_s'], r['rebuilt_pct'], r['dry_min'], r['dry_lo'], r['dry_hi'], r['silent_each'], r['visits_hb'], r['cuts_per_loose'], r['events_s'])
if __name__ == '__main__':
    t = time.time()
    # check: the study's row "mean 10+2, 300 us apart" at 223/s, wait 2048 ticks, AUDIO64 ring
    print('a64', fmt(run('a64', seeds=(1,2,3), seconds=1200.0, rule='wait', wait_us=2048*1.28, rate=223, mean_n=10.0, cmd_us=300.0)))
    print('time %.1f s' % (time.time() - t))
