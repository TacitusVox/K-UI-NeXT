#!/usr/bin/env python3
"""Study tool (EDC rule, 5 December 2026). What one programmed block of the
window's seek costs on the console: the seek's clock ticks over its blocks,
in every console report in the repository that carries both rows
(D N T SEEK, D N T SEEK CAP or D N T G N T SEEK for the ticks, and
W BLK FIX UNFIX HOLED NOCRC SEEK for the blocks).

usage: python3 -I seek_time.py docs/evidence OUT.txt

The reader's clock is the console's 781,250 ticks a second (1.28
microseconds a tick). Reads the same files as console_rows.py (STREAM.TXT
survey files and single console-report text files); a report is counted
once (same test, build, product and counts). The host tests' authored
sample reports (build DEADBEEF0123) are not read, and are left out by
their build as well."""
import os, re, sys
ROOT, OUT = sys.argv[1], sys.argv[2]
TICK = 1.0 / 781250.0
def reports(path):
    text = open(path, errors="replace").read().splitlines()
    cur, out = None, []
    for i, line in enumerate(text):
        s = line.strip()
        if s.startswith("==== SLOT") or (cur is None and s.startswith("K-UI TOY COMMANDER REPORT")):
            cur = {}
            out.append(cur)
            if not s.startswith("===="):
                continue
        if cur is None:
            continue
        m = re.match(r"(TEST|BUILD|TITLE|PRODUCT) (.*)", s)
        if m and m.group(1) not in cur:
            cur[m.group(1)] = m.group(2).strip()
        if s in ("D N T SEEK", "D N T SEEK CAP", "D N T G N T SEEK", "W BLK FIX UNFIX HOLED NOCRC SEEK") and i + 1 < len(text):
            try:
                nums = [int(v, 16) for v in text[i + 1].split()]
            except ValueError:
                continue
            if s == "D N T SEEK" and len(nums) == 3:
                cur["ticks"] = nums[2]
            if s == "D N T SEEK CAP" and len(nums) == 4:
                cur["ticks"] = nums[2]
            if s == "D N T G N T SEEK" and len(nums) == 5:
                cur["ticks"] = nums[4]
            if s.startswith("W ") and len(nums) == 6:
                cur["blocks"] = nums[5]
    return out
seen, rows, files = set(), [], 0
for base, dirs, names in sorted(os.walk(ROOT)):
    dirs.sort()
    for name in sorted(names):
        # the owner's survey files and single console reports, as console_rows.py
        if not (name == "STREAM.TXT" or (name.endswith(".txt") and "console-report" in name)):
            continue
        path = os.path.join(base, name)
        try:
            found = reports(path)
        except OSError:
            continue
        if found:
            files += 1
        for r in found:
            if "ticks" not in r or "blocks" not in r or not r["blocks"] or r.get("BUILD") == "DEADBEEF0123":
                continue
            key = (r.get("TEST"), r.get("BUILD"), r.get("PRODUCT"), r["ticks"], r["blocks"])
            if key in seen:
                continue
            seen.add(key)
            rows.append(r)
L = []
L.append("What a programmed block of the window's seek costs on the console (seek ticks over seek blocks).")
L.append("%d reports carry both rows, Tests %s to %s." % (len(rows), min(int(r["TEST"]) for r in rows), max(int(r["TEST"]) for r in rows)))
L.append("")
L.append("%-5s %-13s %-26s %10s %8s %9s" % ("TEST", "BUILD", "TITLE", "seek ticks", "blocks", "ms/block"))
per = []
for r in sorted(rows, key=lambda r: (int(r["TEST"]), r.get("TITLE", ""))):
    ms = r["ticks"] * TICK * 1000.0 / r["blocks"]
    per.append((ms, r["blocks"]))
    L.append("%-5s %-13s %-26s %10d %8d %9.2f" % (r["TEST"], r.get("BUILD", "?"), r.get("TITLE", "?")[:26], r["ticks"], r["blocks"], ms))
tt = sum(r["ticks"] for r in rows); tb = sum(r["blocks"] for r in rows)
big = sorted(ms for ms, b in per if b >= 50)
L.append("")
L.append("All together: %d ticks over %d blocks, %.2f ms a block." % (tt, tb, tt * TICK * 1000.0 / tb))
L.append("Reports with 50 blocks or more (%d): %.2f to %.2f ms a block, median %.2f." % (len(big), big[0], big[-1], big[len(big) // 2]))
L.append("")
L.append("The seek's time holds the card's commands and the wait for the first block as well as the")
L.append("transfer: a seek on a good image is mostly one block behind a new multi-block read. A window")
L.append("that fails reads about five blocks behind each of its nine new reads, so its blocks may cost")
L.append("less each than these; how much less has not been measured. The transfer alone was measured")
L.append("at 1.22 ms a programmed block (docs/cdda-normal-use-plan.md, docs/cdda-dry-rings-study.md).")
open(OUT, "w").write("\n".join(L) + "\n")
print("\n".join(L[:3] + L[-7:]))
