import sys, os, time
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import hm2
FIT = dict(cmd_us=6.0, mask_us=3.0, phase_us=500.0, jitter_us=1000.0, extra_p=0.45, extra_n=256)
cases = [
 ('B a64 ring', 'a64', {}),
 ('B m1 ring', 'm1', {}),
 ('C keep', 'm2', dict(keep=True)),
 ('C wait 4096', 'm2', dict(wait_us=4096*1.28)),
 ('C quiet 0-5 ms', 'm2', dict(quiet_from=0.0, quiet_to=5000.0)),
 ('ALT every 2nd hb, extra_p .9', 'm2', dict(frames=2, extra_p=0.9)),
 ('ALT phase 1500, extra_p .45', 'm2', dict(phase_us=1500.0)),
]
which = sys.argv[1:] 
for name, ring, kw in cases:
    if which and not any(w in name for w in which): continue
    t=time.time()
    k = dict(FIT); k.update(kw)
    r = hm2.run(ring=ring, seeds=(11, 12), seconds=300.0, **k)
    print('%-30s %s  [%.0fs]' % (name, hm2.fmt(r), time.time()-t)); sys.stdout.flush()
