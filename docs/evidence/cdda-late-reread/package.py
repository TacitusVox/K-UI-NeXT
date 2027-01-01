#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Assemble docs/late-reread-fix.md's console check as a manual-copy ZIP: 1-FIXED/ holds the standard CD music reader
with the fix, 2-CURRENT/ the accepted one, 3-BLANK-REPORT/ a blank report file. No K-UI.
usage: package.py OUTDIR   (from the repository root)"""
import datetime, hashlib, json, os, subprocess, sys, tempfile, zipfile, zoneinfo
out = sys.argv[1]
E = os.path.dirname(os.path.abspath(__file__)); REPO = os.path.abspath(os.path.join(E, "../../.."))
NEW, OLD = "39945c20773a", "1897440c59f4"
WANT = {NEW: "3690f71fe1cfa19c70135717451a95ae07221b2483d6d3e40a122db7015832ac",
        OLD: "873d408ba0f587c51f5496485646e5f266a1c249dcda897126739e92788844f3"}
CARD = "KUI/apps/games/retail-native-cdda.kui"
def sha(d): return hashlib.sha256(d).hexdigest()
def read(p): return open(p, "rb").read()
def runtime(p): return json.loads(subprocess.check_output([sys.executable, os.path.join(REPO, "tools/runtime_package.py"), "verify", p], text=True))
now = datetime.datetime.now(zoneinfo.ZoneInfo("America/Chicago")); zone = now.tzname()
name = "KUI-Toy-Commander-Read-Fix-%s-%s-%s.zip" % (now.strftime("%d%b%Y-%H%M").upper(), zone, NEW)
files, rows = [], []
for top, build, folder in (("1-FIXED", NEW, E), ("2-CURRENT", OLD, os.path.join(E, "../cdda-run-fix"))):
    p = os.path.join(folder, "retail-native-cdda-%s.kui" % build); d, r = read(p), runtime(p)
    assert r["build"] == build and sha(d) == WANT[build], p
    files.append((top + "/" + CARD, d)); rows.append(dict(path=files[-1][0], card_path=CARD, bytes=len(d), sha256=sha(d), runtime=r))
with tempfile.TemporaryDirectory() as t:
    p = os.path.join(t, "STREAM.TXT"); subprocess.check_call([sys.executable, os.path.join(REPO, "tools/toy_survey.py"), "blank", p], stdout=subprocess.DEVNULL)
    files.append(("3-BLANK-REPORT/KUI/SURVEY/STREAM.TXT", read(p)))
    rows.append(dict(path=files[-1][0], card_path="KUI/SURVEY/STREAM.TXT", bytes=len(files[-1][1]), sha256=sha(files[-1][1]), use="only when the card's report file is full"))
inventory = {"schema": "kui.manual-copy-inventory.v1", "package": name,
    "prepared": now.strftime("%Y-%m-%d %H:%M ") + zone + " (America/Chicago)",
    "round": "Toy Commander (US) on the standard CD music reader with KUI_LATE_REREAD=1 (docs/late-reread-fix.md)",
    "packaged_at": subprocess.check_output(["git", "-C", REPO, "rev-parse", "HEAD"], text=True).strip(),
    "gui": {"replaced": False}, "files": rows,
    "excluded": "K-UI, KUPs, activation records, banks, settings, game and user data",
    "console": "not run on a console; host checks only"}
text = open(os.path.join(E, "README.template.txt")).read()
for k, v in {"@NEWUP@": NEW.upper(), "@NEWBYTES@": format(len(files[0][1]), ","), "@NEW@": NEW, "@OLD@": OLD,
             "@WHEN@": now.strftime("%-d %B %Y, %H:%M ") + zone}.items():
    assert k in text, k; text = text.replace(k, v)
bad = [l for l in text.splitlines() if len(l) > 72]; assert "@" not in text and not bad, bad
files = [("README.txt", text.encode("ascii")), ("INVENTORY.json", (json.dumps(inventory, indent=2) + "\n").encode("ascii"))] + files
files.append(("SHA256SUMS.txt", "".join("%s  %s\n" % (sha(d), p) for p, d in files).encode("ascii")))
os.makedirs(out, exist_ok=True); zp = os.path.join(out, name)
with zipfile.ZipFile(zp, "w", zipfile.ZIP_DEFLATED, compresslevel=9) as z:
    for p, d in files:
        i = zipfile.ZipInfo(p, (now.year, now.month, now.day, now.hour, now.minute, 0)); i.compress_type = zipfile.ZIP_DEFLATED; i.external_attr = 0o644 << 16
        z.writestr(i, d)
with zipfile.ZipFile(zp) as z: assert z.namelist() == [p for p, _ in files] and all(z.read(p) == d for p, d in files)
for p, d in (files[0], files[1], files[-1]): open(os.path.join(E, "package-" + p), "wb").write(d)
z = read(zp); print(name, len(z), sha(z))
