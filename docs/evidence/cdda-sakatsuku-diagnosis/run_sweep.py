# The sweep: sweep.c over every program of the 20 November corpus (read in place), then the tables.
# usage: B2_CORPUS=... python3 -I run_sweep.py SWEEP_BINARY NEW_END CDDA_END OUT_JSON
import os, sys, json, subprocess
HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, os.path.join(HERE, '..', 'cdda-b2-study-2026-12-05'))
import corpus
binary, new_end, cdda_end, out = sys.argv[1:5]
C = corpus.load(); R = {}
for i, c in C.items():
    p = subprocess.run([binary, c['path'], new_end, cdda_end], capture_output=True, text=True, timeout=600)
    R[i] = json.loads(p.stdout) if p.returncode == 0 else None
json.dump(R, open(out, 'w'), indent=0, sort_keys=True)
print(len(R), sum(v is None for v in R.values()))
