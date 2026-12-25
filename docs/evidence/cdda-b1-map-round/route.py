#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""route.py: the route reading of docs/cdda-b1-lease-home-study.md 6.1.4 for each of the 13,
from the study's own outputs (K-UI's SDK check per program, equal field by field to the installed
K-UI 3b9385f0698b's run, and the SDK SCI family finder) and games_native_cache.inc's
native_cache_refusal at the installed K-UI's source. Host reading; the harness checks modules, not
each program's route."""
import sys
from pathlib import Path
ST = Path(__file__).resolve().parents[1] / "cdda-b1-lease-home-study" / "outputs"
IDS = ["1147", "1324", "226", "232", "1358", "1359", "1314", "1393", "449", "1322", "228", "230", "239"]
route = {l.split("\t")[0].split("-")[0]: l.rstrip("\n").split("\t") for l in open(ST / "route-b1.tsv")}
fam = {l.split("\t")[0].split("-")[0]: l.rstrip("\n").split("\t") for l in open(ST / "sci-family.tsv") if not l.startswith("RS-")}
# native_cache_refusal(result, vmu_on=false, reader_only=true, installed=true): 'runs' is true, so
# POOL_SMALL returns no refusal (vmu_on false, runs true) and UNSUPPORTED returns none (!runs false).
ok = {"POOL_SMALL", "UNSUPPORTED"}
print("id\tcombined_first\tcombined_repeat\tsci_family\tstandalone_refusal\troute")
bad = []
for i in IDS:
    r, f = route[i], fam[i]
    candidate = f[1] == "family found: standalone candidate"
    runs = candidate and r[1] in ok and r[2] in ok
    if not runs: bad.append(i)
    print("\t".join([i, r[1], r[2], f[1], "none" if runs else "?", "standalone New" if runs else "NOT standalone"]))
print("programs not on the standalone route: %s" % (", ".join(bad) or "none"))
sys.exit(1 if bad else 0)
