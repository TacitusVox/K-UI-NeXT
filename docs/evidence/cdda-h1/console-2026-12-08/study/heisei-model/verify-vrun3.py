import sys, os, time
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import hm2
for ph in (3000.0, 5000.0):
    k=dict(cmd_us=6.0, mask_us=3.0, phase_us=ph, jitter_us=1000.0, extra_p=0.45, extra_n=256)
    r=hm2.run(ring='m2', seeds=(11,12), seconds=300.0, **k)
    print('phase %5.0f %s' % (ph, hm2.fmt(r))); sys.stdout.flush()
