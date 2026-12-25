#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Assemble docs/cdda-run-fix.md's console round as one manual-copy archive: 1-FIXED/ holds K-UI 9697e21d4a05 and
eleven CD music readers with the runs' three fixes; 2-CURRENT/ holds the same eleven readers as accepted on
24 December 2026 and K-UI 55e8593d95a2, the ones on the owner's card.
usage: package.py OUTDIR   (from the repository root)"""
import datetime, hashlib, json, os, subprocess, sys, zipfile, zoneinfo
out = sys.argv[1]
E = os.path.dirname(os.path.abspath(__file__)); REPO = os.path.abspath(os.path.join(E, "../../.."))
EV = os.path.join(REPO, "docs/evidence")
GUI, OLDGUI = "9697e21d4a05", "55e8593d95a2"
READERS = [  # name, fixed build, current build, games
    ("standard", "1897440c59f4", "5feb45896865", "every other game"),
    ("cart", "39128c094353", "3f236a39e576", "CART, Super Speed Racing"),
    ("exp", "8bcc660ce96e", "64aaf27f67c3", "Expendable"),
    ("f", "43846b92db87", "5f4ca741dcf0", "Vanishing Point"),
    ("h", "74331c5ed4bb", "da3eaa4922b6", "Vigilante 8 2nd Battle"),
    ("i", "e2ee7a3bd001", "e9718a3d2e29", "Disney Racing Tour"),
    ("g", "85afe0144d57", "7fafa36ce7f1", "Cool Boarders Burrrn"),
    ("l", "398ae0c8307d", "b8f5f7ae4986", "Redline Racer"),
    ("c", "0c291a75ec0c", "41f8a3f1c956", "Lake Masters Pro"),
    ("v", "c957e13a1490", "8a2a75445dff", "Viva Rock Vegas"),
    ("j", "c8cc4d6aa6c2", "4c43369e3437", "Airforce Delta"),
]
def sha(d): return hashlib.sha256(d).hexdigest()
def read(p): return open(p, "rb").read()
def runtime(p): return json.loads(subprocess.check_output([sys.executable, os.path.join(REPO, "tools/runtime_package.py"), "verify", p], text=True))
def builds(path): return {l.split()[0]: l.split()[2] for l in open(path) if l[0] != "#"}
NEW, OLD = E, os.path.join(EV, "cdda-run-readers")
want_new = builds(os.path.join(NEW, "reader-builds-run-fix.txt")); want_old = builds(os.path.join(OLD, "reader-builds-runs.txt"))
pins = open(os.path.join(REPO, "src/apps/games_cdda_trials.inc")).read()
now = datetime.datetime.now(zoneinfo.ZoneInfo("America/Chicago")); zone = now.tzname()
name = "KUI-CD-Music-Run-Fixes-%s-%s-%s.zip" % (now.strftime("%d%b%Y-%H%M").upper(), zone, GUI)
new_kui = os.path.join(E, "kui-runtime-%s.kui" % GUI); old_kui = os.path.join(OLD, "kui-runtime-%s.kui" % OLDGUI); kn, ko = read(new_kui), read(old_kui); rn, ro = runtime(new_kui), runtime(old_kui)
assert rn["build"] == GUI and ro["build"] == OLDGUI
files, changed, kept, table = [], [], [], []
for top, d, r, rows in (("1-FIXED", kn, rn, changed), ("2-CURRENT", ko, ro, kept)):
    for f in ("boot.kui", "runtime.kui"):
        files.append(("%s/KUI/%s" % (top, f), d)); rows.append(dict(path=files[-1][0], card_path="KUI/" + f, bytes=len(d), sha256=sha(d), runtime=r))
for k, nb, ob, games in READERS:
    tag = "" if k == "standard" else "-" + k; card = "KUI/apps/games/retail-native-cdda%s.kui" % tag
    old = os.path.join(EV, "cdda-run-build") if k == "standard" else OLD
    for top, p, b, rows, want in (("1-FIXED", NEW, nb, changed, want_new), ("2-CURRENT", old, ob, kept, want_old)):
        p = os.path.join(p, "retail-native-cdda%s-%s.kui" % (tag, b)); d, r = read(p), runtime(p)
        assert r["build"] == b and sha(d) == want[k], (p, r)
        # K-UI pins the build, size and CRC of every reader here but the standard one's and CART's
        if k not in ("standard", "cart"): assert '"%s",%du,0x%su' % (b, r["payload_bytes"], r["crc32"]) in pins, (k, b)
        files.append((top + "/" + card, d)); rows.append(dict(path=files[-1][0], card_path=card, bytes=len(d), sha256=sha(d), runtime=r, games=games))
        if top == "1-FIXED": table.append("%-23s %s  %7s bytes\n   %s, payload CRC %s" % ("...cdda%s.kui" % tag, b, format(len(d), ","), games, r["crc32"].upper()))
inventory = {"schema": "kui.manual-copy-inventory.v1", "package": name,
    "prepared": now.strftime("%Y-%m-%d %H:%M ") + zone + " (America/Chicago)",
    "round": "The runs' three fixes in eleven CD music readers (docs/cdda-run-fix.md)",
    "packaged_at": subprocess.check_output(["git", "-C", REPO, "rev-parse", "HEAD"], text=True).strip(),
    "gui": {"build": GUI, "replaced": True, "status": "replaces %s; accepts the fixed and the current file of each pinned reader" % OLDGUI},
    "changed": changed, "current_files_to_go_back": kept,
    "retained": {"everything else": "STREAM.TXT, every other reader, banks, settings, cards, saves and games"},
    "excluded": "KUPs, activation records, banks, settings, game and user data",
    "console": "not run on a console; host checks only"}
text = open(os.path.join(E, "README.template.txt")).read()
for k, v in {"@GUI@": GUI, "@OLDGUI@": OLDGUI, "@GUIBYTES@": format(len(kn), ","), "@TABLE@": "\n".join(table) + "\n"}.items():
    assert k in text, k; text = text.replace(k, v)
bad = [l for l in text.splitlines() if len(l) > 72]; assert "@" not in text and not bad, bad
inv = json.dumps(inventory, indent=2) + "\n"
files = [("README.txt", text.encode("ascii")), ("INVENTORY.json", inv.encode("ascii"))] + files
files.append(("SHA256SUMS.txt", "".join("%s  %s\n" % (sha(d), p) for p, d in files).encode("ascii")))
os.makedirs(out, exist_ok=True); zp = os.path.join(out, name)
with zipfile.ZipFile(zp, "w", zipfile.ZIP_DEFLATED, compresslevel=9) as z:
    for p, d in files:
        i = zipfile.ZipInfo(p, (now.year, now.month, now.day, now.hour, now.minute, 0)); i.compress_type = zipfile.ZIP_DEFLATED; i.external_attr = 0o644 << 16
        z.writestr(i, d)
with zipfile.ZipFile(zp) as z: assert z.namelist() == [p for p, _ in files] and all(z.read(p) == d for p, d in files)
for p, d in (files[0], files[1], files[-1]): open(os.path.join(E, "package-" + p), "wb").write(d)
z = read(zp); print(name, len(z), sha(z))
