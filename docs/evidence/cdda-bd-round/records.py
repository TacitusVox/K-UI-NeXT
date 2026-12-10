#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
# The study's records of families 18 to 20 (docs/cdda-groups-b-d-after-e1-study.md,
# "Host checks", commit 1): every program whose record the study's run with
# the tight witness made in those families, with the pass that made it (the
# rules' pass, or the data-word proof's), one line a program: family, the four
# entries and the thunk. Addresses only; no game bytes.
# Usage: python3 -I records.py RUN.json > records.txt
import json, sys
runs = json.load(open(sys.argv[1]))
for name, row in sorted(runs.items()):
    g = row["gates"]
    family = g.get("exit_family") or 0
    if g.get("record") and 18 <= family <= 20:
        e = g["exit_entries"]
        made = "exit_rules" if g.get("exit_rules_family") == family and g["exit_rules_entries"] == e else "exit_proof_rules"
        assert g[made + "_family"] == family and g[made + "_entries"] == e
        print(name.split("-")[0], family, *("%08x" % x for x in e), "%08x" % g[made + "_thunk"])
