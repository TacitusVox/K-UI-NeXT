# SPDX-License-Identifier: GPL-3.0-only
"""../cdda-ggx-clock-build/trial_routes.py with another third disc without a row: Speed Devils Online (Europe) has one now,
the US disc has none. usage: python3 -I trial_routes.py EVIDENCE TREE MAKELOG OUT PART PARTS (as there)"""
import sys
from pathlib import Path
p = Path(sys.argv[1]).resolve() / "cdda-ggx-clock-build/trial_routes.py"; t = p.read_text()
old = "exec(compile(s, str(p), \"exec\"))"; assert t.count(old) == 1
new = """a = '("T17713D 50", "V1.003", "E", 1500000,'; assert s.count(a) == 1
s = s.replace(a, '("T17718N", "V1.002", "U", 1500000,')
"""
exec(compile(t.replace(old, new + old), str(p), "exec"))
