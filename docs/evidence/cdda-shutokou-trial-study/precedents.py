# SPDX-License-Identifier: GPL-3.0-only
"""What the owner's saved console files in docs/evidence say about Shutokou Battle's trial. The reports (STREAM*.TXT):
the replay of a DIRECT32 heap start (row CD HR N counts them), MANATEE versions under CD music (row CD O, word V;
001D0101 is 1.01.1d), and restarts of any kind (HEAP RESTARTS in notes and pages). The launches (launch-timing*.txt): each
one of this disc, and of two discs with the same system library, by reader.
usage: python3 precedents.py TREE"""
import collections
import re
import sys
from pathlib import Path

tree = Path(sys.argv[1])
seen, replays, drivers = set(), [], collections.defaultdict(lambda: [0, 0, set()])
files = 0
for path in sorted((tree / "docs/evidence").rglob("STREAM*.TXT")):
    files += 1
    product = title = ""
    text = path.read_text(errors="replace")
    for report in re.split(r"(?m)^==== SLOT \d+ PART 0 .*$", text)[1:]:
        lines = [x.strip() for x in report.split("\n")]
        first = lambda key: next((x[len(key):].strip() for x in lines if x.startswith(key)), "")
        product, title = first("PRODUCT "), first("TITLE ")
        builds = [x[6:] for x in lines if re.fullmatch(r"BUILD [0-9a-f]{12}", x)]
        after = lambda row: next((lines[i + 1] for i, x in enumerate(lines[:-1]) if x == row), "")
        play, out = after("CD P P2 PA RE END LAP").split(), after("CD O ST V ID RT N").split()
        key = (product, title, tuple(builds), tuple(play), tuple(out), after("CD C VIS TICK HB LONG RND SEEK"))
        if not builds or key in seen:       # the same report is kept in more than one file
            continue
        seen.add(key)
        if "CD HR N" in lines:
            replays.append((title, product, builds[-1], after("CD HR N"), play[0] if play else "-", str(path.relative_to(tree / "docs/evidence"))))
        if len(out) > 1:
            d = drivers[out[1]]
            d[0] += 1
            if play and (int(play[0], 16) or int(play[1], 16)):
                d[1] += 1
                d[2].add(title)
print("%d STREAM files, %d different reports" % (files, len(seen)))
print("\nReports of a reader that has the DIRECT32 replay (CD HR N = its count):")
for title, product, build, count, play, where in replays:
    print("  CD HR N %s, %s PLAY calls: %s %s, reader %s, %s" % (count, play, title, product, build, where))
print("\nSound driver versions in the reports (the word V of row CD O), and how many of the reports had a PLAY call:")
def version(v):
    v = int(v, 16)
    return "%x.%02x.%02x" % (v & 255, v >> 8 & 255, v >> 16) if v else "none"


for v in sorted(drivers, key=lambda v: version(v)):
    n, played, titles = drivers[v]
    print("  %-8s %2d reports, %2d with music asked for%s" % (version(v), n, played, (": " + ", ".join(sorted(titles)[:5])) if titles else ""))
print("  The older family is every 1.01 before 1.01.37. The trial's 1.01.1d is%s among them." % ("" if "1D0101" in drivers else " not"))
print("\nHEAP RESTARTS counted 1 or more in a console note or page:")
for path in sorted((tree / "docs/evidence").rglob("*.txt")):
    if "console-" in str(path):
        for x in path.read_text(errors="replace").split("\n"):
            if re.search(r"HEAP RESTARTS 0*[1-9A-F]", x):
                print("  %s: %s" % (path.relative_to(tree / "docs/evidence"), x.strip()[:90]))
print("\nLaunches of this disc (6107134) and of Star Gladiator 2 (J, T1204M) and its trial (6107181), which have the same"
      "\nsystem library (pd 1.09). The state is K-UI's: it does not say what the game did after the hand-over.")
launches = {}
for path in sorted((tree / "docs/evidence").rglob("launch-timing*.txt")):
    for record in path.read_text(errors="replace").split("KUI native UI launch timing v1")[1:]:
        f = dict(re.findall(r"(?m)^([a-z_0-9.]+): (.*)$", record))
        if f.get("product") in ("6107134", "T1204M", "6107181"):
            launches.setdefault((f["product"], f["clock_begin"]), (
                f["product"], f["reader"], f["virtual_vmu"], f["build"], f.get("metric.module_crc32", "-"), f["state"],
                str(path.relative_to(tree / "docs/evidence"))))
for product, reader, vmu, build, crc, state, where in sorted(launches.values()):
    print("  %-7s  %s, Virtual VMU %s, K-UI %s, module %s: %s (%s)" % (product, reader, vmu, build, crc, state, where))
standard = (tree / "resources/distribution/apps/games/retail-physical.kui").read_bytes()
print("  Today's Standard reader, retail-physical.kui, %d bytes: its stop texts are readable (IMAGE READ FAILED %s), and"
      "\n  the word SDK is%s among them." % (len(standard), "found" if b"IMAGE READ FAILED" in standard else "NOT FOUND",
                                          "" if b"SDK" in standard else " not"))
