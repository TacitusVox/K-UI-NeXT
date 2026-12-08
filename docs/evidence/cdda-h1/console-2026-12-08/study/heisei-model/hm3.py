import sys, os
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from hm2 import run, fmt
T = dict(cuts_s=56.7, loose_s=10.14, rebuilt_pct=8.49, fulls_s=14.9, dry_min=31.2, cuts_per_loose=5.6)
def dist(r):
    return sum(abs(r[k] - v) / v for k, v in T.items())
print('target: cut/s 56.7 full/s 14.9 rr/s 10.14 reb% 8.49 dry/min 31.2 ms/dry <=122 vis 3.38 cut/rr 5.6')
print('A. fit, MANATEE 2 ring (lead 177 ms), Test 101 rule (wait 2048 ticks): a train of 256 reads 6 us apart behind each')
print('   heartbeat (phase 0.5 ms + up to 1 ms), run on by 256 more reads in a share p of frames')
best = None
for phase in (500.0, 1500.0, 3000.0):
    for xp in (0.4, 0.45, 0.5, 0.55, 0.6):
        kw = dict(cmd_us=6.0, mask_us=3.0, phase_us=phase, jitter_us=1000.0, extra_p=xp, extra_n=256)
        r = run(**kw)
        print('  phase %5.0f p %.2f:' % (phase, xp), fmt(r), ' d=%.2f' % dist(r)); sys.stdout.flush()
        if best is None or dist(r) < best[0]: best = (dist(r), kw)
kw = best[1]
print('best', kw)
print('B. the same load on each ring (5 seeds x 300 s)')
for ring, label in (('m2', 'MANATEE 2, 8128 frames, lead 177 ms'), ('a64', 'AUDIO64, 12224-2048, lead 224 ms'), ('m1', 'MANATEE 1, 12224 frames, lead 270 ms')):
    print('  %-38s' % label, fmt(run(ring=ring, seeds=(1, 2, 3, 4, 5), **kw))); sys.stdout.flush()
print('C. fix options on the MANATEE 2 ring, same load (5 seeds x 300 s)')
opts = [('Test 101 rule as delivered', {}),
        ('wait 4096 ticks (5.24 ms)', dict(wait_us=4096 * 1.28)),
        ('wait 8192 ticks (10.5 ms)', dict(wait_us=8192 * 1.28)),
        ('keep the whole blocks behind a bad one', dict(keep=True)),
        ('no run from 0 to 7 ms behind a heartbeat', dict(quiet_from=0.0, quiet_to=7000.0)),
        ('no run from 0 to 5 ms behind a heartbeat', dict(quiet_from=0.0, quiet_to=5000.0)),
        ('keep + wait 4096', dict(keep=True, wait_us=4096 * 1.28))]
for label, o in opts:
    kk = dict(kw); kk.update(o)
    print('  %-42s' % label, fmt(run(seeds=(1, 2, 3, 4, 5), **kk))); sys.stdout.flush()
print('  %-42s' % 'larger ring: AUDIO64 lead (224 ms)', fmt(run(ring='a64', seeds=(1, 2, 3, 4, 5), **kw)))
print('  %-42s' % 'larger ring: 270 ms lead', fmt(run(ring='m1', seeds=(1, 2, 3, 4, 5), **kw)))
print('D. the fixes against a light random load (pairs of commands 123/s, Test 100 fit), AUDIO64 ring')
light = dict(model='poisson', rate=123.0, single=0.0, mean_n=0.01, cmd_us=30.0, mask_us=15.0, read_us=3.0)
for label, o in opts:
    kk = dict(light); kk.update(o)
    print('  %-42s' % label, fmt(run(ring='a64', seeds=(1, 2, 3), **kk))); sys.stdout.flush()
