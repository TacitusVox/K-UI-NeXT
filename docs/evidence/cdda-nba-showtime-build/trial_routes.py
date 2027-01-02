# SPDX-License-Identifier: GPL-3.0-only
"""../cdda-ggx-clock-build/trial_routes.py (every game with a reader file of its own, through the Games launcher), with one sample
changed: of the three discs that should take the everyday file, Speed Devils Online (Europe) has had a file of its own since that
script was written. Re-Volt (US) takes its place.
usage: python3 -I trial_routes.py EVIDENCE TREE MAKELOG OUT PART PARTS   (then ../cdda-ggx-clock-build/trial_table.py OUT*/trial-route.jsonl)"""
import sys
from pathlib import Path
E = Path(sys.argv[1]).resolve(); p = E / "cdda-ggx-clock-build/trial_routes.py"; s = p.read_text()
old = 's = p.read_text()\n'; assert s.count(old) == 1
new = '''s = p.read_text(); a = '("T17713D 50", "V1.003", "E", 1500000, 0x12345678)'; assert s.count(a) == 1
s = s.replace(a, '("T-8109N", "V1.000", "U", 1500000, 0x12345678)')
'''
exec(compile(s.replace(old, new), str(p), "exec"))
