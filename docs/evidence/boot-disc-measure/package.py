#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Assemble the boot disc measuring program (docs/boot-disc-measure.md) as one manual-copy archive: 1-NEW/ holds the
one new file, 2-BACK/ the Card tools file of the version 4 boot disc.
usage: package.py OUTDIR TOOLS_KUI   (from a clean checkout of the commit the program was built from, or a later one)"""
import datetime, hashlib, json, os, subprocess, sys, zipfile, zoneinfo
out, new = sys.argv[1:]
E = os.path.dirname(os.path.abspath(__file__)); REPO = os.path.abspath(os.path.join(E, "../../.."))
OLD, CARD = os.path.join(REPO, "resources/distribution/tools.kui"), "KUI/tools.kui"
def sha(d): return hashlib.sha256(d).hexdigest()
def read(p): return open(p, "rb").read()
def git(*a): return subprocess.check_output(["git", "-C", REPO, *a], text=True).strip()
def runtime(p): return json.loads(subprocess.check_output([sys.executable, os.path.join(REPO, "tools/runtime_package.py"), "verify", p], text=True))
dn, do, rn, ro = read(new), read(OLD), runtime(new), runtime(OLD)
BUILD = rn["build"]
assert git("rev-parse", "--short=12", BUILD) == BUILD and not git("diff", "--stat", BUILD, "--", "src", "include", "config", "third_party", "Makefile", "Makefile.dc")
assert ro["build"] == "f846ecf18e03" and b"Boot disc measuring\0" in dn and b"Boot disc measuring\0" not in do
now = datetime.datetime.now(zoneinfo.ZoneInfo("America/Chicago")); zone = now.tzname()
name = "KUI-Boot-Disc-Measure-%s-%s-%s.zip" % (now.strftime("%d%b%Y-%H%M").upper(), zone, BUILD)
def row(top, d, r): return dict(path=top + "/" + CARD, card_path=CARD, bytes=len(d), sha256=sha(d), runtime=r)
inventory = {"schema": "kui.manual-copy-inventory.v1", "package": name,
    "prepared": now.strftime("%Y-%m-%d %H:%M ") + zone + " (America/Chicago)",
    "round": "boot disc, step 1: measure, change nothing (docs/boot-disc-measure.md)",
    "packaged_at": git("rev-parse", "HEAD"),
    "gui": {"replaced": False, "status": "any K-UI; the program does not start it, it only times how it loads"},
    "changed": [row("1-NEW", dn, rn)], "included_unchanged": [], "files_to_go_back": [row("2-BACK", do, ro)],
    "retained": {"everything else": "both K-UI files, every reader, banks, settings, cards, saves and games"},
    "excluded": "K-UI, readers, KUPs, activation records, banks, settings, game and user data",
    "console": "not run on a console; host checks only"}
text = open(os.path.join(E, "README.template.txt")).read()
for k, v in {"@BUILD@": BUILD, "@BYTES@": format(len(dn), ",")}.items(): assert k in text, k; text = text.replace(k, v)
bad = [l for l in text.splitlines() if len(l) > 72]; assert "@" not in text and not bad, bad
files = [("README.txt", text.encode("ascii")), ("INVENTORY.json", (json.dumps(inventory, indent=2) + "\n").encode("ascii")),
         ("1-NEW/" + CARD, dn), ("2-BACK/" + CARD, do)]
files.append(("SHA256SUMS.txt", "".join("%s  %s\n" % (sha(d), p) for p, d in files).encode("ascii")))
os.makedirs(out, exist_ok=True); zp = os.path.join(out, name)
with zipfile.ZipFile(zp, "w", zipfile.ZIP_DEFLATED, compresslevel=9) as z:
    for p, d in files:
        i = zipfile.ZipInfo(p, (now.year, now.month, now.day, now.hour, now.minute, 0)); i.compress_type = zipfile.ZIP_DEFLATED; i.external_attr = 0o644 << 16
        z.writestr(i, d)
with zipfile.ZipFile(zp) as z: assert z.namelist() == [p for p, _ in files] and all(z.read(p) == d for p, d in files)
for p, d in (files[0], files[1], files[-1]): open(os.path.join(E, "package-" + p), "wb").write(d)
z = read(zp); print(name, len(z), sha(z))
