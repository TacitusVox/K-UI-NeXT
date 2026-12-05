#!/usr/bin/env python3
"""Study tool (EDC rule, 5 December 2026). The window's counts in every
console report kept in the repository: has a window ever been given up for
an error on the owner's console, and what did the sector checks count?

usage: python3 -I console_rows.py docs/evidence OUT.txt

Reads STREAM.TXT survey files and single console-report text files. A
survey file keeps the slots of earlier sessions, so the same report can
stand in several files; a report is counted once (same test, build, product
and counts)."""
import os, re, sys, collections
ROOT, OUT = sys.argv[1], sys.argv[2]
LABELS = {
    "X OW E I C W O": ("OW", "E", "I", "C", "W", "O"),
    "AHEAD B I HIT EDC STOP OS": ("AB", "AI", "HIT", "PB", "STOP", "OS"),
    "AHEAD B I HIT EDC STOP": ("AB", "AI", "HIT", "PB", "STOP"),
    "W FILL REF BAD": ("FILL", "REF", "BAD"),
    "W FILL BYTES MOST REF BAD": ("FILL", "FBYTES", "MOST", "REF", "BAD"),
    "W FILL BYTES MOST REF BAD DECL": ("FILL", "FBYTES", "MOST", "REF", "BAD", "DECL"),
    "K LIGHT EDC MEND MB LB ORD": ("LIGHT", "EDC", "MEND", "MB", "LB", "ORD"),
}
def reports(path):
    text = open(path, errors="replace").read().splitlines()
    cur, out = None, []
    for i, line in enumerate(text):
        s = line.strip()
        if s.startswith("==== SLOT") or (cur is None and s.startswith("K-UI TOY COMMANDER REPORT")):
            cur = {"rows": {}}
            out.append(cur)
            if not s.startswith("===="):
                continue
        if cur is None:
            continue
        m = re.match(r"(TEST|BUILD|TITLE|PRODUCT) (.*)", s)
        if m and m.group(1) not in cur:
            cur[m.group(1)] = m.group(2).strip()
        if s in LABELS and i + 1 < len(text):
            try:
                nums = [int(v, 16) for v in text[i + 1].split()]
            except ValueError:
                continue
            cur["rows"].update(dict(zip(LABELS[s], nums)))
    return out
seen, keep, files = set(), [], 0
for d, _, names in sorted(os.walk(ROOT)):
    for f in sorted(names):
        if f == "STREAM.TXT" or (f.endswith(".txt") and "console-report" in f):
            files += 1
            for r in reports(os.path.join(d, f)):
                key = (r.get("TEST"), r.get("BUILD"), r.get("PRODUCT"), tuple(sorted(r["rows"].items())))
                if r["rows"] and key not in seen:
                    seen.add(key); keep.append(r)
def total(rows, field): return sum(r["rows"][field] for r in rows)
def tests(rows): return sorted(set(int(r["TEST"]) for r in rows if r.get("TEST", "").isdigit()))
L = ["The window's counts in the console reports kept under %s (%d files read)." % (ROOT, files),
     "Each report once: %d reports carry at least one of the rows below, Tests %d to %d." % (
         len(keep), tests(keep)[0], tests(keep)[-1]), ""]
x = [r for r in keep if "OW" in r["rows"]]
L += ["Row X OW E I C W O (windows opened for ordinary reads, and why a window was dropped): %d reports, Tests %d to %d" % (
          len(x), tests(x)[0], tests(x)[-1]),
      "  windows opened %d; dropped for an error %d; idle %d; a command that is not a read %d; a waiting read %d; another read %d" % (
          total(x, "OW"), total(x, "E"), total(x, "I"), total(x, "C"), total(x, "W"), total(x, "O")), ""]
a = [r for r in keep if "STOP" in r["rows"]]
L += ["Row AHEAD ... HIT EDC STOP (requests served from a window; windows abandoned behind the pump): %d reports" % len(a),
      "  requests served %d; windows abandoned %d" % (total(a, "HIT"), total(a, "STOP")), ""]
b = [r for r in keep if "BAD" in r["rows"]]
L += ["Row W FILL ... REF BAD (stream refills; refills refused; sectors that failed their check): %d reports" % len(b),
      "  refills %d; refused %d; sectors that failed their check %d, in %d reports; of those reports %d also dropped a window for an error" % (
          total(b, "FILL"), total(b, "REF"), total(b, "BAD"), sum(1 for r in b if r["rows"]["BAD"]),
          sum(1 for r in b if r["rows"]["BAD"] and (r["rows"].get("E") or r["rows"].get("STOP")))), ""]
k = [r for r in keep if "LIGHT" in r["rows"]]
L += ["Row K LIGHT EDC MEND MB LB (sectors passed by the lighter check; through the EDC; sampled sectors that failed it): %d reports" % len(k),
      "  lighter check %d; through the EDC %d (%.0f%% of both); sampled sectors that failed the EDC %d" % (
          total(k, "LIGHT"), total(k, "EDC"), 100.0 * total(k, "EDC") / (total(k, "LIGHT") + total(k, "EDC")), total(k, "LB")), ""]
err = [r for r in keep if r["rows"].get("E") or r["rows"].get("STOP")]
L += ["Reports in which a window was given up for an error, by either count: %d." % len(err),
      "Rows by test: K (LIGHT, EDC, LB) to Test 81; W FILL (BAD) to Test 84; X and AHEAD to Test 98.",
      "From Test 99 on the CD music reader's report prints none of them (left out for room)."]
open(OUT, "w").write("\n".join(L) + "\n")
print("\n".join(L))
