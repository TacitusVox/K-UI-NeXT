# SPDX-License-Identifier: GPL-3.0-only
"""../cdda-fixes-delivery/scripts/all_trial_routes.py with its list of reader files taken from the tree's own table: per
reader the kept file whose build, size and CRC-32 the table names. Wrong files: the everyday reader, the last Guilty Gear X
reader at its own row, and the pairs of the first script.
TREE is a scratch worktree with ../cdda-run-readers/scripts/trial-override.patch applied (the authored programs need it).
usage: python3 -I trial_routes.py EVIDENCE TREE MAKELOG OUT PART PARTS"""
import re, struct, sys
from pathlib import Path
E = Path(sys.argv[1]).resolve(); p = E / "cdda-fixes-delivery/scripts/all_trial_routes.py"; s = p.read_text()
table = (Path(sys.argv[2]) / "src/apps/games_cdda_trials.inc").read_text()
pins = {}
for n, path, build, size, crc in re.findall(r'trial_(\w+)=\{\s*"[^"]*/(retail-native-cdda-\w+)\.kui",\s*"(\w{12})",(\d+)u,0x(\w+)u', table):
    pins[n] = (path, build, int(size))
for n, build, size, crc in re.findall(r'\{&trial_(\w+),\{"(\w+)",(\d+)u,0x([0-9a-f]+)u\}\}', table):
    pins[n] = (pins[n][0], build, int(size))
found = {}
for n, (stem, build, size) in pins.items():
    hits = sorted(E.glob(f"*/{stem}-{build}.kui")); assert hits, (n, stem, build); d = hits[0].read_bytes()
    assert d[40:52] == build.encode() and len(d) == size + 64, (n, hits[0]); found[n] = hits[0]
print("reader files by the table's own pins:", len(found), file=sys.stderr)
found["oldggx"] = E / "cdda-ggx-build/retail-native-cdda-ggx-a0cc89187fe1.kui"
old = "files = {k: str(v) for k, v in files.items()}\n"; assert s.count(old) == 1
s = s.replace(old, f"files |= {({k: str(v) for k, v in found.items()})!r}; alike['ggx'] = ['oldggx', 'mk', 'b1', 'fp']\n" + old)
exec(compile(s, str(p), "exec"))
