import sys, os, time
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import hm2
base = dict(mask_us=3.0, phase_us=500.0, jitter_us=1000.0)
for name, kw in (('256 x 10us + 32 more in 45%', dict(cmd_us=10.0, extra_p=0.45, extra_n=32)),
                 ('256 x 10us + 32 more in 45%, wait 4096', dict(cmd_us=10.0, extra_p=0.45, extra_n=32, wait_us=4096*1.28)),
                 ('256 x 6us + 256 more in 45%, 30 Hz-like frames=2 p=.45', dict(cmd_us=6.0, extra_p=0.45, extra_n=256, frames=2))):
    t=time.time(); k=dict(base); k.update(kw)
    r=hm2.run(ring='m2', seeds=(11,12), seconds=300.0, **k)
    print('%-52s %s [%.0fs]' % (name, hm2.fmt(r), time.time()-t)); sys.stdout.flush()
