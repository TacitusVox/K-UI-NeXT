#!/usr/bin/env python3
"""Study tool (EDC rule, 5 December 2026). Runs the measuring scenario
(scenario.py) in every arrangement the study reports and writes one table
each, and totals.txt.

usage: python3 -I tables.py TODAY RULE FIRST CONTROL OUT_DIR

TODAY, RULE, FIRST and CONTROL are the host model's binaries (the recipe's
toy-wire-integration-host-test) built from a tree with scenario.py applied:
the committed source; the same with rule_prototype.py (TOY_WIRE_SHUT=1);
with rule_prototype.py --first-form (the form rejected after the
independent read: counted at the stall limit); and with rule_prototype.py
--control (TOY_WIRE_SHUT=1 TOY_WIRE_SHUT_CONTROL=1).
The track is 45000 to 45299.

A table's name ends with who ran it, and before that with the pace where it
is not the model's own (in which nothing takes time):
  tight    a programmed block of the window 1.22 ms, the game's loop round
           again at once, EXEC and CHECK each round
  f60c2    1.22 ms; 60 rounds a second; EXEC and CHECK each round
  f60c1    1.22 ms; 60 rounds a second; one call a round
  f50c2    1.22 ms; 50 rounds a second; EXEC and CHECK each round
  f30c2    1.22 ms; 30 rounds a second; EXEC and CHECK each round
  f60c1s   1.77 ms; 60 rounds a second; one call a round
  f10c2    1.22 ms; 10 rounds a second; EXEC and CHECK each round
  f5c1s    1.77 ms; 5 rounds a second; one call a round"""
import os, subprocess, sys

today, rule, first, control, out = sys.argv[1:6]
os.makedirs(out, exist_ok=True)
PACES = {  # the block's ticks, the ticks between rounds, calls a round
    "tight": (953, 0, 2), "f60c2": (953, 13021, 2), "f60c1": (953, 13021, 1), "f50c2": (953, 15625, 2),
    "f30c2": (953, 26042, 2), "f60c1s": (1383, 13021, 1), "f10c2": (953, 78125, 2), "f5c1s": (1383, 156250, 1),
}
T, R, F, C = "today", "rule", "first", "control"
# name, sectors that fail as stored, sectors a request, requests, extra environment, who runs it, paces ("": the model's own)
TABLES = [
    ("good-r4", "none", 4, 40, {}, (T, R), ("", "f60c2")),
    ("all-r1", "all", 1, 40, {}, (T, R), ("",)),
    ("all-r2", "all", 2, 40, {}, (T, R), ("",)),
    ("all-r4", "all", 4, 40, {}, (T, R, F), ("",) + tuple(PACES)),
    ("all-r16", "all", 16, 14, {}, (T, R, F), ("", "f60c2", "f60c1s")),
    # the same image by its other fault: the header carries another address
    ("addr-all-r4", "all", 4, 40, {"EDC_KIND": "addr"}, (T, R), ("", "f60c2")),
    ("region-r4", "45100-45140", 4, 60, {}, (T, R), ("", "f60c2")),
    ("region-r16", "45100-45140", 16, 15, {}, (T, R), ("",)),
    ("single-45065", "45065", 4, 60, {}, (T, R), ("",)),
    ("single-45070", "45070", 4, 60, {}, (T, R), ("",)),
    ("single-45081", "45081", 4, 60, {}, (T, R), ("", "f60c2", "f60c1s")),
    ("single-45090", "45090", 4, 60, {}, (T, R), ("",)),
    # the same sector in reads of other sizes: what the approach to it costs
    ("single-r1-45065", "45065", 1, 120, {}, (T, R), ("",)),
    ("single-r1-45081", "45081", 1, 120, {}, (T, R), ("", "f60c2", "f60c1s")),
    ("single-r2-45065", "45065", 2, 60, {}, (T, R), ("",)),
    ("single-r2-45081", "45081", 2, 60, {}, (T, R), ("",)),
    ("single-r16-45065", "45065", 16, 14, {}, (T, R), ("",)),
    ("single-r16-45081", "45081", 16, 14, {}, (T, R), ("", "f60c2")),
    # and the good image read the same way, to compare them with
    ("good-r1-n120", "none", 1, 120, {}, (T, R), ("", "f60c2", "f60c1s")),
    ("good-r2-n60", "none", 2, 60, {}, (T, R), ("",)),
    ("good-r4-n60", "none", 4, 60, {}, (T, R), ("", "f60c2", "f60c1s")),
    ("good-r16-n14", "none", 16, 14, {}, (T, R), ("", "f60c2")),
    # short runs of such sectors among good ones, in reads of one sector
    ("two-adjacent-r1", "45065-45067", 1, 120, {}, (T, R), ("",)),
    ("three-adjacent-r1", "45065-45068", 1, 120, {}, (T, R), ("",)),
    ("two-then-good", "45015-45023", 4, 12, {}, (T, R), ("",)),
    ("three-starts", "45015-45027", 4, 40, {}, (T, R), ("",)),
    # good reads with their windows, then the game reads on inside a stretch of such sectors
    ("jump-into-stretch", "45100-45140", 4, 20, {"EDC_JUMP": "10:45102"}, (T, R), ("",)),
    ("gesture-2", "all", 4, 8, {"EDC_GESTURE": "2"}, (R,), ("",)),
    ("gesture-4", "all", 4, 8, {"EDC_GESTURE": "4"}, (R,), ("",)),
    ("restart-6", "all", 4, 12, {"EDC_RESTART": "6"}, (R,), ("",)),
    # the stall limit reached by damaged card blocks, on the stale image and on the good one
    ("crc26-all", "all", 4, 40, {"EDC_CRC": "26"}, (T, R), ("",)),
    ("crc-good", "none", 4, 12, {"EDC_CRC": "28"}, (T, R), ("",)),
    ("movie-good", "none", 13, 12, {"EDC_MOVIE": "1"}, (T, R), ("",)),
    ("movie-all", "all", 13, 12, {"EDC_MOVIE": "1"}, (T, R), ("",)),
    ("control-good-r4", "none", 4, 40, {}, (C,), ("", "f60c2", "f60c1s")),
]
BIN = {T: today, R: rule, F: first, C: control}
totals = []
for name, stale, r, n, extra, who, paces in TABLES:
    for pace in paces:
        for w in who:
            env = dict(os.environ, ASAN_OPTIONS="detect_leaks=0", EDC_PROTO=stale, EDC_R=str(r), EDC_N=str(n),
                       EDC_AT="45010", **extra)
            if pace:
                block, frame, calls = PACES[pace]
                env.update(EDC_BLOCK=str(block), EDC_FRAME=str(frame), EDC_CALLS=str(calls))
            run = subprocess.run([BIN[w]], env=env, capture_output=True, text=True)
            if run.returncode:
                raise SystemExit("%s %s %s: the model stopped\n%s" % (name, pace, w, run.stderr[-2000:]))
            text = run.stdout
            stem = name + ("-" + pace if pace else "")
            file = stem + ".txt" if w == C else "%s-%s.txt" % (stem, w)
            open(os.path.join(out, file), "w").write(text)
            lines = text.splitlines()
            last = [l for l in lines if "|" in l and l.split("|")[0].split()[0].isdigit()][-1]
            word, src = last.split("|")[-1].split()
            total = [l for l in lines if l.startswith("totals: ")][0][len("totals: "):]
            totals.append("%-24s %-6s %s | word %s src %s" % (stem, "contr." if w == C else w, total, word, src))
open(os.path.join(out, "totals.txt"), "w").write("\n".join(totals) + "\n")
print("%d tables in %s" % (len(totals), out))
