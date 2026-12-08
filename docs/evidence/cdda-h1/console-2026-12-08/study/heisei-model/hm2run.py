import sys
import os; sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from hm2 import run, fmt
print('target: cut/s 56.7 full/s 14.9 rr/s 10.14 reb% 8.49 dry/min 31.2 ms/dry <=122 vis 3.38 cut/rr 5.6')
for cmd in (3.5, 6.0, 10.0):
    for phase in (500.0, 5000.0, 11000.0):
        for xp in (0.0, 0.2, 0.4):
            kw = dict(cmd_us=cmd, mask_us=min(3.0, cmd - 0.5), phase_us=phase, jitter_us=1000.0, extra_p=xp, extra_n=256 if xp else 0)
            print('train 256 x %4.1fus (%.2f ms) phase %5.0f extra %.1f:' % (cmd, 256 * cmd / 1000, phase, xp), fmt(run(**kw)))
            sys.stdout.flush()
