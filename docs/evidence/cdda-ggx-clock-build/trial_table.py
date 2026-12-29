# SPDX-License-Identifier: GPL-3.0-only
"""../cdda-fixes-delivery/scripts/trial_table.py with K-UI's two refusal texts as they read now. usage: trial_table.py trial-route.jsonl..."""
from pathlib import Path
p = Path(__file__).resolve().parents[1] / "cdda-fixes-delivery/scripts/trial_table.py"; s = p.read_text()
for a, b in (("own CD music reader does not match this K-UI.", "own CD music reader file does not match this K-UI."),
             ("own CD music reader is missing or unreadable on this card.", "own CD music reader file is missing or unreadable.")):
    assert s.count(a) == 1, a
    s = s.replace(a, b)
exec(compile(s, str(p), "exec"))
