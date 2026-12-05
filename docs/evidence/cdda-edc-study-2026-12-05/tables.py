#!/usr/bin/env python3
"""Study tool (EDC rule, 5 December 2026). Runs the measuring scenario
(scenario.py) in every arrangement the study reports and writes one table
each, and totals.txt.

usage: python3 -I tables.py TODAY RULE CONTROL OUT_DIR

TODAY, RULE and CONTROL are the host model's binaries (the recipe's
toy-wire-integration-host-test) built from a tree with scenario.py applied:
the committed source, the same with rule_prototype.py (TOY_WIRE_SHUT=1), and
with rule_prototype.py --control (TOY_WIRE_SHUT=1 TOY_WIRE_SHUT_CONTROL=1).
The track is 45000 to 45299."""
import os, subprocess, sys

today, rule, control, out = sys.argv[1:5]
os.makedirs(out, exist_ok=True)
# name, stale sectors, sectors a request, requests, extra environment, who runs it
TABLES = [
    ("good-r4", "none", 4, 40, {}, ("today", "rule")),
    ("all-r1", "all", 1, 40, {}, ("today", "rule")),
    ("all-r2", "all", 2, 40, {}, ("today", "rule")),
    ("all-r4", "all", 4, 40, {}, ("today", "rule")),
    ("all-r16", "all", 16, 14, {}, ("today", "rule")),
    ("region-r4", "45100-45140", 4, 60, {}, ("today", "rule")),
    ("region-r16", "45100-45140", 16, 15, {}, ("today", "rule")),
    ("single-45065", "45065", 4, 60, {}, ("today", "rule")),
    ("single-45070", "45070", 4, 60, {}, ("today", "rule")),
    ("single-45081", "45081", 4, 60, {}, ("today", "rule")),
    ("single-45090", "45090", 4, 60, {}, ("today", "rule")),
    # the same sector in reads of other sizes: what the approach to it costs
    ("single-r1-45065", "45065", 1, 120, {}, ("today", "rule")),
    ("single-r1-45081", "45081", 1, 120, {}, ("today", "rule")),
    ("single-r2-45065", "45065", 2, 60, {}, ("today", "rule")),
    ("single-r2-45081", "45081", 2, 60, {}, ("today", "rule")),
    ("single-r16-45065", "45065", 16, 14, {}, ("today", "rule")),
    ("single-r16-45081", "45081", 16, 14, {}, ("today", "rule")),
    # and the good image read the same way, to compare them with
    ("good-r1-n120", "none", 1, 120, {}, ("today", "rule")),
    ("good-r2-n60", "none", 2, 60, {}, ("today", "rule")),
    ("good-r4-n60", "none", 4, 60, {}, ("today", "rule")),
    ("good-r16-n14", "none", 16, 14, {}, ("today", "rule")),
    ("two-then-good", "45015-45023", 4, 12, {}, ("today", "rule")),
    ("three-starts", "45015-45027", 4, 40, {}, ("today", "rule")),
    ("gesture-2", "all", 4, 8, {"EDC_GESTURE": "2"}, ("rule",)),
    ("gesture-4", "all", 4, 8, {"EDC_GESTURE": "4"}, ("rule",)),
    ("crc26-all", "all", 4, 40, {"EDC_CRC": "26"}, ("today", "rule")),
    ("movie-good", "none", 13, 12, {"EDC_MOVIE": "1"}, ("today", "rule")),
    ("movie-all", "all", 13, 12, {"EDC_MOVIE": "1"}, ("today", "rule")),
    ("control-good-r4", "none", 4, 40, {}, ("control",)),
]
BIN = {"today": today, "rule": rule, "control": control}
totals = []
for name, stale, r, n, extra, who in TABLES:
    for w in who:
        env = dict(os.environ, ASAN_OPTIONS="detect_leaks=0", EDC_PROTO=stale, EDC_R=str(r), EDC_N=str(n),
                   EDC_AT="45010", **extra)
        text = subprocess.run([BIN[w]], env=env, capture_output=True, text=True, check=True).stdout
        file = name + ".txt" if w == "control" else "%s-%s.txt" % (name, w)
        open(os.path.join(out, file), "w").write(text)
        lines = text.splitlines()
        last = [l for l in lines if "|" in l and l.split("|")[0].split()[0].isdigit()][-1]
        word, src = last.split("|")[-1].split()
        total = [l for l in lines if l.startswith("totals: ")][0][len("totals: "):]
        totals.append("%-15s %-6s %s | word %s src %s" % (name, "contr." if w == "control" else w, total, word, src))
open(os.path.join(out, "totals.txt"), "w").write("\n".join(totals) + "\n")
print("%d tables in %s" % (len(totals), out))
