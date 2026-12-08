import sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from hm import run, fmt
W = dict(rule='wait', wait_us=2048 * 1.28)
def fit(ring, shape, target=10.14, lo=2.0, hi=3000.0, steps=10):
    for _ in range(steps):
        mid = (lo * hi) ** 0.5
        r = run(ring, seeds=(11, 12), seconds=300.0, rate=mid, **W, **shape)
        if r['loose_s'] < target: lo = mid
        else: hi = mid
    return (lo * hi) ** 0.5
SHAPES = [
    ('singles only', dict(single=1.0)),
    ('pairs, 30us apart', dict(single=0.0, mean_n=0.01)),
    ('mean 2+2, 30us apart', dict(mean_n=2.0)),
    ('mean 6+2, 30us apart', dict(mean_n=6.0)),
    ('mean 20+2, 30us apart', dict(mean_n=20.0)),
    ('mean 6+2, 300us apart', dict(mean_n=6.0, cmd_us=300.0)),
    ('mean 10+2, 300us apart', dict(mean_n=10.0, cmd_us=300.0)),
    ('mean 20+2, 150us apart', dict(mean_n=20.0, cmd_us=150.0)),
    ('mean 40+2, 100us apart', dict(mean_n=40.0, cmd_us=100.0)),
    ('mean 10+2, 600us apart', dict(mean_n=10.0, cmd_us=600.0)),
]
if __name__ == '__main__':
    which = sys.argv[1:] or [s[0] for s in SHAPES]
    print('target (Heisei slot 005, per s of music): cut/s 56.7 full/s 14.9 rr/s 10.14 reb% 8.49 dry/min 31.2 ms/dry <=122 vis 3.38 cut/rr 5.6')
    for label, shape in SHAPES:
        if label not in which: continue
        rate = fit('m2', shape)
        print('%-26s rate %6.1f/s' % (label, rate)); sys.stdout.flush()
        for ring in ('m2', 'a64', 'm1'):
            print('   %-4s' % ring, fmt(run(ring, seeds=(1, 2, 3), seconds=600.0, rate=rate, **W, **shape))); sys.stdout.flush()
