#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Assemble Deep Fighter's RAM map round (docs/cdda-deep-fighter-map-round.md) as one manual-copy archive: the map reader
in KUI/ and the everyday reader 8ba142e721b5 it replaces for the test in RESTORE/. No K-UI.
usage: package.py BUILD OUTDIR   (from the repository root)"""
import datetime, hashlib, json, os, subprocess, sys, zipfile, zoneinfo
BUILD, out = sys.argv[1:3]
E = os.path.dirname(os.path.abspath(__file__)); REPO = os.path.abspath(os.path.join(E, "../../.."))
GUI, OLD, CARD = "4608641b5551", "8ba142e721b5", "KUI/apps/games/retail-native-standalone.kui"
def sha(b): return hashlib.sha256(b).hexdigest()
def read(p): return open(p, "rb").read()
def verify(p): return json.loads(subprocess.check_output([sys.executable, os.path.join(REPO, "tools/runtime_package.py"), "verify", p], text=True))
newp = os.path.join(E, "retail-native-standalone-%s.kui" % BUILD); oldp = os.path.join(REPO, "resources/distribution/apps/games/retail-native-standalone.kui")
new, old, rn, ro = read(newp), read(oldp), verify(newp), verify(oldp)
assert rn["build"] == BUILD and (ro["build"], ro["crc32"], len(old)) == (OLD, "bd31b1e7", 76232)
assert b"RAM MAP TEST - FREE PAGES MARKED" in new and b"RAM MAP TEST" not in old
assert json.load(open(os.path.join(REPO, "docs/gui-lines.json")))["installed"]["build"] == GUI
adm = read(os.path.join(E, "outputs/admission.txt")).decode(); built = read(os.path.join(E, "outputs/build.txt")).decode()
assert "PASS K-UI %s admits" % GUI in adm and "answers that differ: none" in adm and rn["crc32"].upper() in adm.upper()
assert sha(new) in built and "two builds: the same bytes" in built
subprocess.check_call([sys.executable, os.path.join(REPO, "tools/check_gui_lines.py"), "--installed-has", "63b5e1f4"])
now = datetime.datetime.now(zoneinfo.ZoneInfo("America/Chicago")); zone = now.tzname()
name = "KUI-Deep-Fighter-RAM-Map-%s-%s-%s.zip" % (now.strftime("%d%b%Y-%H%M").upper(), zone, BUILD)
inventory = {"schema": "kui.manual-copy-inventory.v1", "package": name, "prepared": now.strftime("%Y-%m-%d %H:%M ") + zone + " (America/Chicago)",
    "round": "Deep Fighter's RAM map with CD music Off (docs/cdda-deep-fighter-map-round.md)",
    "source_commit": subprocess.check_output(["git", "-C", REPO, "rev-parse", BUILD], text=True).strip(),
    "packaged_at": subprocess.check_output(["git", "-C", REPO, "rev-parse", "HEAD"], text=True).strip(),
    "gui": {"build": GUI, "replaced": False, "status": "installed; not in this archive; admits both files"},
    "changed": [{"path": CARD, "bytes": len(new), "sha256": sha(new), "runtime": rn, "status": "for this test only"}],
    "restore": [{"path": "RESTORE/" + CARD, "bytes": len(old), "sha256": sha(old), "runtime": ro, "status": "the everyday reader, to put back after the test"}],
    "retained": "K-UI, the CD music readers, every other reader, songs, reports, banks, settings, cards, saves and games",
    "excluded": "K-UI, KUPs, activation records, banks, settings, game and user data",
    "console": "not run on a console; host checks only"}
text = read(os.path.join(E, "README.template.txt")).decode()
for k, v in {"@BUILD@": BUILD, "@NEWBYTES@": format(len(new), ","), "@OLDBYTES@": format(len(old), ","), "@OLD@": OLD, "@GUI@": GUI,
             "@CRC@": rn["crc32"].upper(), "@PREPARED@": now.strftime("%d %B %Y, %H:%M ") + zone}.items():
    assert k in text, k; text = text.replace(k, v)
bad = [l for l in text.splitlines() if len(l) > 72]; assert "@" not in text and not bad, bad
files = [("README.txt", text.encode("ascii")), ("INVENTORY.json", (json.dumps(inventory, indent=2) + "\n").encode("ascii")), (CARD, new), ("RESTORE/" + CARD, old)]
files.append(("SHA256SUMS.txt", "".join("%s  %s\n" % (sha(b), p) for p, b in files).encode("ascii")))
os.makedirs(out, exist_ok=True); zp = os.path.join(out, name)
with zipfile.ZipFile(zp, "w", zipfile.ZIP_DEFLATED, compresslevel=9) as z:
    for p, b in files:
        i = zipfile.ZipInfo(p, (now.year, now.month, now.day, now.hour, now.minute, 0)); i.compress_type = zipfile.ZIP_DEFLATED; i.external_attr = 0o644 << 16
        z.writestr(i, b)
with zipfile.ZipFile(zp) as z: assert z.namelist() == [p for p, _ in files] and all(z.read(p) == b for p, b in files)
for p, b in (files[0], files[1], files[-1]): open(os.path.join(E, "package-" + p), "wb").write(b)
z = read(zp); print(name, len(z), sha(z))
